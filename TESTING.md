# Runtime test checklist

A successful compile does not prove the game registers the intended input cadence.

- [ ] Install on Geometry Dash 2.2091 with Geode 6.1.0.
- [ ] Test Straight Spam with mouse selected.
- [ ] Test Straight Spam with Spacebar selected.
- [ ] Verify Controlled Spam alternates mouse and Spacebar.
- [ ] Check requested rates at 16, 20, 60, and 100 CPS.
- [ ] Test toggle activation and hold activation.
- [ ] Disable while a press is active; verify release.
- [ ] Verify reset, death, and leaving the level stop automation.
- [ ] Verify no input remains held after a level transition.
