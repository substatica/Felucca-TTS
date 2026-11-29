# Felucca-TTS

**[Install Felucca-TTS](https://substatica.github.io/Felucca-TTS/)** (web installer, Chrome or Edge) ·
**[Try it in your browser](https://substatica.github.io/Felucca-TTS/webapp/try/)** ·
**[Manual](manual.md)** · **[Releases](https://github.com/substatica/Felucca-TTS/releases)**

> **Unofficial fork.** Felucca-TTS is an independent, unofficial fork of
> [Felucca](https://github.com/hugelton/Felucca). It is not made, endorsed or supported by Felucca's author or by
> Hügelton Instruments. Please don't report Felucca-TTS problems to the Felucca project.

Felucca-TTS adds speech to Felucca, for blind and low-vision musicians. The FM-1 says what is on its screen:

- the screen's name when it changes, and the name and value of each control on it;
- each value as you turn a knob;
- menu rows, dialogs, name entry, track and sound changes, volume, tempo, octave, play and record, and live effects.

It also works with the [FM-1 Screen Reader](https://charlesvestal.github.io/fm1-reader/) on a computer (a clearer
voice, or your own screen reader), using the same list of words as the FM-1's own voice.

**How to use it:** see **[manual.md](manual.md)** for every spoken feature and control, including the speech gesture
(hold **HOME + SAVE**) that switches speech on or off and sets its speed and volume.

**Status:** runs on a real FM-1 (latest release `v1.8.3-tts3`), and is also tested in the browser emulator.

## Install

Back up your projects and presets first. Then connect the FM-1 by USB and use the
**[Felucca-TTS web installer](https://substatica.github.io/Felucca-TTS/)** in Chrome or Edge. The installer can also
return the FM-1 to the official firmware. The files are also on the
[Releases](https://github.com/substatica/Felucca-TTS/releases) page.

**[Try it in your browser](https://substatica.github.io/Felucca-TTS/webapp/try/)**: the firmware, speech included,
with no FM-1 needed.

## How it works

The speech engine runs inside the firmware and plays through the FM-1's own speaker and headphone output. It is
not sent over USB. It is deliberately tiny:

- **[firmware/tts/](firmware/tts/)** is a self-contained, MIT-licensed speech engine written in C. It uses
  letter-to-sound rules and a small formant synthesiser, has no dependencies, uses integer maths only, and is
  portable to other instruments' firmware.
- **[firmware/src/a11y.c](firmware/src/a11y.c)** is Felucca's side: the hooks into the screen, buttons and audio,
  and the settings developers can change.
- **[firmware/words.tsv](firmware/words.tsv)** says how the screen's abbreviations are spoken. It is in the
  [FM-1 Screen Reader](https://github.com/charlesvestal/fm1-reader)'s words-file format, and the build makes both
  voices' lists from it: `web/words/<id>.json` for the reader (published in the site's `words/`) and the FM-1's own.
- **[firmware/src/announce.c](firmware/src/announce.c)** is the FM-1 Screen Reader's shared firmware code
  (MPL-2.0, from [fm1-base](https://github.com/charlesvestal/fm1-base), unchanged). It sends what is spoken to the
  reader over USB-MIDI SysEx, only while a reader is connected.

In the firmware the speech layer, with the FM-1 Screen Reader's part, takes about 21.6 KB of flash (2.1 % of the
FM-1's 1 MiB chip) and 3.7 KB of RAM.

**For developers:** the gesture, knobs, boot announcement and saving are all `#define`s at the top of
[a11y.c](firmware/src/a11y.c). Porting notes for the engine are in [firmware/tts/README.md](firmware/tts/README.md).

## Building and installing

- **Firmware:** as in [BUILDING.md](BUILDING.md), with a release name, for example
  `./build.sh --release 1.8.3-tts`. This makes `build/felucca-1.8.3-tts.fwsc`.
- **Install page:** after building the firmware and the emulator, `tools/make_pages.sh 1.8.3-tts` makes the install
  site in `build/site`: the installer, Felucca's web editor, and the emulator. To try it locally, run
  `python3 -m http.server -d build/site 8791` and open `http://localhost:8791/` in Chrome or Edge. Adding
  `--publish` also commits the site to the `gh-pages` branch for GitHub Pages. The installer can also return the
  FM-1 to the official firmware.
- **Browser emulator:** see BUILDING.md under "Browser demo". The page has **Speech** controls under the panel: on
  or off, say the screen again, speed and volume, and a transcript of what was said.
- **Tests:** `tests/tts_test.c` (the engine) and `web/emu/tts_emu_test.mjs` (what the device says) run with
  `tests/run_tests.sh`.

---

# Felucca

[![License: GPL-3.0-only](https://img.shields.io/badge/license-GPL--3.0--only-blue.svg)](LICENSE)

> Felucca is not actively maintained. I'm now developing [Fune](https://github.com/hugelton/Fune).

Felucca is open-source custom synthesizer firmware for the **M-VAVE FM-1**.

The FM-1 is the only supported hardware target. This project does not provide, maintain, or accept requests for ports to other devices or software platforms.

## Install

**Stable release: 1.8.3.** Connect your FM-1 by USB and use the [web installer](https://hugelton.github.io/Felucca/) in Chrome or Edge. The installer offers a way back to the official V15 or V16 firmware. Back up your projects and presets before changing firmware.

**Newer FM-1 flash.** Some newer FM-1 units use UC25HQ80 flash (JEDEC ID `0xB36014`). 1.8.2 and later recognise it. On such a unit, 1.8.1 and earlier cannot start an update; see the [1.8.2 release notes](https://github.com/hugelton/Felucca/releases/tag/v1.8.2) for the way back through the official V15.

## Project resources

- [Web installer](https://hugelton.github.io/Felucca/)
- [Web editor](https://hugelton.github.io/Felucca/webapp/editor/) ([source](https://github.com/hugelton/Felucca-WebApp))
- [Try it in your browser](https://hugelton.github.io/Felucca/webapp/try/): a demo of the firmware, no FM-1 needed
- [Manual and release notes](https://github.com/hugelton/Felucca/wiki/Home)
- [Building from source](BUILDING.md)
- [Issue tracker](https://github.com/hugelton/Felucca/issues)

The firmware uses [Felucca-Engines](https://github.com/hugelton/Felucca-Engines) (MIT) for its built-in sound engines and [felucca-bsp](https://github.com/hugelton/felucca-bsp) (MPL-2.0) for the FM-1 hardware layer. Neither repository implies support for Felucca on other hardware.

## Development and support

Felucca focuses on the FM-1. Third-party modifications and ports are independent projects and are not tested or supported here. Contributions are considered at the maintainer's discretion; no development schedule or ongoing support is promised.

Earlier ports to other platforms (a desktop with SDL2, a libretro core, PortMaster, the M5Stack CoreS3) are kept for research on the [research/platforms](https://github.com/hugelton/Felucca/tree/research/platforms) branch. They come with no guarantee or support; fork the repository to use them.

Felucca is developed with the assistance of AI coding agents (code, tests, documentation, translation, maintenance). Design, features, sounds and direction are the maintainer's or the community's; no generative AI is used for music, icons or artwork. See [On AI-Assisted Development and Responsibility](https://github.com/hugelton/Felucca/discussions/166).

## Credits and licence

Felucca is free software under [GPL-3.0-only](LICENSE); the Hügelton Sample Pack is CC0 1.0. The engines and hardware layer retain their own licences. See [CREDITS.md](CREDITS.md) and [LICENSING.md](LICENSING.md).

M-VAVE and FM-1 are trademarks of their respective owners. Felucca is not affiliated with, endorsed by or supported by M-VAVE.

Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments
