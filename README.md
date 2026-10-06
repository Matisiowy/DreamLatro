# DreamLatro

A poker roguelike for the Sega Dreamcast, written in C using KallistiOS.

## Current status

Early playable prototype.

### Implemented

- Native Sega Dreamcast SH-4 executable
- KallistiOS / PVR rendering
- 52-card deck and shuffling
- 8-card hand
- Dreamcast controller support
- Selection of up to 5 cards
- Discards and card drawing
- Poker hand detection
- Chips and multiplier scoring
- Blind score target
- Custom bitmap font

## Controls

- D-Pad Left / Right - Move cursor
- A - Select / deselect card
- X - Discard selected cards
- Start - Play selected hand

## Building

Requires KallistiOS and a Dreamcast SH-4 toolchain.

    source /opt/toolchains/dc/env.sh
    make

Build output: dreamlatro.elf

## Status

Work in progress.
