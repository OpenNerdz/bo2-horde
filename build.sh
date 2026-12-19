#!/bin/bash
set -euo pipefail
cd -- "$(dirname -- "$0")"
compile_horde() {
    local dll=$1
    shift
    i686-w64-mingw32-gcc -O2 -Wall -Wextra -Werror -Wno-unused-parameter \
        -shared -static-libgcc -s -Wl,--no-insert-timestamp -o "$dll" \
        src/horde.c src/actors.S "$@" -lshell32
}
compile_horde horde64.dll -DCOMPACT
compile_horde horde.dll
compile_horde horde224.dll -DXL src/wide.S
compile_horde horde384.dll -DXL -DXXL src/wide.S
