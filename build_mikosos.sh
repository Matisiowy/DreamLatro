#!/usr/bin/env bash
set -e
cd "$(dirname "$0")"
source /opt/toolchains/dc/env.sh
set -u
# ZIP timestamps can be ahead of CT clock. Normalize only this extracted project.
find src assets tools tests -type f -exec touch {} +
touch Makefile
make clean
make -j2
file dreamlatro.elf
ls -lh dreamlatro.elf
# Keep the full ELF for debug symbols; produce a smaller Flycast build as well.
sh-elf-strip --strip-debug -o dreamlatro-lite.elf dreamlatro.elf
file dreamlatro-lite.elf
ls -lh dreamlatro-lite.elf
