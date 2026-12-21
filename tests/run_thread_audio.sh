#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
python3 - "$tmp" <<'PY'
import sys,pathlib
p=pathlib.Path(sys.argv[1])
for i,v in enumerate((0x11,0x22),1): (p/f'{i:02}.pcm').write_bytes(bytes([v])*1048576)
PY
cc -std=c11 -D_POSIX_C_SOURCE=200809L -Wall -Wextra -pthread -Itests/mock_thread -Itests/mock -Isrc "-DMUSIC_DISC_DIR=\"$tmp\"" tests/thread_audio.c src/audio.c -o "$tmp/test"
"$tmp/test"
