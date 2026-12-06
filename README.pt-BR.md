# San Andreas Bounce

[English](README.md) | Português (Brasil)

[![GTA SA](https://img.shields.io/badge/GTA_SA-1.0_US-blue.svg)](#requisitos)
[![License](https://img.shields.io/badge/License-GPL--3.0-blue.svg)](LICENSE)
[![Build](https://github.com/itsneufox/San-Andreas-Bounce/actions/workflows/build.yml/badge.svg)](https://github.com/itsneufox/San-Andreas-Bounce/actions/workflows/build.yml)

Mod engraçado de carros quicando para GTA San Andreas (2004).

[Veja o vídeo de divulgação](https://www.youtube.com/watch?v=oes_D9htmF8).

## Requisitos

- GTA San Andreas 1.0 US, no single-player.
- Um ASI loader (ou o modloader).

## Instalação

1. Usa modloader? Extraia o zip da release direto na pasta do jogo, ele já vem com as pastas
   `modloader\SAbounce\`. Usa só um ASI loader? Copie `SAbounce.asi` e `SAbounce.ini` para a
   pasta do jogo.
2. Abra o GTA San Andreas no single-player.

Deixe o `SAbounce.ini` na mesma pasta do `SAbounce.asi`.

## Uso

Tudo fica na seção `[Bounce]` do `SAbounce.ini`. As mudanças valem na próxima vez que você abrir o jogo.

| Chave | Padrão | O que faz |
| --- | --- | --- |
| `Enabled` | `1` | `1` liga o efeito, `0` desliga. |
| `BPM` | `120` | Quicadas por minuto (de 1 a 600). |
| `Amplitude` | `0.33` | O quanto os carros esticam e achatam (de 0 a 2). |
| `Easing` | `0` | Curva do movimento: `0` linear, `1` seno, `2` quadrática, `3` cúbica, `10` bounce. |
| `Synchronized` | `1` | `1` faz todos os carros quicarem juntos. Coloque `0` para cada veículo ter sua própria fase. |
| `Logging` | `0` | Coloque `1` só quando precisar de log de diagnóstico. Grava `SAbounce.log` ao lado do `.asi`. |

## Compilação

Precisa do CMake, de um toolchain MinGW-w64 i686 e de um checkout do [plugin-sdk](https://github.com/DK22Pac/plugin-sdk)
(com o `safetyhook`).

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_C_COMPILER=i686-w64-mingw32-gcc \
  -DCMAKE_CXX_COMPILER=i686-w64-mingw32-g++ \
  -DPLUGIN_SDK_DIR=/path/to/plugin-sdk
cmake --build build --config Release   # build/SAbounce.asi
```

## Créditos

Inspirado no [CarbonBounce](https://github.com/giovannosaur/CarbonBounce).

## Licença

Este projeto está licenciado sob a GNU General Public License v3.0. Veja [LICENSE](LICENSE).
