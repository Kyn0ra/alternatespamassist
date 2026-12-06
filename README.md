# Spam Control

A standalone Geometry Dash Geode mod. This project is independent of Predictive Buffer.

## Features

- Straight Spam: repeat one selected input (mouse or Spacebar).
- Controlled Spam: alternate mouse and Spacebar on successive clicks.
- Requested CPS setting from 16 to 100.
- F8 activation by default; toggle or hold-to-activate.
- No CPS counter or HUD overlay.

CPS is a requested cadence, not a guarantee of registered inputs. Game frame timing and input processing can affect the result.

## Build

Requires Geode SDK 6.1.0 and Geometry Dash 2.2091 (Windows).

```sh
geode build
```

Automated input may be disallowed by some challenge, leaderboard, or competition rules. Check the relevant rules before using it for records.
