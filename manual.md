# lotus

An Orchid-inspired harmonic chord sequencer for the OP-1 Field. Pick a song key and one of 12 style-based chord sets, then play rich chords with one finger, rotate voicings smoothly, strum or harp across 96 PPQN, and pair with an independent bass sound and right-hand scale or melody.

![LOTUS main screen](docs/img/main.png)

## Open lotus

`shift` + `seq`

In **Synth** mode, select **lotus** at the end of the sequencer list. Press `seq` to toggle it on and off like the built-in sequencers.

Switch between the four pages using the tape keys:

`T1` / `T2` / `T3` / `T4`

- `T1`: **MAIN** — minimal lotus display with petal-tip note names, active chord, song key, octave, and playstyle
- `T2`: **MAP** — keyboard cheat-sheet showing every chord and harmonic role
- `T3`: **FEEL** — 96-PPQN timing waterfall, gap/rate, slop, latch, and clock readout
- `T4`: **INST** — chord note count, bass routing, right-hand sound, and voicing controls

> While `lotus` is stopped, the standard SEQ OFF notice appears over the screen and every sounding note is stopped cleanly.

## Keyboard layout

The left octave (**F–E**) plays **Bank A** chords. In every key and every set, the `C` key plays the **I** (or **i**) tonic chord for the selected song key.

- White keys (`F`, `G`, `A`, `B`, `C`, `D`, `E`) play core progression chords such as `IV`, `V`, `vi`, `I`, `ii`, and `iii`
- Black keys (`F#`, `G#`, `A#`, `C#`, `D#`) play borrowed chords, modal interchange, tritone subs, and chromatic pivots

![Chord map screen](docs/img/map.png)

The right octave (**F–E**) follows your chosen **Right-Hand Mode** (`24-CHORD`, `MELODY`, or `SCALE`), switched with hold `shift`, turn `ochre`.

## Main screen

On `T1`, turning any encoder one click wakes that parameter's overlay without changing the value. Keep turning to adjust it.

- `blue`: turn to cycle all 24 song keys (`C MAJ`, `C MIN` through `B MIN`). Press to toggle latch. Press `shift` + `blue` to flip between **MAJ** and **MIN**
- `ochre`: turn to cycle the 12 harmonic sets. Press to peek at **MAP**. Hold `shift` and turn to switch the right-hand mode (`24-CHORD`, `MELODY`, `SCALE`)
- `grey`: turn to rotate the Orchid voicing dial (`-6` to `+6`). Press to open the **RH SOUND** menu. Hold `shift` and turn to pick chord note count (`SET`, `3`–`8`)
- `red`: turn to pick the playstyle (`BLOCK`, `STRUM`, `HARP`, `ARP`, `PULSE`). Press to open the **BASS MENU**. Hold `shift` and turn to adjust gap or rate

> Focus overlays stay on screen for 3.5 seconds after your last turn, then return to the lotus view automatically.

## Master octave

`-` / `+`

Use the OP-1 Field's physical keyboard octave keys to move up or down from **-4** to **+4**. The active octave appears at the top center of `T1` (`OCT 0`, `OCT +1`, `OCT -1`).

Moving the master octave shifts the `C` tonic chord, all surrounding chords around it, the bass note, and the right-hand scale together by exact octaves. Held or latched chords revoice immediately, and **AUTO LEAD** shifts with you instead of snapping back.

## Harmonic sets

Each set holds 24 curated chords (Bank A and Bank B) that adapt cleanly to both **MAJ** and **MIN** in all 12 keys.

![Harmonic set picker](docs/img/set.png)

