# DreamLatro

**A native poker-inspired roguelike for the SEGA Dreamcast.**

Developed by **MikosDev** using KallistiOS and the Dreamcast's
native PowerVR graphics hardware.

![Dreamcast](https://img.shields.io/badge/Platform-SEGA%20Dreamcast-blue)
![Language](https://img.shields.io/badge/Language-C-00599C)
![SDK](https://img.shields.io/badge/SDK-KallistiOS-orange)
![Version](https://img.shields.io/badge/Version-1.1%20Deluxe-green)
![Hardware](https://img.shields.io/badge/Real%20Hardware-Tested-brightgreen)

![DreamLatro Menu](previews_v10/menu.png)

## About

DreamLatro is an independent homebrew card-based roguelike
built natively for the SEGA Dreamcast.

Build powerful poker hands, discover unique Jokers, upgrade
your deck, defeat increasingly challenging blinds and experiment
with different strategies.

The game is designed specifically around the Dreamcast's
hardware, controller and Visual Memory Unit.

## Features

- Native Dreamcast executable written in C
- Hardware-accelerated PowerVR sprite rendering
- 50 unique Jokers
- Seeded and randomized runs
- Multiple starting origins and difficulty levels
- Hand upgrades and deck progression
- Shop, cache packs and collection system
- Boss blinds and Endless Mode
- VMU save and continue functionality
- Interactive VMU LCD display
- Particle effects and animated scoring
- 23-track stereo LoFi Jazz soundtrack
- Independent CD-ROM audio streaming
- Deck and Joker Inspector
- Jukebox
- Adjustable scoring speed: 1x, 2x and 4x
- Real Dreamcast hardware compatibility

## Screenshots

| Gameplay | Blind Selection |
|---|---|
| ![Gameplay](previews_v10/gameplay.png) | ![Blind Selection](previews_v10/blind_select.png) |

| Shop | Collection |
|---|---|
| ![Shop](previews_v10/shop.png) | ![Collection](previews_v10/collection.png) |

| Scoring | Cache Packs |
|---|---|
| ![Scoring](previews_v10/scoring.png) | ![Cache Packs](previews_v10/cache_open.png) |

| Seed Selection | Victory |
|---|---|
| ![Seed Selection](previews_v10/seed.png) | ![Victory](previews_v10/victory.png) |

*Screenshots above are from the v1.0 Signal Edition development build.*

## Download

Download the latest version from the
[GitHub Releases](https://github.com/Matisiowy/DreamLatro/releases) page.

| File | Description |
|---|---|
| dreamlatro.cdi | Full disc image with soundtrack |
| dreamlatro-lite.elf | Lightweight development and testing build |

The CDI version is recommended for the full experience.

## Compatibility

- SEGA Dreamcast — tested on real hardware
- Flycast emulator
- Dreamcast VMU memory cards

## Controls

| Button | Action |
|---|---|
| D-Pad | Navigate |
| A | Select / Confirm |
| B | Back |
| X | Discard / Context action |
| Y | Play hand / Advance |
| START | Pause menu |

Additional controls are displayed in-game depending on the
current screen.

The pause menu includes deck inspection, Joker management,
Jukebox and gameplay settings.

## Building from Source

### Requirements

- KallistiOS (KOS)
- SH-4 cross-compiler
- GNU Make
- Python 3 and FFmpeg for soundtrack conversion
- mkdcdisc for CDI generation

Clone the repository:

    git clone https://github.com/Matisiowy/DreamLatro.git
    cd DreamLatro

Activate your KallistiOS development environment and build:

    make clean
    make -j2

For the MikosDev development environment:

    bash build_mikosos.sh

### Building a CDI

Obtain the original CHILL - Lofi Jazz music archive
and run:

    bash build_disc.sh "/path/to/CHILL - Lofi Jazz.zip"

The build pipeline converts the soundtrack into
Dreamcast-compatible stereo PCM audio and generates
a bootable CDI disc image.

## Technical Overview

| Component | Technology |
|---|---|
| Platform | SEGA Dreamcast |
| CPU | Hitachi SH-4 |
| Graphics | PowerVR2 |
| Audio | Yamaha AICA |
| Memory cards | Dreamcast VMU |
| SDK | KallistiOS |
| Language | C |
| Disc format | Self-boot CDI |

## Testing

The project includes host-side tests for game logic,
scoring, serialization, rendering and audio buffering.

    bash tests/run_host.sh
    bash tests/run_thread_audio.sh
    python3 tests/check_assets.py

Version 1.1 has also been successfully run on physical
Dreamcast hardware.

## Roadmap

- [x] Core gameplay
- [x] Native PowerVR rendering
- [x] VMU save support
- [x] Interactive VMU LCD
- [x] Real hardware testing
- [x] Full soundtrack streaming
- [ ] Custom MikosDev boot logo
- [ ] Multiple player profiles
- [ ] Expanded VMU management
- [ ] Optional CRT filter
- [ ] Additional original Jokers and gameplay modifiers

## Credits

**Development:** Mateusz Obirek / MikosDev

**Soundtrack:** CHILL - Lofi Jazz by RUSTED MUSIC STUDIO.

- [Original music pack](https://rustedstudio.itch.io/free-music-ambient-lofi-jazz-mp3-midi)
- [CC BY-SA 4.0](https://creativecommons.org/licenses/by-sa/4.0/)
- [Music attribution](MUSIC_LICENSE.txt)

## Disclaimer

DreamLatro is an independent homebrew project.
It is not affiliated with, endorsed by or licensed by SEGA.

---

**Built for the Dreamcast. Made with passion.**

MikosDev / 2026
