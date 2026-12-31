# HUNT • FM-1

Two clocks keep chasing each other. One oscillator slides toward a new pitch while the other wobbles past it. Turn **ALGORITHM** from a raw buzz to a scatter of tuned plucks. Hold a chord to give them somewhere to land.

**[Play HUNT in your browser](https://zmichels.github.io/fm1-hunt/)** · [Download dev 2](https://github.com/zmichels/fm1-hunt/releases/download/dev-2/HUNT-dev2-FM1.zip) · [Install and recover](INSTALL.md) · [Build and credits](COMPONENTS.md)

![Night Insects showing the steps, smooth motion and wobble of the first voice](screen.png)
![A pinned blend of Wood and Bell on WINGS](verification/wings.png)

## Night Insects in a minute

1. Start with the volume low. Choose **Night Insects** and press **PLAY** or **Space**. Listen for the metallic rolls around the plucks.
2. Hold **Z** and **X** together, tap **B**, then let go. Wood and Bell stay mixed. Hold **C** to push toward Reed. Release it to glide back.
3. Slide **ALGORITHM** toward **Glass**. Hold **Y I S** for a D minor chord. The two clocks now pick from your notes. Turn back toward **Bare** to hear the oscillators move freely again.

## WINGS

On the FM-1, press **EDIT** for the mixer, then **EDIT** again for WINGS. The browser’s color pads and shortcuts open WINGS automatically. Mix colors by holding several keys. A harder strike contributes more.

| FM-1 piano key | Browser | In WINGS | Other pages |
| --- | --- | --- | --- |
| C♯5 | Z | Wood · hollow resonance | Step A, hold to pause its clock |
| D5 | X | Bell · ringing sidebands | Step B, hold to pause its clock |
| D♯5 | C | Reed · vowel tones | Ping A |
| E5 | V | Fold · sharper edges | Ping B |
| F5 | B | Pin held colors or tap alone to clear | Step both |
| F♯5 / G5 | − / K | Boost chaos / solo child tones | Same |

A pin follows you between pages. Turning WINGS K1 clears it. Changing preset clears the live colors. The lower 20 keys pluck even while stopped. Lean into them for pressure, or drag down a held note on screen.

## Four knobs

| Page | K1 | K2 | K3 | K4 |
| --- | --- | --- | --- | --- |
| HOME | Rate | Cluster | Smooth lag | Hunt time |
| EDIT | Fin | Square | Ring | Child |
| EDIT twice | Color | Touch | Rise | Fall |
| ARP | Root | Scale | Span | Scale pull |
| ENV | Brightness | Decay | Return | Burst |
| LFO | A into B | B into A | Chaos | Drift |
| FX | Delay time | Feedback | Delay mix | Reverb |
| GLO | Tempo | Clock A | Clock B | Echo division |
| SEQ | Density A | Density B | Roll chance | Roll limit |

**ALGORITHM** blends Bare (0), Loose (32), Night (64) and Glass (100) without restarting the clocks. **SELECT** focuses A, B or both. **SEL** freezes the clocks. **REC** forces a fresh step on the focused side. **PRESETS** changes the whole patch.

**SAVE** captures one Snapshot. Stop, release the keys and wait about three seconds for **SAVED**. The next startup recalls the patch. WINGS, motion and tails are temporary. The browser keeps a separate local save. [Storage notes](INSTALL.md#saving)

Inspired by the Richter/Wiard and Make Noise Wogglebugs. HUNT uses a curved ramp for the fin, digital XOR for the ring and child tones, ten low-pass gates, stereo delay and reverb.

**Unofficial FM-1 development build.** Installation replaces the current instrument and may erase saved work. Back up first. [Tested on one FM-1](INSTALL.md#tested-on-one-fm-1) · [MPL 2.0](LICENSE) · [Checksums](SHA256SUMS)
