# LOTUS — Orchid-Inspired Harmonic Sequencer Pack for OP-1 Field (`open-field`)

**LOTUS** is a zero-firmware-patch (`places: 0`) Level 7 sequencer pack for the Teenage Engineering OP-1 Field running [LaP0573/open-field](https://github.com/LaP0573/open-field) (OS 1.7.3). Inspired by the **Telepathic Instruments Orchid**, it focuses on **harmonic-premise chord sets**—curated 24-chord musical ecosystems per genre with modal interchange, slash basses, and secondary dominants—paired with a continuous voicing/voice-leading dial, 96-PPQN strum/harp/arp performance modes, a dedicated Bass Engine (via Base 59 Extra Sounds), and a 4-tab `480×224` UI.

![LOTUS main screen](docs/img/main.png)

**[Hardware Manual](manual.md)** · **[Interactive Browser Simulator](https://jacklear.github.io/openfield-lotus/sim/)** · **[Releases](https://github.com/jacklear/openfield-lotus/releases)**

---

## UI Gallery

| Orchid Voicing Dial (`Grey` on `1:MAIN`) | Harmonic Set Picker (`Ochre` on `1:MAIN`) |
| :---: | :---: |
| ![Orchid voicing dial](docs/img/voicing.png) | ![Harmonic set picker](docs/img/set.png) |
| **Keyboard Chord Map (`2:MAP`)** | **Feel & 96-PPQN Timing (`3:FEEL`)** |
| ![Chord map screen](docs/img/map.png) | ![Feel and timing screen](docs/img/feel.png) |
| **Instruments, Bass & Right Hand (`4:INST`)** | **Catalog Icon** |
| ![Instruments screen](docs/img/inst.png) | <img src="docs/img/thumb.png" alt="LOTUS catalog icon" width="220"> |

---

## Quickstart: Try the Interactive Browser Simulator First

Open [sim/index.html](sim/index.html) directly in a modern browser (or serve locally with `python3 -m http.server`) to audition all **12 harmonic sets (288 chords)**, the Web Audio polyphonic + bass synth, and the exact `480×224` OP-1 Field UI before flashing to hardware.

Run all automated validations & C++ unit tests:
```bash
bash scripts/test.sh
```

---

## Controls & Layout

### 24-Key OP-1 Field Keyboard (`F` to `E` × 2)
* **Left Octave (`F–E`, keys `0..11`) — Bank A (12 chords):**
  * **White keys (`F, G, A, B, C, D, E`)**: Core harmonic anchors (`C` = Home `I/i`, `F` = `IV/iv`, `G` = `V`, `A` = `vi/bVI`, `B` = `V/7` or `bVII`, `D` = `ii`, `E` = `iii/bIII`).
  * **Black keys (`F#, G#, A#, C#, D#`)**: Genre-specific borrowed chords, modal interchange, tritone subs, and chromatic pivots.
* **Right Octave (`F–E`, keys `12..23`) — Switchable via `Shift + Ochre`:**
  1. `24-CHORD` *(Default)*: **Bank B** (12 complementary chorus/bridge/tension chords).
  2. `MELODY`: Single-note soloing dynamically locked to the active chord & scale tones.
  3. `SCALE`: Full genre- and key-matched scale across the right octave (e.g. `LYDIAN`, `DORIAN`, `BLUES`, `HIJAZ`, `PHRYG`) on white keys with upper-octave extensions on black keys.

### 4 Encoders + `T1–T4` Tabs (`1: MAIN`, `2: MAP`, `3: FEEL`, `4: INST`)

| Control (`T1 MAIN`) | Primary Action (Turn) | Click (Press) | Shift + Turn |
| :--- | :--- | :--- | :--- |
| **Blue Knob** | **24-Key Song Key** (`C MAJ`, `C MIN`..`B MIN`) | Toggle **Latch / Hold** | `Shift+Click`: Toggle **MAJ / MIN** |
| **Ochre Knob** | **Harmonic Set** (12 styles) | Toggle **T2 Map** peek | **Right-Hand Mode** (`24-Chord` / `Melody` / `Scale`) |
| **Grey Knob** | **Orchid Voicing Dial** (`-6..+6`) | Toggle **RH Sound Menu** *(Turn: `LIVE / P1..P8` · Shift+Turn: `24-CHORD / MELODY / SCALE`)* | **Chord Notes** (`SET, 3, 4, 5, 6, 7, 8`) |
| **Red Knob** | **Perform Mode** (`BLOCK`, `STRUM v/^/^v/~`, `HARP ^/v/^v`, `ARP ^/v/^v`, `PULSE`) | Toggle **Bass Menu** *(Turn: Patch `OFF/1..8` · Shift+Turn: `SLASH/ROOT/ROOT+5/SOLO`)* | **Gap / Rate** (`XS`–`WIDE` / `1/64`–`1/4`) |

*(Note: Turning an encoder one detent on **`T1 MAIN`** wakes that parameter's overlay without editing; subsequent turns adjust the value. **Slop** lives exclusively in **`T3 FEEL`**. In every key and set, **`C`** always plays the **`I`/`i`** tonic chord, and the OP-1 Field's physical **− / + Keyboard Octave** keys (`-4..+4`, shown as **`OCT`** at the top center of **`T1 MAIN`**) transpose the tonic, surrounding chords, bass, and right-hand scale together.)*

* **`T1 MAIN` (Minimal Lotus View)**: Matte-black OP-1 Field UI displaying **Song Key** (`Eb MAJ` / `C MIN`), centered **Master Octave** (`OCT 0` / `±N`), **Harmonic Set**, an animated geometric **Lotus Blossom** with petal-tip note labels, active **Chord Name** + roman role, and voice telemetry.
* **`T2 MAP`**: F–E shaped chord palette cheat-sheet showing every key's chord & roman role (adapts live between Major & Minor).
* **`T3 FEEL`**: 96-PPQN note timing waterfall (Blue), **Gap/Rate** (Ochre), **Slop (`0–100%`)** / Tight toggle (Grey), **Latch** toggle (Red), and Clock monitor.
* **`T4 INST` (Instruments)**: Enc 1 (Blue) = **Chord Notes (`SET` natural chord count default, or `3–8`)**, Enc 2 (Ochre) = **Bass Mode** (`OFF/SLASH/ROOT/ROOT+5/SOLO`, Click = Patch `1..8`), Enc 3 (Grey) = **Right-Hand Sound (`LIVE` / `P1..P8`, Click = RH Mode `24-CHORD / MELODY / SCALE`)**, Enc 4 (Red) = **Voicing (`-6..+6`)** (Click = `Dial/Auto`).

---

## 12 Built-In Harmonic-Premise Sets

| # | Set | Premise |
| :- | :--- | :--- |
| 1 | `PSYCH POP` | Dreamy `maj7`/`maj9`/`m9` clouds & modal interchange |
| 2 | `INDIE ROCK` | Jangly `add9`/`madd9`/`sus2` guitars, `V/7` & `iv` lifts |
| 3 | `CLASSIC POP` | Songwriting triads, slash basses, `V/vi` & `iv6` |
| 4 | `BLUES / R&B` | Dominant `7`/`9`/`7#9` grooves, `#iv°7` & gospel `IV/V` |
| 5 | `NEO-SOUL` | Lush `m11`/`maj9` extensions, altered `V/vi` & subs |
| 6 | `JAZZ BALLAD` | Songbook `ii–V–I`, `7b9`/`7alt` & tritone subs |
| 7 | `SHOEGAZE` | Swirling `add9`/`maj7#11`/`sus2` walls & mediants |
| 8 | `FOLK` | Open acoustic triads, `sus2`/`sus4` & drone basses |
| 9 | `CINEMATIC` | Minor epic, chromatic mediants, Dorian `IV` & brass |
| 10 | `CITY POP` | Royal Road `IV–V–iii–vi`, slash dominants & `9`ths |
| 11 | `BOSSA / MPB` | Rio `6/9` tonics, `m6/9` lines & `7#11`/`7b13` subs |
| 12 | `ANDALUSIAN` | Flamenco Phrygian `i–bVII–bVI–V` & Hijaz pivots |

---

## Building `lotus.pack` for OP-1 Field Hardware (OS 1.7.3)

1. Clone `LaP0573/open-field` and fetch the `open-xy` Blackfin toolchain:
   ```bash
   git clone https://github.com/LaP0573/open-field open-field
   git clone https://github.com/etcetc000/open-xy open-field/open-xy
   python3 open-field/open-xy/sdk.py toolchain fetch
   ```
2. Build and verify `out/lotus.pack` (checks for `places: 0` and zero forbidden Blackfin division symbols):
   ```bash
   bash scripts/build.sh
   ```
3. Copy `out/lotus.pack` alongside `base.pack` (Base 59+ recommended for Extra Sound Bass) into `user/pk` / `packs` via the OpenField web installer or Disk Mode, reboot, press `Shift + Sequencer` in **Synth** mode, and select **`lotus`**.
