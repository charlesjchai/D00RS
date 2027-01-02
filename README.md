# A-90 RANSOM
Epilepsy warning, use with caution
## Description
I remade A-90/RANSOM's jumpscare from Roblox [DOORS](https://www.roblox.com/games/6516141723/DOORS).

## Build
You need a compiler that supports ISO/IEC 14882:2020 (C++20) or above, as the project is written entirely in it (duh). For the submodules, you need a C compiler that supports ISO/IEC 9899:1999 (C99) or above, to compile SDL and its helper libraries.
```
git clone --depth 1 --recurse-submodules --shallow-submodules https://github.com/charlesjchai/D00RS
cd D00RS
cmake -Bbuild
cmake --build build
./build/A-90-RANSOM
```

## Licenses
The code is licensed under the MIT license, while the assets are licensed under CC-BY-SA 4.0 (pls don't sue me LSPLASH, I got them from the [fandom](https://doors-game.fandom.com) and all content there is under CC-BY-SA).
