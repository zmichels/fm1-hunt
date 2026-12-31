# Install HUNT dev 2

**M-VAVE FM-1 only** · Package `Hunt-dev2.fwsc` · Firmware ID `FM-1_973200` · Build `29CA0BE5`

This is an unregistered development ID. Check the full ID and file digest.

Installing replaces the current instrument. Back up anything you care about, including patches and sequences. Have a known working return package for your FM-1. Stop playback, lower monitoring and connect just one FM-1 with a USB data cable. Close other MIDI and firmware tools. Keep USB and power connected throughout both passes and the restart.

[Download the kit](https://github.com/zmichels/fm1-hunt/releases/download/dev-2/HUNT-dev2-FM1.zip) and extract it. Open a terminal inside the extracted folder. The kit includes the Python installer from fm1-base. If you already use an FM-1 flasher that takes local Felucca packages, select the extracted `.fwsc` and verify the package ID.

The SHA-256 of the tested firmware is `4b9da32044272e841b5383eba140a99651a0a9f189e32ed83909a22f67ac7073`. Run `shasum -a 256 Hunt-dev2.fwsc` on macOS, `sha256sum Hunt-dev2.fwsc` on Linux or `Get-FileHash Hunt-dev2.fwsc` in PowerShell. Stop if the digest differs.

## Identify the device

Use Python 3.11 or newer. The dependency install requires internet access.

**macOS or Linux**

```sh
python3 -m venv fm1env
./fm1env/bin/python -m pip install mido python-rtmidi
./fm1env/bin/python tools/fm1_install.py --info
```

**Windows PowerShell**

```powershell
py -3 -m venv fm1env
.\fm1env\Scripts\python.exe -m pip install mido python-rtmidi
.\fm1env\Scripts\python.exe tools/fm1_install.py --info
```

Check for the expected running instrument. Stop for an unexpected identity, unknown flash chip or unfinished update. If running M-VAVE Open, follow its instructions for returning to stock first.

## Write and verify

**macOS or Linux**

```sh
./fm1env/bin/python tools/fm1_install.py Hunt-dev2.fwsc --classic --no-resources
```

**Windows PowerShell**

```powershell
.\fm1env\Scripts\python.exe tools/fm1_install.py Hunt-dev2.fwsc --classic --no-resources
```

Check the device again and confirm the package is `FM-1_973200` before entering **y**. Wait for completion and run the identification command again. HUNT starts stopped on **Night Insects** or an existing **Snapshot**. Press PLAY with MASTER low. [Controls](README.md)

## If interrupted

Keep power connected. Let the installer finish or report an error. If this exact update stopped in the loader, restore the USB connection and repeat the same write command with the same package. If the identity is unfamiliar or an error repeats, stop and save the message. Use the [FM-1 recovery guide](https://thefirmwarehub.com/kb/) before trying another write. Reinstalling a previous firmware cannot guarantee recovery of projects.

## Tested on one FM-1

FM1Kit installed HUNT dev 2 over dev 1 and recalled the existing Snapshot. A stereo USB recording captured all four WINGS colors, pinning, a held chord and the return to a pinned blend. During playback the 69 CPU readings ranged from 37 to 80 percent with zero missed buffers. This run used remote panel events. It did not exercise physical key pressure or write a new Snapshot.

The [package check](verification/preflight.txt) identified support for both FM-1 flash chips. The included Python installer passed [simulated transfers](verification/installer.txt) from V15, V16, Tumble dev 3, HUNT dev 1 and a waiting loader. Direct installation from stock, rollback and other hardware revisions remain unverified on a physical device. Bluetooth is off. Screen reader support is incomplete.

## Saving

Tap **SAVE** to capture one Snapshot of the patch at that moment. Stop playback, release all keys and leave the panel alone for about three seconds. Wait for **SAVED** before switching off. WINGS colors, pins, held notes and live motion stay out of the Snapshot. **RAM ONLY** means the storage area could not be verified and a fresh capture lasts only until power-off. **SAVE FAILED** means the write failed.

The [storage checks](source/app/snapshot.c) cover two flash sectors at `0xA1000` and `0xA2000`. Other firmware can use these addresses. Keep backups when switching instruments.
