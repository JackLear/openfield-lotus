# lotus

An Orchid-inspired harmonic chord sequencer for the OP-1 Field running [OpenField](https://github.com/LaP0573/open-field) (OS 1.7.3). Pick any of 24 major/minor song keys and one of 12 curated, style-based chord sets (288 chords total), then play rich chords with one finger, shape them with six classic voicings and automatic voice leading, articulate them across 96 PPQN with 12 strum/harp/arp/pulse playstyles, and run a dedicated **Alt Engine** (`BASS`, `LEAD`, or shared `B+L`) alongside your live chord patch.

![LOTUS main screen](docs/img/main.png)

## Contents

1. [Opening lotus & page overview](#opening-lotus--page-overview)
2. [Keyboard layout & master octave](#keyboard-layout--master-octave)
3. [T1: MAIN & encoder overlays](#t1-main--encoder-overlays)
4. [Song key (blue)](#song-key-blue)
5. [Harmonic sets (ochre)](#harmonic-sets-ochre)
6. [Classic voicings (grey)](#classic-voicings-grey)
7. [Playstyles (red turn)](#playstyles-red-turn)
8. [Alt Engine overlay (red click)](#alt-engine-overlay-red-click)
9. [T2: MAP — keyboard chord map](#t2-map--keyboard-chord-map)
10. [T3: FEEL — 96-PPQN timing, gap/rate & slop](#t3-feel--96-ppqn-timing-gaprate--slop)
11. [T4: INST — instruments & Alt Engine](#t4-inst--instruments--alt-engine)
12. [Deterministic bass modes](#deterministic-bass-modes)
13. [Right-hand modes & built-in scales](#right-hand-modes--built-in-scales)
14. [Complete controls cheat sheet](#complete-controls-cheat-sheet)
15. [Persistence, polyphony & troubleshooting](#persistence-polyphony--troubleshooting)

---

## Opening lotus & page overview

`shift` + `seq`

In **Synth** mode, select **lotus** from the sequencer list. Press `seq` to toggle it on and off like the built-in sequencers. When `lotus` is stopped, OpenField shows the standard `SEQ OFF` notice and every sounding chord, bass, and lead note stops cleanly.

Switch between the four pages using the tape keys:

`T1` / `T2` / `T3` / `T4`

| Page | Name | Purpose |
| --- | --- | --- |
| `T1` | **MAIN** | Minimal lotus blossom with petal-tip note names, active chord & Roman role, song key, `OCT` badge, harmonic set, bass activity bar, playstyle, and live voice pips |
| `T2` | **MAP** | F–E keyboard chord cheat-sheet showing every chord name, Roman role, and role colour across Bank A or Bank B |
| `T3` | **FEEL** | Full-width 96-PPQN timing visualizer, playstyle, gap/rate, slop/tight control, latch toggle, BPM, and clock source |
| `T4` | **INST** | Four-column instrument view for chord note count (`SET`, `3–8`), **Alt Engine** (`OFF` / `BASS` / `LEAD` / `B+L`), active mode, and patch (`SAME`, `P1–P8`) |

---

## Keyboard layout & master octave

The OP-1 Field's 24-key keyboard (`F` to `E` × 2) is split into two musical halves:

### Left octave (`F–E`, keys 0–11) — Bank A chords

In **every** song key and **every** harmonic set, the **`C` key** always plays the **`I`** (or **`i`**) tonic chord for your selected song key.

- **White keys (`F`, `G`, `A`, `B`, `C`, `D`, `E`)**: Core progression chords (`IV/iv`, `V`, `vi/bVI`, `V/7` or `bVII`, `I/i`, `ii`, `iii/bIII`) that naturally chain into classic progressions.
- **Black keys (`F#`, `G#`, `A#`, `C#`, `D#`)**: Genre-specific borrowed chords, modal interchange, tritone substitutions, and chromatic pivots.

### Right octave (`F–E`, keys 12–23) — switchable right-hand mode

Hold `shift` and turn `ochre` on `T1`/`T2` (or configure on `T4 INST`) to switch the right octave between:

1. **`24-CHORD`** *(default)* — **Bank B**: 12 complementary chorus, bridge, turnaround, and tension chords.
2. **`MELODY`** — single-note soloing dynamically locked to the active chord and key.
3. **`SCALE`** — a genre- and key-matched scale across the 7 white keys, with upper-octave extensions on the 5 black keys.

External MIDI notes received in Synth mode are folded cleanly into Bank A or Bank B when outside the `F3–E5` window.

### Master octave (`-` / `+`)

Use the OP-1 Field's physical keyboard octave keys (`-` / `+`) to transpose from **`-4`** to **`+4`**. The current value appears at the top center of `T1 MAIN` (`OCT 0`, `OCT +1`, `OCT -1`, etc.).

Moving the master octave transposes the `C` tonic chord, every surrounding chord, the bass note, and the right-hand scale together by exact octaves. Held or latched chords revoice immediately, and **AUTO LEAD** shifts with you instead of snapping back.

---

## T1: MAIN & encoder overlays

On `T1 MAIN`, **turning any encoder one detent wakes that parameter's overlay without changing the value**. Keep turning to edit. Overlays stay on screen for 3.5 seconds after your last turn, then return cleanly to the lotus view.

| Encoder (`T1 MAIN`) | Turn (2nd+ detent) | Click | Shift + Turn | Shift + Click |
| --- | --- | --- | --- | --- |
| **Blue** | Cycle 24 song keys (`C MAJ`, `C MIN`…`B MIN`) | Toggle **Latch** | — | Flip **MAJ / MIN** |
| **Ochre** | Cycle 12 harmonic sets | Toggle **T2 MAP** peek | Cycle **Right-Hand Mode** (`24-CHORD`, `MELODY`, `SCALE`) | — |
| **Grey** | Cycle 6 classic voicings | Toggle **AUTO LEAD / FIXED** | Cycle **Chord Notes** (`SET`, `3–8`) | — |
| **Red** | Cycle 12 playstyles | Open **Alt Engine** overlay | Cycle **Gap / Rate** | — |

The bottom bar of `T1 MAIN` shows the active chord name and Roman role on the left, the active playstyle and up to 6 live synth voice pips on the right, and a horizontal red bar beneath the lotus stem whenever an Alt Engine bass note is sounding.

---

## Song key (blue)

Turn `blue` on `T1 MAIN` to open the Song Key overlay.

![Song key overlay](docs/img/key.png)

- Displays the active key in large white text with neighboring keys on either side (`D MIN` · `Eb MAJ` · `Eb MIN`).
- A 12-pip chromatic bar tracks the pitch class (`C`–`B`), paired with `MAJ` and `MIN` pills.
- Press `blue` to toggle **Latch** (`LATCH ON` / `LATCH OFF` readout at the bottom).
- Press `shift` + `blue` to flip between parallel **MAJ** and **MIN** without leaving your key center.

All 12 harmonic sets adapt cleanly to **both** Major and Minor in all 12 chromatic keys (24 keys total).

---

## Harmonic sets (ochre)

Turn `ochre` on `T1 MAIN` to open the Harmonic Set picker.

![Harmonic set picker](docs/img/set.png)

- Shows the set number (`01/12`–`12/12`), full set name, a 12-pip index bar, and a 4-chord preview (`C`, `F`, `G`, `A` signature chords) resolved live for your current key and `MAJ`/`MIN` mode.
- The bottom line displays your active key and matched right-hand scale (`SCL:MAJOR`, `SCL:DORIAN`, etc.) when **SCALE** mode is active, or your current **RH** mode otherwise.

Each set holds 24 curated chords (Bank A + Bank B = 288 chords total):

| # | Set | Style | Harmonic flavor | Major scale | Minor scale |
| --- | --- | --- | --- | --- | --- |
| 1 | `PSYCH POP` | Dreamy | `maj7`, `maj9`, `m9` clouds & modal lift | `LYDIAN` | `DORIAN` |
| 2 | `INDIE ROCK` | Bright | `add9`, `madd9`, `sus2`, `V/7` & `iv` turns | `MAJOR` | `MINOR` |
| 3 | `CLASSIC POP` | Songwriting | Triads, slash basses, `V/vi` & `iv6` | `MAJOR` | `MINOR` |
| 4 | `BLUES / R&B` | Groove | Dominant `7`/`9`/`7#9`, `#iv°7` & gospel `IV/V` | `BLUES` | `mBLUES` |
| 5 | `NEO-SOUL` | Lush | `m11`, `maj9` extensions & altered subs | `MAJOR` | `DORIAN` |
| 6 | `JAZZ BALLAD` | Songbook | `ii–V–I`, `7b9`/`7alt` & tritone subs | `MAJOR` | `HARM m` |
| 7 | `SHOEGAZE` | Atmospheric | `add9`, `maj7#11`, `sus2` & wide mediants | `LYDIAN` | `MINOR` |
| 8 | `FOLK` | Acoustic | Open triads, `sus2`/`sus4` & drone basses | `MIXO` | `DORIAN` |
| 9 | `CINEMATIC` | Epic | Minor heroics, Dorian `IV` & chromatic mediants | `LYDIAN` | `MINOR` |
| 10 | `CITY POP` | Polished | Royal Road `IV–V–iii–vi` & slash `9`ths | `MAJOR` | `DORIAN` |
| 11 | `BOSSA / MPB` | Warm | `6/9` tonics, `m6/9` & `7#11`/`7b13` colours | `LYDIAN` | `HARM m` |
| 12 | `ANDALUSIAN` | Phrygian | Flamenco `i–bVII–bVI–V` & Hijaz pivots | `HIJAZ` | `PHRYG` |

---

## Classic voicings (grey)

Turn `grey` on `T1 MAIN` to open the 4-octave keyboard voicing overlay.

![Classic chord voicings](docs/img/voicing.png)

- Highlights every sounding chord note (white = lowest tone, light grey = upper tones) plus the active Alt Engine bass note (red) inside an adaptive 4-octave keyboard window (default `C2–B5`, shifting automatically if your master octave moves out of view).
- Displays a span bracket above the chord, exact note names with octaves below the keys, and the current `NOTES` count + `AUTO LEAD` / `FIXED` status.

| Voicing | Shape |
| --- | --- |
| `CLOSE` | Root position stacked tightly |
| `INV 1` | Lowest tone lifted an octave (1st inversion) |
| `INV 2` | Lowest two tones lifted an octave (2nd inversion) |
| `DROP 2` | Second-highest tone dropped an octave for open warmth |
| `WIDE` | Alternating tones lifted an octave for wide stereo-like spread |
| `HIGH` | Full chord shifted up one octave |

- **`NOTES`** (`shift` + `grey` turn on `T1`/`T2`, or `blue` turn on `T4 INST`): **`SET`** keeps each chord's natural note count from the harmonic set, or pick **`3`–`8`** to lock a fixed chord size.
- **Voice Leading** (press `grey` on `T1`/`T2`): toggles between **`AUTO LEAD`** (moves voices by the smallest intervals from the previous chord for smooth transitions) and **`FIXED`** (always keeps the exact voicing shape).

---

## Playstyles (red turn)

Turn `red` on `T1 MAIN` to open the Playstyle overlay.

![Playstyle overlay](docs/img/perform.png)

- Shows the active playstyle in large white text, a visual motion contour of the note timing arc (white dot = first note, red dots = subsequent notes), and the current **GAP** (`XS`–`WIDE`) or **RATE** (`1/64`–`1/4`) below.
- Hold `shift` and turn `red` to widen or tighten the gap/rate live while playing.

| Playstyle | Type | Behavior | Timing control |
| --- | --- | --- | --- |
| `BLOCK` | Chord | All chord tones strike simultaneously | `GAP` (ignored unless `SLOP > 0`) |
| `STRUM v` | Strum | Low → high roll across the chord | `GAP` (`XS`–`WIDE`) |
| `STRUM ^` | Strum | High → low reverse roll | `GAP` (`XS`–`WIDE`) |
| `STRUM ^v` | Strum | Low → high → low bounce | `GAP` (`XS`–`WIDE`) |
| `STRUM ~` | Strum | Alternates down and up on each chord press | `GAP` (`XS`–`WIDE`) |
| `HARP ^` | Harp | 2-octave cascading upward glissando | `GAP` (`XS`–`WIDE`) |
| `HARP v` | Harp | 2-octave cascading downward glissando | `GAP` (`XS`–`WIDE`) |
| `HARP ^v` | Harp | 2-octave Orchid-style up + down sweep | `GAP` (`XS`–`WIDE`) |
| `ARP ^` | Arp | Clock-locked ascending arpeggio | `RATE` (`1/64`–`1/4`) |
| `ARP v` | Arp | Clock-locked descending arpeggio | `RATE` (`1/64`–`1/4`) |
| `ARP ^v` | Arp | Clock-locked ping-pong arpeggio | `RATE` (`1/64`–`1/4`) |
| `PULSE` | Rhythm | Clock-locked repeating chord hits | `RATE` (`1/64`–`1/4`) |

---

## Alt Engine overlay (red click)

Press `red` on `T1 MAIN` to open the minimal centered **Alt Engine** overlay. It follows the exact visual grammar of the other encoder menus so you can quickly switch bass/lead patches and modes without leaving `T1`.

![Alt Engine overlay](docs/img/alt.png)

- **Top red bar & engine label**: Shows `ALT OFF`, `BASS`, `LEAD`, or `BASS + LEAD`.
- **Centered hero value**: Shows `OFF`, `SAME`, or `PATCH 1`–`PATCH 8`.
- **Floating 9-slot strip (`S 1 2 3 4 5 6 7 8`)**: Highlights the selected slot with a thick bar — **red** when routed to an extra synth engine, or **blue** when routed to `SAME` / the live chord synth slot. The live chord synth slot always shows a small blue underline tick beneath its number.
- **Bottom `[SHIFT]` row**: Displays the current Shift-layer parameters (`MODE:<BASS>  ALT:BASS`, `ALT:B+L`, `RH:<SCALE|MODE>  ALT:LEAD`, or `ALT:OFF`). The `[SHIFT]` badge is outlined red at rest and flips to a solid white inverted badge whenever `shift` is held.

| Action inside Alt Engine overlay | Result |
| --- | --- |
| Turn `red` | Cycle patch (`SAME`, `P1`–`P8`) |
| Hold `shift` + turn `red` | Cycle bass mode (`BASS`/`B+L`), right-hand mode (`LEAD`), or Alt Engine (`OFF`) |
| Press `shift` + `red` | Cycle Alt Engine (`OFF` → `BASS` → `LEAD` → `B+L`) |
| Press `red` | Close the overlay |
| Turn or press `blue`, `ochre`, or `grey` | Close the overlay and pass control back to `T1 MAIN` |

---

## T2: MAP — keyboard chord map

Press `T2` (or press `ochre` on `T1 MAIN`) to view the F–E chord map for the active song key, set, voicing, and bank (`B:A` or `B:B`).

![Chord map screen](docs/img/map.png)

- Cards are laid out physically like the OP-1 Field's black and white keys.
- The top edge of each card is colour-coded by harmonic role:
  - **White**: Home tonic (`I` / `i`)
  - **Blue**: Core diatonic anchor (`ii`, `iii`, `IV`, `V`, `vi`)
  - **Ochre**: Borrowed / modal interchange chord
  - **Red**: Tension / dominant alteration
  - **Purple**: Chromatic pivot / secondary dominant
- The currently held or latched chord lights up solid **blue** (Bank A white keys) or **ochre** (black keys).
- On `T2 MAP`, encoder edits take effect **immediately** (no wake detent required), and pressing `red` cycles the Alt Engine (`OFF` / `BASS` / `LEAD` / `B+L`).

---

## T3: FEEL — 96-PPQN timing, gap/rate & slop

Press `T3` to open **FEEL**. All timing feel and humanization settings live on this page.

![Feel and timing screen](docs/img/feel.png)

- The **left timing visualizer** dynamically adapts to all 12 playstyles (`BLOCK`, `STRUM v/^/^v/~`, 2-octave `HARP ^/v/^v`, `ARP ^/v/^v`, and `PULSE`). Every variant scales cleanly across the full track width so `WIDE` / `1/4` spans edge-to-edge without clipping.
  - Primary bars are drawn in blue (flashing white as each note fires); octave-2 harp notes and `STRUM ~` return ghosts render in dimmer blue; `SLOP > 0` adds grey onset jitter ticks (and subtle row stagger on `BLOCK` and `PULSE`).
- The **right panel** displays `GAP`/`RATE`, `TIGHT` or `SLOP %` with a fill bar, the `LATCH ON/OFF` toggle, `BPM`, and clock source (`CLK INT` or `CLK EXT`).

### Gap & rate values (96 PPQN)

| Step | `GAP` label | Strum ticks | Harp ticks | `RATE` label | Arp / Pulse ticks |
| --- | --- | --- | --- | --- | --- |
| 0 | `XS` | 2 | 2 | `1/64` | 6 |
| 1 | `S` | 4 | 3 | `1/32` | 12 |
| 2 | `M` | 6 | 5 | `1/16T` | 16 |
| 3 | `M+` | 10 | 8 | `1/16` | 24 |
| 4 | `L` | 16 | 12 | `1/8T` | 32 |
| 5 | `XL` | 24 | 18 | `1/8` | 48 |
| 6 | `WIDE` | 36 | 24 | `1/4` | 96 |

### T3 FEEL controls

| Encoder | Turn | Click | Shift + Turn | Shift + Click |
| --- | --- | --- | --- | --- |
| **Blue** | Cycle playstyle (`0–11`) | Toggle **Latch** | — | — |
| **Ochre** | Cycle **GAP / RATE** | — | — | — |
| **Grey** | Adjust **SLOP** (`0–100%` in 5% steps) | Toggle **TIGHT / SLOPPY** | — | Toggle **TIGHT / SLOPPY** |
| **Red** | Toggle **Latch** | Toggle **Latch** | Cycle **GAP / RATE** | Toggle **TIGHT / SLOPPY** |

> Turning **SLOP** up adds genuine per-note 96-PPQN timing jitter and velocity variation across `BLOCK`, `STRUM`, `HARP`, `ARP`, and `PULSE`. Pressing **TIGHT / SLOPPY** remembers your last non-zero slop amount (default `55%`).

---

## T4: INST — instruments & Alt Engine

Press `T4` to open **INST**. To keep audio rock-solid with zero DSP dropouts on the OP-1 Field, `lotus` runs at most **two synth engines at once**: your live chord patch plus **one** optional Extra Sound engine (via OpenField Base 59+).

![Instruments screen](docs/img/inst.png)

The header shows your live routing summary (`P1 + B+L:P8`), and the four vertical columns map directly to the four hardware encoders:

1. **Blue — `NOTES`**: Chord voice count (`SET` natural size from the harmonic set, or fixed `3–8`), shown with a stepped bar graph and `LATCH` badge.
2. **Ochre — `ALT`**: Choose which voices use the Alt Engine:
   - `OFF` — chords only (1 engine)
   - `BASS` — dedicated bass voice (up to 2 engines)
   - `LEAD` — dedicated right-hand `MELODY` / `SCALE` voice (up to 2 engines)
   - `B+L` — **Bass + Lead share one single extra patch**, giving you chords + bass + lead while still running only **2 engines max**
3. **Grey — Active mode**: Selects **Bass mode** when `ALT` is `BASS` or `B+L`, or **Right-Hand mode** when `ALT` is `LEAD` or `OFF`. In `B+L`, hold `shift` (or press `grey`) to change the right-hand mode (`RH SC` / `RH ML` / `RH CH`).
4. **Red — `PATCH`**: Choose `SAME` (plays on your live chord synth) or `P1–P8` (OP-1 Field synth presets 1–8). The bottom badge highlights **`SAME`**, **`SHARED`** (matches your live chord slot), or **`EXTRA`** (runs on a separate Extra Sound engine).

### T4 INST controls

| Encoder | Turn | Click | Shift + Turn | Shift + Click |
| --- | --- | --- | --- | --- |
| **Blue** | `NOTES` (`SET`, `3–8`) | Toggle **Latch** | — | — |
| **Ochre** | `ALT` (`OFF`, `BASS`, `LEAD`, `B+L`) | Cycle `ALT` | — | — |
| **Grey** | Bass mode (`BASS`/`B+L`) or RH mode (`OFF`/`LEAD`) | Cycle Bass mode (`BASS`) or RH mode (`OFF`/`LEAD`/`B+L`) | RH mode (when `B+L`) | Cycle RH mode (when `B+L`) |
| **Red** | `PATCH` (`SAME`, `P1–P8`) | Cycle `PATCH` | — | — |

---

## Deterministic bass modes

All five bass modes are strictly deterministic — pressing the same chord always plays the exact same bass note:

| Mode | Note played |
| --- | --- |
| `SLASH` | Written slash/inversion bass tone, 1 octave below chords |
| `ROOT` | Always the chord root, 1 octave below chords |
| `SUB` | Deep sub-bass following the slash bass, 2 octaves below chords |
| `PEDAL` | Steady song-key tonic pedal held beneath every chord |
| `SOLO` | Bass line only (chord voices muted) |

---

## Right-hand modes & built-in scales

Configure the right octave (`F–E`, keys 12–23) with `shift` + `ochre` on `T1`/`T2` or via `T4 INST`:

- **`24-CHORD`** — plays **Bank B** (12 additional chorus, bridge, and tension chords for the active set and key).
- **`MELODY`** — single notes dynamically snapped to the active chord and key.
- **`SCALE`** — plays the active set's matched scale across the **7 white keys** (`F–E`) ascending from the song tonic, with **5 upper-octave extensions** on the black keys.

Built-in scales (automatically switched when changing sets or flipping `MAJ`/`MIN`):

`MAJOR` · `DORIAN` · `PHRYG` · `LYDIAN` · `MIXO` · `MINOR` · `HARM m` · `BLUES` · `mBLUES` · `HIJAZ`

---

## Complete controls cheat sheet

| Page | Blue | Ochre | Grey | Red |
| --- | --- | --- | --- | --- |
| **`T1 MAIN`** *(1st turn wakes)* | Turn: Song Key · Clk: Latch · Sh+Clk: MAJ/MIN | Turn: Set · Clk: `T2 MAP` · Sh+Turn: RH Mode | Turn: Voicing · Clk: AUTO/FIXED · Sh+Turn: Notes | Turn: Playstyle · Clk: **Alt Menu** · Sh+Turn: Gap/Rate |
| **`Red Click` Menu** | Turn/Clk: Close | Turn/Clk: Close | Turn/Clk: Close | Turn: Patch · Sh+Turn: Mode/RH/Alt · Sh+Clk: Alt · Clk: Close |
| **`T2 MAP`** *(instant edit)* | Turn: Song Key · Clk: Latch · Sh+Clk: MAJ/MIN | Turn: Set · Clk: `T1 MAIN` · Sh+Turn: RH Mode | Turn: Voicing · Clk: AUTO/FIXED · Sh+Turn: Notes | Turn: Playstyle · Clk: Cycle Alt · Sh+Turn: Gap/Rate |
| **`T3 FEEL`** | Turn: Playstyle · Clk: Latch | Turn: Gap/Rate | Turn: Slop · Clk/Sh+Clk: Tight/Sloppy | Turn: Latch · Clk: Latch · Sh+Turn: Gap/Rate · Sh+Clk: Tight/Sloppy |
| **`T4 INST`** | Turn: Notes · Clk: Latch | Turn/Clk: Alt Engine | Turn: Bass/RH Mode · Clk: Mode/RH · Sh (B+L): RH Mode | Turn/Clk: Patch (`SAME`, `P1–P8`) |
| **Global** | `T1–T4`: switch page | `-` / `+`: Master Octave (`-4..+4`) | `seq`: run/stop | `shift + seq`: open `lotus` |

---

## Persistence, polyphony & troubleshooting

- **Per-tape persistence**: All parameters (key, minor mode, set, voicing, chord note count, auto lead, playstyle, gap/rate, slop, latch, right-hand mode, Alt Engine, bass mode, and patch slots) save automatically inside each **tape** via OpenField Level 7 persistence (key `lotus_state`).
- **Disk folder**: Declares `user/pf/lotus/` and makes **zero firmware patches** (`places: 0`).
- **Polyphony**: Respects the OP-1 Field's 6-voice live synth limit with clean FIFO voice stealing and zero stuck notes on release, mode changes, or `seq` stop.
- **Extra Sound support**: Selecting a patch slot different from your live chord synth requires **Base 59+** Extra Sounds. If Extra Sounds are unavailable, `lotus` still plays cleanly on your live chord synth.
- **Audio dropouts**: Prefer **`B+L`** (shared Bass + Lead on 1 extra patch) or **`SAME`** instead of juggling three separate engines.
- **Safe boot**: To start your OP-1 Field without any packs for one session, hold `help` while turning it on.
