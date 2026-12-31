# HUNT · Source and component credits

This unofficial FM-1 release includes the firmware package, the [application source](source/app/) and its [build script](source/build-device.sh). Keep this document and the [license files](source/licenses/) with the package. The original app, web panel, tests and build scripts are offered under MPL 2.0. See the [source notice](source/LICENSE) and [full license](source/licenses/LICENSE). The two Python files in tools/ are unmodified fm1-base installer sources under MPL 2.0. Third-party components retain their own terms.

## Firmware components

- [fm1-base](https://github.com/tidelands/fm1-base/tree/97bb325e54d1f5a2187228956a350a2416f1c9f7) provides the platform and tools. Copyright © 2026 the fm1-base contributors, including Charles Vestal. See the [Mozilla Public License 2.0](source/licenses/LICENSE), [framework notice](source/licenses/NOTICE) and [component credits](source/licenses/LICENSING.md).
- [felucca-bsp](https://github.com/hugelton/felucca-bsp/tree/7a9d4da25e966b7635b6282f6da87025a4568e7e) provides the hardware support and update loader. Copyright © 2026 Leo Kuroshita, Hügelton Instruments, and contributors. See the [MPL 2.0](source/licenses/LICENSE) and [BSP notice](source/licenses/BSP-NOTICE) and [BSP credits](source/licenses/BSP-LICENSING.md).
- HUNT includes a modified copy of Charles Vestal’s [fastmath.h](https://github.com/tidelands/fm1-base/blob/97bb325e54d1f5a2187228956a350a2416f1c9f7/include/fastmath.h) in `source/app/bugmath.h` under MPL 2.0. It uses an unsigned shift for negative exponents.
- Each `.fwsc` incorporates three binary files from the [JieLi AC79 AIoT SDK](https://gitee.com/Jieli-Tech/fw-AC79_AIoT_SDK/tree/d179b4484759423312073f5fbb232501aa491047), `uboot.boot`, `cfg_tool.bin` and `eq_cfg_hw.bin`. The [BSP packaging notes](https://github.com/hugelton/felucca-bsp/blob/7a9d4da25e966b7635b6282f6da87025a4568e7e/LICENSING.md#tools) identify these as Apache-2.0. The [Apache License 2.0](source/licenses/Apache-2.0.txt) accompanies this package.
- The display uses glyphs from [Barlow Semi Condensed](https://github.com/jpt/barlow), copyright 2017 The Barlow Project Authors, under the [SIL Open Font License 1.1](source/licenses/Barlow-OFL.txt).

This version builds with Bluetooth, Wi-Fi, SD card support and Ableton Link disabled. The upstream licensing guides also document optional features outside these builds.

## Retrieve the exact source and build inputs

The links above point to the platform and BSP source revisions. The following commands fetch those revisions and rebuild the included app. Run them from the extracted release directory on x86-64 Linux with Bash, Git, cURL, tar, xz, shasum, Python 3.11 or newer and FriBiDi available. The downloads require internet access. These steps build a file without connecting to a synth.

```sh
set -e
export FM1_BASE="$PWD/fm1-base"
git clone https://github.com/tidelands/fm1-base.git "$FM1_BASE"
git -C "$FM1_BASE" checkout --detach 97bb325e54d1f5a2187228956a350a2416f1c9f7
git -C "$FM1_BASE" submodule update --init --recursive
bash "$FM1_BASE/tools/setup_toolchain.sh" --only uv,python,jieli,ac79-sdk
bash source/build-device.sh "$PWD/rebuilt"
```

The pinned [toolchain manifest](https://github.com/tidelands/fm1-base/blob/97bb325e54d1f5a2187228956a350a2416f1c9f7/tools/toolchain.lock) identifies the JieLi Linux compiler bundle `20260730.1` and SDK revision `d179b4484759423312073f5fbb232501aa491047`. The setup script retrieves only the three required SDK files. The build script checks both source revisions and all three SDK file hashes.

The [input hashes](verification/source.sha256) cover the twelve application files and the device build script. Two independent device builds produced the same [firmware digest](verification/builds.txt). The archived development settings use USB manufacturer RHEO and an unregistered firmware ID. Use the [root manifest](firmware.json) for the public listing.

## Simulator and audio checks

From the same directory with a C compiler and the fm1-base host dependencies installed, run the six simulator scripts. They use simulated flash. The audio benchmark also requires Clang with its sanitizer runtime.

```sh
(cd source && shasum -a 256 -c ../verification/source.sha256)
bash source/tests/run.sh
CC=clang bash source/tests/bench.sh
```

The simulator passed 142 checks covering the six patches, the two clocks, the WINGS gestures, snapshot recall and storage protection. The optimized and instrumented builds produced matching results across 23,027 audio blocks. The benchmark checks that moving through Dry, Wood, Bell, Reed and Fold preserves the motion of both voices.

The [panel test](source/tests/panel.txt) renders the [Night Insects screen](screen.png). The [flight test](source/tests/flight.txt) renders the [pinned Wood and Bell blend](verification/wings.png).

## Browser instrument

[Play online](https://zmichels.github.io/fm1-hunt/) or open [docs/index.html](docs/index.html) locally after extracting the repository’s source archive. The [browser source](browser/) compiles the same [C app](source/app/) for the fm1-base simulator. The sound and display run locally. Press Play to start audio.

The player stores one Snapshot in browser storage. Clearing the site data or ending a private session can remove it. The browser does not access the FM-1.

The original browser code and build scripts are covered by [MPL 2.0](LICENSE). The simulator and SVG panel are from the pinned fm1-base revision above. The page embeds Barlow Semi Condensed, the framework notice, the software license, the font license and [Emscripten notices](browser/Emscripten-LICENSE.txt).

To rebuild the standalone page from the repository root, use Git, Python 3, uv, curl and a C compiler. Use Apple Silicon macOS with Command Line Tools or Linux with FriBiDi. The setup downloads the pinned dependencies including Emscripten 7.0.5.

```sh
bash browser/setup-web.sh "$HOME/.cache/rheo-web/7.0.5"
source "$HOME/.cache/rheo-web/7.0.5/env.sh"
python3 browser/build.py
```

The output is `docs/index.html`. It contains the panel, font and WebAssembly in one file. Serve `docs/` over HTTPS or open the file locally. AudioWorklet availability varies by browser. The player uses the on-screen controls or computer keyboard.
