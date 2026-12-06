#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/CCKeyboardDispatcher.hpp>
#include <algorithm>

using namespace geode::prelude;

namespace spam {
    bool active = false;
    double accumulator = 0.0;
    bool outputDown = false;
    bool currentKeyboard = false;
    bool nextKeyboard = false;

    int cps() {
        return std::clamp(
            static_cast<int>(Mod::get()->getSettingValue<int64_t>("cps")),
            16, 100
        );
    }

    bool controlled() {
        return Mod::get()->getSettingValue<bool>("controlled-spam");
    }

    bool straightKeyboard() {
        return Mod::get()->getSettingValue<bool>("straight-keyboard");
    }

    void resetClock() {
        accumulator = 0.0;
    }
}

class $modify(SpamControlPlayLayer, PlayLayer) {
    void sendSpamInput(bool down, bool keyboard) {
        if (keyboard) {
            CCKeyboardDispatcher::get()->dispatchKeyboardMSG(
                KEY_Space, down, false, 0.0
            );
        } else {
            this->handleButton(down, 1, true);
        }
    }

    void stopSpam() {
        spam::active = false;
        spam::resetClock();
        if (spam::outputDown) {
            this->sendSpamInput(false, spam::currentKeyboard);
            spam::outputDown = false;
        }
    }

    void update(float dt) {
        PlayLayer::update(dt);

        if (!spam::active || !m_player1) {
            if (spam::outputDown) {
                this->sendSpamInput(false, spam::currentKeyboard);
                spam::outputDown = false;
            }
            spam::resetClock();
            return;
        }

        const double halfInterval = 0.5 / static_cast<double>(spam::cps());
        spam::accumulator += std::max(0.0, static_cast<double>(dt));

        int transitions = 0;
        while (spam::accumulator >= halfInterval && transitions < 8) {
            spam::accumulator -= halfInterval;

            if (!spam::outputDown) {
                if (spam::controlled()) {
                    spam::currentKeyboard = spam::nextKeyboard;
                    spam::nextKeyboard = !spam::nextKeyboard;
                } else {
                    spam::currentKeyboard = spam::straightKeyboard();
                }
                this->sendSpamInput(true, spam::currentKeyboard);
                spam::outputDown = true;
            } else {
                this->sendSpamInput(false, spam::currentKeyboard);
                spam::outputDown = false;
            }
            ++transitions;
        }

        if (transitions == 8 && spam::accumulator >= halfInterval) {
            spam::resetClock();
        }
    }

    void resetLevel() {
        this->stopSpam();
        PlayLayer::resetLevel();
    }

    void destroyPlayer(PlayerObject* player, GameObject* object) {
        if (player == m_player1) this->stopSpam();
        PlayLayer::destroyPlayer(player, object);
    }

    void onExit() {
        this->stopSpam();
        PlayLayer::onExit();
    }
};

$on_game(Loaded) {
    listenForKeybindSettingPresses(
        "activation-key",
        [](Keybind const&, bool down, bool repeat, double) {
            if (Mod::get()->getSettingValue<bool>("hold-to-activate")) {
                spam::active = down;
                if (!down) spam::resetClock();
            } else if (down && !repeat) {
                spam::active = !spam::active;
                if (!spam::active) spam::resetClock();
            }
        }
    );
    log::info("Spam Control loaded.");
}