| Set | Style | Harmonic flavor |
| --- | --- | --- |
| PSYCH POP | Dreamy | maj7, maj9, m9 clouds and modal lift |
| INDIE ROCK | Bright | add9, sus2, V/7 and iv turns |
| CLASSIC POP | Songwriting | Triads, slash basses, V/vi and iv6 |
| BLUES / R&B | Groove | Dominant 7/9, #ivo7 and gospel IV/V |
| NEO-SOUL | Lush | m11, maj9 extensions and altered subs |
| JAZZ BALLAD | Songbook | ii-V-I, 7b9 and tritone subs |
| SHOEGAZE | Atmospheric | add9, maj7#11 and wide mediants |
| FOLK | Acoustic | Open triads, sus2/sus4 and drones |
| CINEMATIC | Epic | Minor heroics, Dorian IV and mediants |
| CITY POP | Polished | Royal Road IV-V-iii-vi and slash 9ths |
| BOSSA / MPB | Warm | 6/9 tonics, m6/9 and 7#11/b13 colors |
| ANDALUSIAN | Phrygian | i-bVII-bVI-V and Hijaz pivots |

## Voicing dial

Turn `grey` on `T1` to open the 4-octave keyboard overlay and rotate chord tones smoothly like the Orchid voicing dial.

![Orchid voicing dial](docs/img/voicing.png)

- Positive steps (`+1` to `+6`) move the lowest chord tone up by an octave to the next open slot
- Negative steps (`-1` to `-6`) drop the highest chord tone down by an octave
- `NOTES` sets how many voices build each chord: `SET` keeps each chord's natural size, or choose `3` through `8`
- On `T4`, press `red` to toggle **AUTO** (smooth voice leading between chords) and **DIAL** (exact inversion position)

## Playstyles and feel

Press `T3` to open **FEEL**. All humanization and timing controls live here.

![Feel and timing screen](docs/img/feel.png)

- `blue`: choose playstyle — `BLOCK`, `STRUM v`, `STRUM ^`, `STRUM ^v`, `STRUM ~`, `HARP ^`, `HARP v`, `HARP ^v`, `ARP ^`, `ARP v`, `ARP ^v`, `PULSE`
- `ochre`: set **GAP** (`XS` to `WIDE`) for strums/harps or **RATE** (`1/64` to `1/4`) for arps and pulse
- `grey`: adjust **SLOP** (`0%` to `100%`) for timing and velocity feel. Press to toggle tight/sloppy
- `red`: press to toggle **LATCH**. Hold `shift` and turn to adjust gap or rate

## Instruments, bass and right hand

Press `T4` to open **INST** and configure chord density, bass routing, and right-hand sound across your 8 synth patches (requires OpenField Base 59+ for extra simultaneous synth sounds).

![Instruments screen](docs/img/inst.png)

- `blue`: set chord note count (`SET`, `3`–`8`). Press to toggle latch
- `ochre`: choose bass mode (`OFF`, `SLASH`, `ROOT`, `ROOT+5`, `SOLO`). Press to cycle bass patch `P1`–`P8`
- `grey`: pick right-hand sound (`LIVE` or `P1`–`P8`). Press to cycle right-hand mode (`24-CHORD`, `MELODY`, `SCALE`)
- `red`: rotate voicing (`-6` to `+6`). Press to toggle **AUTO** voice leading and **DIAL** mode

> On `T1`, press `grey` for the **RH SOUND** menu (turn `grey` for patch, hold `shift` and turn `grey` for mode) or press `red` for the **BASS MENU** (turn `red` for patch `OFF` or `1`–`8`, hold `shift` and turn `red` for bass mode).

## Right-hand modes

Hold `shift` and turn `ochre` on `T1` (or press `grey` on `T4`) to pick how the upper octave (`F`–`E`) plays:

- **24-CHORD**: 12 complementary chorus, bridge, and tension chords (Bank B)
- **MELODY**: single notes dynamically locked to the active chord and key
- **SCALE**: a genre- and key-matched scale across the 7 white keys (`LYDIAN`, `DORIAN`, `PHRYG`, `MIXO`, `BLUES`, `mBLUES`, `HARM m`, `HIJAZ`, `MAJOR`, `MINOR`), with upper-octave extensions on the black keys

## Saving and persistence

- Settings are saved inside each **tape** automatically (OpenField Level 7 persistence, key `lotus_state`)
- `lotus` declares the disk folder `user/pf/lotus/` and makes **zero firmware patches** (`places: 0`)
- To start your OP-1 Field without any packs for one session, hold `help` while turning it on
