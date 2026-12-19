# LOTUS — Orchid-Inspired Harmonic Sequencer Pack for OP-1 Field (`open-field`)

**LOTUS** is a zero-firmware-patch (`places: 0`) Level 7 sequencer pack for the Teenage Engineering OP-1 Field running [LaP0573/open-field](https://github.com/LaP0573/open-field) (OS 1.7.3). Inspired by the **Telepathic Instruments Orchid**, it turns the OP-1 Field into a harmonic-premise chord instrument: 12 style-based sets (288 chords across all 24 major and minor keys), six classic chord voicings with automatic voice leading, 12 strum/harp/arp/pulse playstyles across 96 PPQN with genuine timing slop, a single 2-engine-max **Alt Engine** (`OFF` / `BASS` / `LEAD` / `B+L` via Base 59+ Extra Sounds), and a minimal 4-tab `480×224` UI.

![LOTUS main screen](docs/img/main.png)

**[Hardware Manual](manual.md)** · **[Interactive Browser Simulator](https://jacklear.github.io/openfield-lotus/sim/)** · **[Releases](https://github.com/jacklear/openfield-lotus/releases)**

---

## Highlights

- **12 harmonic-premise chord sets (288 chords)** — every set adapts to both **MAJ** and **MIN** in all **12 keys** (24 song keys total), focused on chords that fit musically rather than abstract extension stacks.
- **Tonic anchored on `C` + Master Octave (`-4..+4`)** — `C` always plays the `I`/`i` home chord with core progressions on white keys and borrowed/pivot chords on black keys; physical **`-` / `+`** keys transpose chords, bass, and right-hand scale together (`OCT` readout on `T1 MAIN`).
- **Six classic voicings + Auto Voice Leading** — `CLOSE`, `INV 1`, `INV 2`, `DROP 2`, `WIDE`, `HIGH` with a 4-octave keyboard preview, **`SET` / `3–8`** note counts, and `AUTO LEAD` / `FIXED` toggle.
- **12 playstyles & 96-PPQN `SLOP`** — `BLOCK`, `STRUM v/^/^v/~`, 2-octave `HARP ^/v/^v`, clock-locked `ARP ^/v/^v`, and `PULSE`, paired with a full-width timing visualizer and per-note timing/velocity humanization on `T3 FEEL`.
- **Single Alt Engine (`OFF / BASS / LEAD / B+L`)** — runs at most **2 synth engines** total (preventing DSP dropouts), with `B+L` sharing one extra patch between 5 deterministic bass modes and the right-hand lead voice.
- **Hardware-native UI & persistence** — matte-black `480×224` UI with wake-on-first-detent overlays, minimal centered encoder menus, **zero firmware patches** (`places: 0`), and Level 7 per-tape saving (`lotus_state`).

---

## UI Gallery

All screenshots below are rendered pixel-exact from LOTUS's C++ painter (`src/lotus_ui.h`) using OpenField's real 5×7 OP-1 Field font (`scripts/render_docs_images.py`).

| Song Key Overlay (`Blue` on `T1 MAIN`) | Harmonic Set Picker (`Ochre` on `T1 MAIN`) |
| :---: | :---: |
| ![Song key overlay](docs/img/key.png) | ![Harmonic set picker](docs/img/set.png) |
| **Classic Voicings (`Grey` on `T1 MAIN`)** | **Playstyle Contour (`Red` turn on `T1 MAIN`)** |
| ![Classic chord voicings](docs/img/voicing.png) | ![Playstyle overlay](docs/img/perform.png) |
| **Alt Engine Overlay (`Red` click on `T1 MAIN`)** | **Keyboard Chord Map (`T2 MAP`)** |
| ![Alt Engine overlay](docs/img/alt.png) | ![Chord map screen](docs/img/map.png) |
| **Feel & 96-PPQN Timing (`T3 FEEL`)** | **Instruments & Alt Engine (`T4 INST`)** |
| ![Feel and timing screen](docs/img/feel.png) | ![Instruments screen](docs/img/inst.png) |

---

## Try the Interactive Browser Simulator

Open [sim/index.html](sim/index.html) directly in a modern browser (or visit the [hosted simulator](https://jacklear.github.io/openfield-lotus/sim/), or run `python3 -m http.server` locally) to audition all **12 harmonic sets (288 chords)**, the Web Audio polyphonic + bass synth, every encoder overlay, and the exact `480×224` OP-1 Field UI before installing on hardware.

---

## Controls Overview

For the complete reference and cheat sheet, see **[manual.md](manual.md)**.

### 24-Key Keyboard (`F` to `E` × 2)

- **Left octave (`F–E`, Bank A):** White keys play core progression chords (**`C`** is always **`I`/`i`**); black keys play borrowed chords, modal interchange, and chromatic pivots.
- **Right octave (`F–E`, `Shift + Ochre`):**
  1. **`24-CHORD`** *(default)* — Bank B (12 complementary chorus, bridge, and tension chords).
  2. **`MELODY`** — single notes locked to the active chord and key.
  3. **`SCALE`** — genre- and key-matched scale on white keys with upper-octave extensions on black keys.
- **Master Octave (`-` / `+`):** Moves the tonic, surrounding chords, bass, and right-hand scale together (`-4..+4`), keeping `AUTO LEAD` anchored to the new octave.

### `T1 MAIN` Encoders *(1st detent wakes overlay; subsequent turns edit)*

| Control | Turn | Click | Shift + Turn | Shift + Click |
| :--- | :--- | :--- | :--- | :--- |
| **Blue** | 24 Song Keys (`C MAJ`…`B MIN`) | Toggle **Latch** | — | Flip **MAJ / MIN** |
| **Ochre** | 12 Harmonic Sets | Toggle **T2 MAP** | **Right-Hand Mode** | — |
| **Grey** | 6 Classic Voicings | Toggle **AUTO / FIXED** | **Chord Notes** (`SET`, `3–8`) | — |
| **Red** | 12 Playstyles | **Alt Engine Overlay** *(Turn: `SAME / P1–P8` · Sh+Turn: Mode · Sh+Clk: `OFF/BASS/LEAD/B+L` · Clk: Close)* | **Gap / Rate** (`XS–WIDE` / `1/64–1/4`) | — |

### Utility Pages (`T1–T4`)

- **`T2 MAP`** — F–E chord map with colour-coded harmonic roles (`HOME`, `ANCHOR`, `BORROW`, `TENSION`, `PIVOT`). Encoder edits take effect immediately.
- **`T3 FEEL`** — Full-width 96-PPQN timing visualizer (`WIDE`/`1/4` fills edge-to-edge for all 12 playstyles), `GAP`/`RATE`, `SLOP` (`0–100%`) / `TIGHT` toggle, `LATCH`, `BPM`, and clock source.
- **`T4 INST`** — 4 encoder columns: **Notes** (`SET`, `3–8`), **Alt Engine** (`OFF / BASS / LEAD / B+L`), **Active Mode** (Bass mode or RH mode; `Shift` / Click for RH in `B+L`), and **Patch** (`SAME`, `P1–P8` with `SAME / SHARED / EXTRA` indicator).

---

## 12 Built-In Harmonic-Premise Sets

| # | Set | Premise | Major scale | Minor scale |
| :- | :--- | :--- | :--- | :--- |
| 1 | `PSYCH POP` | Dreamy `maj7`/`maj9`/`m9` clouds & modal interchange | `LYDIAN` | `DORIAN` |
| 2 | `INDIE ROCK` | Jangly `add9`/`madd9`/`sus2` guitars, `V/7` & `iv` lifts | `MAJOR` | `MINOR` |
| 3 | `CLASSIC POP` | Songwriting triads, slash basses, `V/vi` & `iv6` | `MAJOR` | `MINOR` |
| 4 | `BLUES / R&B` | Dominant `7`/`9`/`7#9` grooves, `#iv°7` & gospel `IV/V` | `BLUES` | `mBLUES` |
| 5 | `NEO-SOUL` | Lush `m11`/`maj9` extensions, altered `V/vi` & subs | `MAJOR` | `DORIAN` |
| 6 | `JAZZ BALLAD` | Songbook `ii–V–I`, `7b9`/`7alt` & tritone subs | `MAJOR` | `HARM m` |
| 7 | `SHOEGAZE` | Swirling `add9`/`maj7#11`/`sus2` walls & mediants | `LYDIAN` | `MINOR` |
| 8 | `FOLK` | Open acoustic triads, `sus2`/`sus4` & drone basses | `MIXO` | `DORIAN` |
| 9 | `CINEMATIC` | Minor epic, chromatic mediants, Dorian `IV` & brass | `LYDIAN` | `MINOR` |
| 10 | `CITY POP` | Royal Road `IV–V–iii–vi`, slash dominants & `9`ths | `MAJOR` | `DORIAN` |
| 11 | `BOSSA / MPB` | Rio `6/9` tonics, `m6/9` lines & `7#11`/`7b13` subs | `LYDIAN` | `HARM m` |
| 12 | `ANDALUSIAN` | Flamenco Phrygian `i–bVII–bVI–V` & Hijaz pivots | `HIJAZ` | `PHRYG` |

---

## Playstyles, Voicings & Bass Modes

- **Playstyles (12):** `BLOCK`, `STRUM v`, `STRUM ^`, `STRUM ^v`, `STRUM ~`, `HARP ^`, `HARP v`, `HARP ^v` (2-octave), `ARP ^`, `ARP v`, `ARP ^v`, `PULSE`.
- **Voicings (6):** `CLOSE`, `INV 1`, `INV 2`, `DROP 2`, `WIDE`, `HIGH` — paired with `NOTES: SET / 3–8` and `AUTO LEAD` / `FIXED`.
- **Bass Modes (5, deterministic):** `SLASH` (-1 oct written bass), `ROOT` (-1 oct chord root), `SUB` (-2 oct slash sub), `PEDAL` (tonic drone), `SOLO` (bass only, chords muted).

---

## Install on OP-1 Field (OS 1.7.3)

1. Grab the pre-built **`lotus.pack`** from this repo root or [Releases](https://github.com/jacklear/openfield-lotus/releases).
2. Install it alongside `base.pack` (**Base 59+** recommended for Extra Sound Bass/Lead) via the OpenField web installer or Disk Mode (`user/pk` / `packs`).
3. Reboot, enter **Synth** mode, press **`Shift + Seq`**, and select **`lotus`**.
4. *(Safe boot: hold `help` during power-on to boot without packs for one session.)*

---

## Build, Test & Regenerate Screenshots

### 1. Run validations, host C++ tests & JS simulator checks

```bash
bash scripts/test.sh
```

Checks generated harmonic set tables (`scripts/gen_sets.py --check`), confirms zero Blackfin-unsafe runtime `/` or `%` operators in `src/`, compiles and runs the full C++ unit test suite (`tests/lotus_test.cpp`), and validates `sim/lotus_sim.js`.

### 2. Build `lotus.pack` for OP-1 Field (OS 1.7.3)

```bash
git clone https://github.com/LaP0573/open-field open-field
git clone https://github.com/etcetc000/open-xy open-field/open-xy
python3 open-field/open-xy/sdk.py toolchain fetch
bash scripts/build.sh
cp out/lotus.pack lotus.pack
```

`scripts/build.sh` builds `out/lotus.pack`, runs `pack_build.py check`, and verifies zero forbidden libgcc division symbols.

### 3. Regenerate UI screenshots & catalog thumbnail

```bash
python3 scripts/render_docs_images.py
```

Uses the real 5×7 font table extracted from `open-field/module/build_r6b_paint.cpp` and renders all 9 hardware-exact PNGs plus the transparent 5:4 `thumb.png` into `docs/img/`.

---

## Repository Layout

| Path | Description |
| --- | --- |
| `src/` | Pack source: `lotus.cpp` (OpenField hooks & input), `lotus_engine.h` (96-PPQN scheduler, slop, Alt Engine), `lotus_theory.h` (voicings, bass, scales), `lotus_sets.h` (generated 12-set table), `lotus_ui.h` (`480×224` renderer) |
| `sets/` | Source definitions for the 12 harmonic-premise sets |
| `sim/` | Standalone browser simulator (`index.html`, `lotus_sim.js`) with Web Audio synth |
| `tests/` | Host C++ test suite (`lotus_test.cpp`) covering theory, voicings, bass, slop, Alt Engine, and UI bounds |
| `scripts/` | `gen_sets.py`, `test.sh`, `build.sh`, `render_docs_images.py` |
| `docs/img/` | Hardware-exact UI screenshots (`main`, `key`, `set`, `voicing`, `perform`, `alt`, `map`, `feel`, `inst`) + `thumb.png` |
| `manual.md` | Full hardware user manual (formatted for GitHub & the OpenField catalog) |
| `recipe.json` | OpenField pack build recipe (Level 7, `places: 0`, `lotus_state` tape persistence) |
| `changes.json` | Pack release changelog |
| `lotus.pack` | Pre-built verified OP-1 Field OS 1.7.3 pack binary |
