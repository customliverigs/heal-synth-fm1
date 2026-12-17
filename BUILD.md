# Building Heal Synth 0.1.4

The released file is the tested development build D8437DB6, identity FM-1_5289400. No second build with different version flags is substituted. The release name omits the development suffix. Keep the identity unique when publishing a fork.

## Get the platform

Run `./setup.sh` once from the repository root. It clones [fm1-base at 21a823b](https://github.com/charlesvestal/fm1-base/tree/21a823bd65234a5150906ca42cd09bba7800af31), including the [felucca-bsp submodule at 135fe4b](https://github.com/hugelton/felucca-bsp/tree/135fe4ba3ae1c7988a0c95e41eda4cf22d556844), into `.vendor/fm1-base` and applies the three-line Wi-Fi rescan change from `tools/rescan.patch` under MPL-2.0. Alternatively set FM1_BASE to an existing checkout with those exact revisions and that patch applied. See [upstream credits](notices/CREDITS.md), [notices](notices/NOTICE) and [license texts](notices/LICENSES).

## Run on the host

Use a C compiler, Bash, Git, Python 3.14 and Pillow 13 with FriBiDi / Raqm support. On macOS install FriBiDi before testing. If necessary set FRIBIDI_LIB to its library directory. Use a virtual environment with python3 on PATH.

```sh
python3 -m pip install Pillow==13.0.0
./test.sh
```

Tests use the host simulator with synthetic credentials and peers. No FM-1 or network connection is needed after setup. The simulator writes screens, measurements and rendered audio to build/results. See [reference results](tests/reference.json). The hardware flag in the simulator report covers hardware qualification, separate from the recorded installation and restart.

## Build the device package

The reference build used macOS arm64 and [PI32V2 LLVM 23.1.7-3](https://github.com/jvitkauskas/pi32v2-llvm/releases/tag/pi32v2-23.1.7-3). Verify the compiler archive against its upstream checksum. Set FM1B_OPEN_TC to its absolute bin directory. The SDK helper fetches the three pinned AC79 packaging files at d179b4484759423312073f5fbb232501aa491047.

```sh
(cd .vendor/fm1-base && sh tools/setup_toolchain.sh --only ac79-sdk)
export FM1B_OPEN_TC=/absolute/path/to/pi32v2-llvm/bin
./build.sh
shasum -a 256 build/app/build/heal.fwsc
```

Expected SHA-256 for the release toolchain:

```
1d0c0d0d7a1398a9a95203f5c119dd58d26b952f5552780dda9bf856b3097e14
```

Build scripts copy the complete application from src to build/app. The compiled screen data in src/plates.h is included for reproducibility. To edit the artwork, captions or lookup tables, change design/ and tools/art.py, then run `python3 tools/art.py src` with FFmpeg and the macOS Georgia Bold and Arial fonts available. The fonts themselves are not distributed. The screen capture demo can be regenerated after testing with `python3 tools/preview.py` and FFmpeg.
