#!/bin/bash
# Compile the bundled synthesis library without the Flite player or audio drivers.
set -euo pipefail
here="$(cd "$(dirname "$0")" && pwd)"
mkdir -p "$1"
out="$(cd "$1" && pwd)"
lib="$out/libazora_voice.a"
if [[ -f "$lib" && "$lib" -nt "$here/voice.c" && "$lib" -nt "$here/build.sh" && "$lib" -nt "$here/flite-2.2.tar.gz" ]]; then exit 0; fi
CC="${AZORA_CLANG:-${CC:-clang}}"
scratch="$(mktemp -d "$out/voice.XXXXXX")"
trap 'rm -rf "$scratch"' EXIT
cd "$scratch"
tar -xzf "$here/flite-2.2.tar.gz"
# The generated lexicon tables are included by their parent translation unit.
find src lang -name '*.c' | grep -vE '(palmos|wince|mmap_win32|mmap_none|_raw|_huff_table|_num_bytes)\.c$' |
    xargs -P 4 -n 5 "$CC" -O2 -w -fPIC -DCST_AUDIO_NONE -Iinclude -Ilang/cmulex -Ilang/usenglish -c
"$CC" -O2 -fPIC -Wall -Wextra -Werror -Iinclude -c "$here/voice.c"
"${AR:-ar}" rcs voice.a *.o
mv voice.a "$lib"
