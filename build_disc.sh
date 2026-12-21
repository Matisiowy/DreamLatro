#!/usr/bin/env bash
set -eo pipefail
cd "$(dirname "$0")"
if [ "$#" -ne 1 ]; then echo "Usage: bash build_disc.sh /path/to/CHILL.zip"; exit 2; fi
archive=$(realpath "$1")
test -f "$archive"
source /opt/toolchains/dc/env.sh
command -v ffmpeg >/dev/null || { echo "Install ffmpeg (apt install ffmpeg)."; exit 1; }
command -v mkdcdisc >/dev/null || { echo "mkdcdisc missing. See README_V11_PL.md."; exit 1; }
python3 tools/build_chill.py "$archive"
bash build_mikosos.sh
make cdi
ls -lh dreamlatro.cdi dreamlatro-lite.elf
