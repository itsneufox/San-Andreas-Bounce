# San Andreas Bounce

English | [Português (Brasil)](README.pt-BR.md)

[![GTA SA](https://img.shields.io/badge/GTA_SA-1.0_US-blue.svg)](#requirements)
[![License](https://img.shields.io/badge/License-GPL--3.0-blue.svg)](LICENSE)
[![Build](https://github.com/itsneufox/San-Andreas-Bounce/actions/workflows/build.yml/badge.svg)](https://github.com/itsneufox/San-Andreas-Bounce/actions/workflows/build.yml)

Funny bouncing car mod for GTA San Andreas (2004).

[Watch the promo video](https://www.youtube.com/watch?v=oes_D9htmF8).

## Requirements

- Single-player GTA San Andreas 1.0 US.
- An ASI loader (or modloader).

## Installation

1. Using modloader? Extract the release zip straight into the game folder; it already has the
   `modloader\SAbounce\` folders. Using a plain ASI loader? Copy `SAbounce.asi` and `SAbounce.ini`
   into the game folder.
2. Start single-player GTA San Andreas.

Keep `SAbounce.ini` in the same folder as `SAbounce.asi`.

## Usage

Everything is in the `[Bounce]` section of `SAbounce.ini`. Changes apply the next time you start the game.

| Key | Default | What it does |
| --- | --- | --- |
| `Enabled` | `1` | `1` turns the bounce on, `0` turns it off. |
| `BPM` | `120` | Bounces per minute (1 to 600). |
| `Amplitude` | `0.33` | How hard the cars squash and stretch (0 to 2). |
| `Easing` | `0` | Bounce curve: `0` linear, `1` sine, `2` quad, `3` cubic, `10` bounce. |
| `Synchronized` | `1` | `1` bounces every car together. Set `0` for independent vehicle phases. |
| `Logging` | `0` | Set `1` only when diagnostic logging is needed. Writes `SAbounce.log` next to the `.asi`. |

## Building

Needs CMake, a MinGW-w64 i686 toolchain and a [plugin-sdk](https://github.com/DK22Pac/plugin-sdk) checkout
(with `safetyhook`).

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_C_COMPILER=i686-w64-mingw32-gcc \
  -DCMAKE_CXX_COMPILER=i686-w64-mingw32-g++ \
  -DPLUGIN_SDK_DIR=/path/to/plugin-sdk
cmake --build build --config Release   # build/SAbounce.asi
```

## Credits

Inspired by [CarbonBounce](https://github.com/giovannosaur/CarbonBounce).

## License

This project is licensed under the GNU General Public License v3.0. See [LICENSE](LICENSE).
