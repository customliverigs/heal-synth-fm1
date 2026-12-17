# Heal Synth for M-VAVE FM-1

A stereo drone synthesizer with nine fixed root frequencies and eleven sine voices. Blend intervals, let a fifth drift across the stereo field and crossfade between tunings without playing the frequencies in between.

[Download 0.1.4 beta](https://github.com/customliverigs/heal-synth-fm1/releases/tag/v0.1.4) · [One-page quick start](docs/Heal-Synth-Quick-Start.pdf) · [Illustrated manual](docs/Heal-Synth-Manual.pdf) · [Watch with sound](https://github.com/customliverigs/heal-synth-fm1/releases/download/v0.1.4/Heal-Illumination.mp4)

![Home at 528 Hz](docs/home.png) ![Major sixth and pitch readout](docs/sixth.png) ![LFO 3 with Fold](docs/fold.png)

## Which FM-1?

**One download for both known M-VAVE FM-1 hardware revisions.** The early units use Puya P25Q80 (856014). Later units can use UC25HQ80 (B36014). This build accepts both IDs and includes the newer display initialization. Hardware revisions and stock firmware versions are separate. See the [FM-1 hardware notes](https://fm1-dev.github.io/wiki/Hardware-Overview.html).

**Beta testing.** Version 0.1.4 was installed over Heal Synth 0.1.2 on a real FM-1. The device restarted with identity `FM-1_5289400` and later accepted a different custom firmware. The test unit did not report its chip ID. Separate hands-on tests of both revisions, direct installation from stock V15, interrupted-update recovery and timing against a live Link session are unconfirmed. The screenshots, pitch measurements and demo are from the simulator.

## First sound

1. Start with MASTER low. The INIT sound opens at 528 Hz with all eleven levels at zero.
2. On HOME, raise K2 (Root) to 30. Press PLAY and gradually raise MASTER.
3. Tap black key 7, counted from the left. Raise K1 to add a fifth. K2 now pans just the fifth. HOME returns to the main page.
4. Tap white key 8 to preview 852 Hz. SEL confirms the change. HOME cancels. Press PLAY again to stop the drone.

For a ready-made sound, turn PRESETS one click left from INIT to load slot 1. Changing slots discards unsaved edits.

## Install or change firmware

This replaces the entire instrument. **Back up anything you want to keep using your current firmware's tools before switching.** Heal Synth cannot import another firmware's projects. Its preset area at 0xD4000 overlaps the end of CHOPPAH's optional bank 1. A nonempty unrecognized area blocks preset writes. Another firmware may overwrite Heal Synth slots. Wi-Fi settings at 0xD6000 are shared with compatible Link builds. Forgetting a network here removes it there too.

1. Download only `Heal-Synth-FM1-0.1.4.fwsc` from [Releases](https://github.com/customliverigs/heal-synth-fm1/releases/tag/v0.1.4). Compare its hash with SHA256SUMS.
2. Connect a powered FM-1 with a USB data cable. Close other MIDI clients using that port. Select the downloaded file and the correct device in your FM-1 updater. Keep power and USB connected until it restarts.
3. Confirm that the display opens on Heal Synth at 528 Hz. To switch away, use the same updater with another compatible package. To restore stock, use the [official firmware section on The Firmware Hub](https://thefirmwarehub.com/) or [M-VAVE's downloads](https://www.m-vave.com/download). Read the [recovery guide](https://fm1-dev.github.io/wiki/Recovery.html) if an update fails.

For a command-line install, first run the source setup in [BUILD.md](BUILD.md). Install the pinned base's MIDI dependencies in a virtual environment, then run the following from the repository root with your package in the current directory. Check the identity before accepting the install prompt.

```sh
python3 -m pip install mido python-rtmidi
python3 .vendor/fm1-base/tools/fm1_install.py --info
python3 .vendor/fm1-base/tools/fm1_install.py Heal-Synth-FM1-0.1.4.fwsc
```

## Play and edit

| Page or control | What to do |
| --- | --- |
| White keys 1–9 | Queue 174, 285, 396, 417, 528, 639, 741, 852 or 963 Hz. Confirm with SEL. |
| White keys 10–16 | With the drone stopped, hold a key for one of seven volume levels. |
| Black keys 1–11 | Deep Sub, Sub, Root, Major Second, Major Third, Fourth, Fifth, Major Sixth, Octave, Major Ninth, Two Octaves. |
| EDIT or K1–K4 from HOME | Adjust Sub, Root, Fifth and Octave levels. |
| Black key, then SELECT | Choose LFO 1, 2 or 3. K1 sets level, K2 pans, K3 switches volume modulation and K4 switches pan modulation. Right is on, left is off. |
| HOME then LFO | Press LFO to cycle sources. K1 enables, K2 syncs, K3 sets rate or division, K4 sets depth. ALGORITHM adjusts Fold on LFO 3. |
| ENV | K3 or ALGORITHM sets the transition from 0 to 30 seconds. The default is 1.20 seconds. |
| PRESETS and SAVE | Stop all sound and confirm or cancel any pending tuning first. SAVE from INIT writes slot 1. Startup always returns to INIT. |

All active assignments use the source's full depth. Earlier nonzero sends become ON when you recall a slot. MIDI notes gate the selected tuning at the highest held velocity. The FM-1 has stereo audio output and USB MIDI. This build has no USB audio.

## Ableton Link

Stop the drone and release all notes. Open GLO, use SEL to scan and SELECT to choose a visible 2.4 GHz WPA2-Personal network. K1 picks a character group, SELECT chooses a character, SEL enters it, EDIT deletes and SAVE connects. Enable Link in your music software on the same network. On SEQ, K2–K4 sync the three LFOs independently. **K1 changes the shared session tempo when connected.** The drone starts and stops locally. The manual covers connection states and troubleshooting.

## Source and credits

[Build and test](BUILD.md) · [GPL-3.0-only](LICENSE) · [Third-party notices](notices/LICENSING.md)

Heal Synth by Custom Live Rigs. Built on [fm1-base](https://github.com/charlesvestal/fm1-base) and [felucca-bsp](https://github.com/hugelton/felucca-bsp) with the open Bluetooth and Wi-Fi stacks and Ableton Link. Artwork created with OpenAI ImageGen. All tones are synthesized. This is an independent firmware project.
