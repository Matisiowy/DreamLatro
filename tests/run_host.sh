#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
for name in cards_atlas jokers_atlas rework_menu rework_ui backdrop; do
    printf '.section .rodata\n.balign 32\n.global %s_dt\n%s_dt:\n.incbin "assets/dreamcast/%s.dt"\n.section .note.GNU-stack,"",@progbits\n' "$name" "$name" "$name" > "$tmp/$name.S"
    cc -c "$tmp/$name.S" -o "$tmp/$name.o"
done
for name in sfx music; do
    asset="$name"; [ "$name" != music ] || asset=fallback
    printf '.section .rodata\n.balign 32\n.global juice_%s_pcm\njuice_%s_pcm:\n.incbin "assets/audio/%s.pcm"\n.section .note.GNU-stack,"",@progbits\n' "$name" "$name" "$asset" > "$tmp/$name.S"
    cc -c "$tmp/$name.S" -o "$tmp/$name.o"
done
cc ${HOST_CFLAGS:-} -std=c99 -D_arch_dreamcast -DDREAMLATRO_HOST_TEST -Wall -Wextra -Wno-pointer-to-int-cast -Wno-missing-field-initializers -Wno-sign-compare -Itests/mock -Isrc \
   tests/host_render.c tests/mock_audio.c tests/mock_save.c src/deluxe.c src/save.c src/profile.c src/content.c src/rng.c src/lcd.c src/audio.c src/juice.c src/renderer.c src/texture.c src/game.c src/deck.c src/poker.c src/joker.c src/shop.c src/scoring.c "$tmp"/*.o -lm -o "$tmp/host_render"
"$tmp/host_render"
