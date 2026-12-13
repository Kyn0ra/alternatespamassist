# Controlled Spam

A Windows Geometry Dash Geode mod that spaces **your own manual inputs** into a configurable rhythm. It does not auto-click and does not generate inputs.

## Settings

Open the mod's Geode settings:

- **Enable Controlled Spam** — master toggle.
- **Maximum CPS** — maximum rate of complete press cycles (default: 16.67).
- **Press / release split** — divide each cycle between the held and released portions (default: 50/50).
- **When you click too fast**:
  - **Buffer** — queues real input edges and applies them in order.
  - **Drop** — ignores early presses while allowing releases through to prevent stuck holds.

If you click slower than the configured rate, the mod does not speed you up.

## Compatibility

- Windows
- Geometry Dash 2.2091
- Geode SDK 6.1.0

## Build

The GitHub Actions workflow builds the Windows `.geode` package automatically on pushes to the `controlled-spam-manual` branch. You can also run it manually from the Actions tab.
