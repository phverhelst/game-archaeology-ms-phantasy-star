#!/bin/sh
# Compiles emu2413 (MIT, Mitsutaka Okazaki) to WebAssembly. Usage: tools/fm/build.sh path/to/emu2413
# Source: https://github.com/digital-sound-antiques/emu2413, commit cfcf0386c8bc1eba283cd032c5e27e75ee10d94d
set -e
here=$(dirname "$0")
clang --target=wasm32 -O2 -nostdlib -ffreestanding -fno-builtin -w -I "$here/inc" -I "$1" \
  -Wl,--no-entry -Wl,--strip-all -Wl,--allow-undefined \
  "$here/shim.c" "$1/emu2413.c" -o "$here/emu2413.wasm"
