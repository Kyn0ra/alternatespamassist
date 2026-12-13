#include <Geode/Geode.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PlayerObject.hpp>

#include <algorithm>
#include <chrono>
#include <deque>
#include <string>
#include <unordered_map>

using namespace geode::prelude;

namespace {

using Clock = std::chrono::steady_clock;
using TimePoint = Clock::time_point;

struct Config {
    bool enabled = true;
    double cps = 16.67;
    double holdFraction = 0.5;
    bool dropEarlyPresses = false;
};

struct QueuedInput {
    PlayerButton button;
    bool down;
};

struct PlayerInputState {
    bool held = false;
    TimePoint nextAllowed = TimePoint::min();
    std::deque<QueuedInput> pending;
};

std::unordered_map<PlayerObject*, PlayerInputState> g_playerStates;
bool g_replayingQueuedInput = false;

Config readConfig() {
    Config cfg;
    auto mod = Mod::get();
    cfg.enabled = mod->getSettingValue<bool>("enabled");
    cfg.cps = std::clamp(mod->getSettingValue<double>("max-cps"), 1.0, 60.0);
    cfg.holdFraction = std::clamp(
        mod->getSettingValue<double>("hold-percent") / 100.0,
        0.10,
        0.90
    );
    cfg.dropEarlyPresses = mod->getSettingValue<std::string>("overflow-mode") == "drop";
    return cfg;
}

Clock::duration edgeInterval(bool previousEdgeWasPress, Config const& cfg) {
    const double cycle = 1.0 / cfg.cps;
    const double seconds = previousEdgeWasPress
        ? cycle * cfg.holdFraction
        : cycle * (1.0 - cfg.holdFraction);
    return std::chrono::duration_cast<Clock::duration>(std::chrono::duration<double>(seconds));
}

bool shouldPassInput(PlayerObject* player, PlayerButton button, bool down) {
    if (g_replayingQueuedInput) {
        return true;
    }

    const auto cfg = readConfig();
    auto& state = g_playerStates[player];
    const auto now = Clock::now();

    if (!cfg.enabled) {
        state.pending.clear();
        state.held = down;
        state.nextAllowed = now;
        return true;
    }

    // Work out the state after all already-buffered inputs. Repeated presses
    // and releases do not create duplicate edges in the queue.
    const bool predictedHeld = state.pending.empty()
        ? state.held
        : state.pending.back().down;
    if (predictedHeld == down) {
        return false;
    }

    // If no input is waiting and the gate is open, pass the user's input now.
    if (state.pending.empty() && now >= state.nextAllowed) {
        state.held = down;
        state.nextAllowed = now + edgeInterval(down, cfg);
        return true;
    }

    // Drop mode discards only early presses. Releases are always allowed
    // through so a held input cannot become stuck.
    if (cfg.dropEarlyPresses && state.pending.empty()) {
        if (down) {
            return false;
        }
        state.held = false;
        state.nextAllowed = now + edgeInterval(false, cfg);
        return true;
    }

    // Buffer mode stores the real edge. It will be replayed once the interval
    // opens; the mod never invents a press or release by itself.
    state.pending.push_back({button, down});
    return false;
}

void processQueuedInputs() {
    const auto cfg = readConfig();
    if (!cfg.enabled) {
        for (auto& [player, state] : g_playerStates) {
            state.pending.clear();
        }
        return;
    }

    const auto now = Clock::now();
    for (auto& [player, state] : g_playerStates) {
        if (!player || state.pending.empty() || now < state.nextAllowed) {
            continue;
        }

        // Apply at most one queued edge per game update. This prevents a frame
        // hitch from dumping several queued clicks into one frame.
        const auto next = state.pending.front();
        state.pending.pop_front();
        state.held = next.down;
        state.nextAllowed = now + edgeInterval(next.down, cfg);

        g_replayingQueuedInput = true;
        if (next.down) {
            player->pushButton(next.button);
        } else {
            player->releaseButton(next.button);
        }
        g_replayingQueuedInput = false;
    }
}

void clearInputState() {
    g_playerStates.clear();
}

} // namespace

class $modify(ControlledSpamPlayer, PlayerObject) {
    bool pushButton(PlayerButton button) {
        if (!shouldPassInput(this, button, true)) {
            return false;
        }
        return PlayerObject::pushButton(button);
    }

    bool releaseButton(PlayerButton button) {
        if (!shouldPassInput(this, button, false)) {
            return false;
        }
        return PlayerObject::releaseButton(button);
    }
};

class $modify(ControlledSpamBaseLayer, GJBaseGameLayer) {
    void update(float dt) {
        processQueuedInputs();
        GJBaseGameLayer::update(dt);
    }
};

class $modify(ControlledSpamPlayLayer, PlayLayer) {
    bool init(GJGameLevel* level, bool dontCreateObjects) {
        clearInputState();
        return PlayLayer::init(level, dontCreateObjects);
    }

    void resetLevel() {
        clearInputState();
        PlayLayer::resetLevel();
    }

    void resetLevelFromStart() {
        clearInputState();
        PlayLayer::resetLevelFromStart();
    }

    void onQuit() {
        clearInputState();
        PlayLayer::onQuit();
    }
};

$on_mod(Loaded) {
    log::info("Controlled Spam loaded: manual inputs only; no auto-clicking.");
}
