/* LOTUS Browser Simulator: Web Audio + 480x224 Canvas mirroring src/lotus_theory.h, lotus_engine.h, lotus_ui.h */
(function () {
  const SETS = window.LOTUS_HARMONIC_SETS || [];
  const NOTE_NAMES = ["C", "Db", "D", "Eb", "E", "F", "Gb", "G", "Ab", "A", "Bb", "B"];
  const SHARP_NAMES = ["C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"];
  const KEY_LABELS = ["F", "F#", "G", "G#", "A", "A#", "B", "C", "C#", "D", "D#", "E"];
  const ROLE_NAMES = ["HOME", "ANCHOR", "BORROW", "TENSN", "PIVOT"];
  const CHORD_NOTES_SET = 0;
  const CHORD_NOTES_MIN = 3;
  const CHORD_NOTES_MAX = 8;
  const VOICING_MIN = -6;
  const VOICING_MAX = 6;
  const OCT_MIN = -4;
  const OCT_MAX = 4;
  const PERF_NAMES = [
    "BLOCK", "STRUM v", "STRUM ^", "STRUM ^v", "STRUM ~",
    "HARP ^", "HARP v", "HARP ^v", "ARP ^", "ARP v", "ARP ^v", "PULSE"
  ];
  const RH_NAMES = ["24-CHORD", "MELODY", "SCALE"];
  const BASS_NAMES = ["OFF", "SLASH", "ROOT", "ROOT+5", "SOLO"];
  const STRUM_GAPS = [2, 4, 6, 10, 16, 24, 36];
  const HARP_GAPS = [2, 3, 5, 8, 12, 18, 24];
  const ARP_GAPS = [6, 12, 16, 24, 32, 48, 96];
  const GAP_LABELS = ["XS", "S", "M", "M+", "L", "XL", "WIDE"];
  const RATE_LABELS = ["1/64", "1/32", "1/16T", "1/16", "1/8T", "1/8", "1/4"];

  const COL = {
    BG: "#000000",
    PANEL: "#141619",
    PANEL_ALT: "#1d2024",
    DIVIDER: "#2a2d33",
    WHITE: "#f4f5f7",
    DIM: "#6d727a",
    BLUE: "#3c6087",
    BLUE_HI: "#6ea8e5",
    OCHRE: "#8a653c",
    OCHRE_HI: "#d99e58",
    GREY: "#a2a4a6",
    GREY_HI: "#e0e2e5",
    GREY_FILL: "#52565e",
    RED: "#e52817",
    RED_HI: "#ff5645",
    PIVOT: "#9a66c4"
  };

  function roleColour(r) {
    return [COL.WHITE, COL.BLUE_HI, COL.OCHRE_HI, COL.RED_HI, COL.PIVOT][r] || COL.GREY;
  }

  function mod12(x) {
    let m = x % 12;
    return m < 0 ? m + 12 : m;
  }

  function clamp(v, lo, hi) {
    return v < lo ? lo : (v > hi ? hi : v);
  }

  function signedKeyOffset(key) {
    const k = mod12(key);
    return k >= 5 ? (k - 12) : k;
  }

  function tonicRootMidi(key, octBias) {
    return 60 + signedKeyOffset(key) + clamp(octBias, OCT_MIN, OCT_MAX) * 12;
  }

  function signedRelRoot(relPc) {
    const r = mod12(relPc);
    return r >= 5 ? (r - 12) : r;
  }

  function useSharps(key) {
    return key === 7 || key === 2 || key === 9 || key === 4 || key === 11;
  }

  function formatChordName(c, key) {
    const names = useSharps(key) ? SHARP_NAMES : NOTE_NAMES;
    const r = mod12(key + c.root);
    const b = mod12(key + c.bass);
    return names[r] + c.suffix + (b !== r ? "/" + names[b] : "");
  }

  function sortAndDedupe(arr, maxV) {
    const s = Array.from(new Set(arr.map((n) => clamp(n, 24, 108)))).sort((a, b) => a - b);
    return s.slice(0, maxV);
  }

  function deriveChordSuffix(ivs) {
    const has = (x) => ivs.includes(x);
    const hasMin3 = has(3), hasMaj3 = has(4);
    const hasSus2 = !hasMin3 && !hasMaj3 && has(2);
    const hasSus4 = !hasMin3 && !hasMaj3 && has(5);
    const hasB5 = has(6), hasP5 = has(7), hasAug5 = !hasP5 && has(8);
    const has6 = has(9), hasB7 = has(10), hasMaj7 = has(11);
    const hasB9 = has(13), has9 = has(14), hasS9 = has(15);
    const has11 = has(17), hasS11 = has(18), hasB13 = has(20), has13 = has(21);

    if (hasSus4) return hasB7 ? (has9 ? "9sus4" : "7sus4") : "sus4";
    if (hasSus2) return hasMaj7 ? "sus2+" : "sus2";
    if (hasMin3) {
      if (hasB5 && !hasP5) {
        if (has6 && !hasB7 && !hasMaj7) return "dim7";
        if (hasB7 && has9) return "m9b5";
        if (hasB7) return "m7b5";
        if (hasMaj7 && has9) return "mM9b5";
        return "dim";
      }
      if (hasMaj7) return "mM7";
      if (hasB7) {
        if (has11) return "m11";
        if (hasS11) return "m7#11";
        if (has9) return "m9";
        return "m7";
      }
      if (has6 && has9) return "m6/9";
      if (has6) return "m6";
      if (has9) return "madd9";
      return "m";
    }
    if (hasAug5 && hasMaj3) return hasB7 ? "7#5" : "aug";
    if (hasMaj7) {
      if (hasS11) return has9 ? "M9#11" : "M7#11";
      return has9 ? "maj9" : "maj7";
    }
    if (hasB7) {
      if (hasS9 && hasB9) return "7alt";
      if (hasB13) return "7b13";
      if (has13) return "13";
      if (hasS11) return "7#11";
      if (hasS9) return "7#9";
      if (hasB9) return "7b9";
      if (has9) return "9";
      return "7";
    }
    if (has6 && has9) return "6/9";
    if (has6) return "6";
    if (has9) return "add9";
    return "";
  }

  function deriveChordRoman(root, bass, ivs) {
    const MAJ_DEG = ["I", "bII", "II", "bIII", "III", "IV", "#IV", "V", "bVI", "VI", "bVII", "VII"];
    const MIN_DEG = ["i", "bii", "ii", "biii", "iii", "iv", "#iv", "v", "bvi", "vi", "bvii", "vii"];
    const r = mod12(root);
    const has = (x) => ivs.includes(x);
    const isMin3 = has(3), isB5 = has(6) && !has(7), isB7 = has(10), isMaj3 = has(4);
    let out = isMin3 ? MIN_DEG[r] : MAJ_DEG[r];
    if (isMin3 && isB5) out += isB7 ? "0" : "o";
    else if (isMaj3 && isB7) out += "7";
    if (mod12(bass) !== r) out += "/" + MAJ_DEG[mod12(bass)];
    return out;
  }

  function resolveChord(set, chordIdx, wantMinor) {
    const c = set.chords[clamp(chordIdx, 0, set.chords.length - 1)];
    const out = {
      root: mod12(c.root),
      bass: mod12(c.bass),
      intervals: c.intervals.slice(),
      role: c.role,
      suffix: c.suffix,
      roman: c.roman
    };
    if (Boolean(set.minor) === Boolean(wantMinor)) return out;

    const has = (x) => out.intervals.includes(x);
    const hasMin3 = has(3), hasMaj3 = has(4), hasB5 = has(6), hasP5 = has(7), hasB7 = has(10);
    const isDom = hasMaj3 && hasB7;
    let mode = 0; // 0=keep,1=maj->min,2=min->maj,3=min->hdim,4=hdim->min,5=min->dom,6=dim->maj
    let newRoot = out.root;

    if (wantMinor) {
      if (out.root === 0 || out.root === 5) {
        if (hasMaj3 && !isDom) mode = 1;
        else if (hasMin3) mode = 2;
      } else if (out.root === 4) {
        newRoot = 3;
        if (hasMin3) mode = 2;
      } else if (out.root === 9) {
        newRoot = 8;
        if (hasMin3) mode = 2;
      } else if (out.root === 2) {
        if (hasMin3 && hasP5) mode = 3;
      } else if (out.root === 7) {
        if (hasMaj3 && !isDom) mode = 1;
      } else if (out.root === 11) {
        newRoot = 10;
        if (hasMin3 && hasB5) mode = 6;
        else if (hasMin3) mode = 2;
      } else if (out.root === 3) {
        newRoot = 4;
      } else if (out.root === 8) {
        newRoot = 9;
        if (hasMaj3 && !isDom) mode = 1;
      }
    } else {
      if (out.root === 0 || out.root === 5) {
        if (hasMin3) mode = 2;
        else if (out.root === 5 && hasMaj3 && !isDom) mode = 1;
      } else if (out.root === 7) {
        if (hasMin3 && hasB7) mode = 5;
        else if (hasMin3) mode = 2;
      } else if (out.root === 3) {
        newRoot = 4;
        if (hasMaj3 && !isDom) mode = 1;
      } else if (out.root === 8) {
        newRoot = 9;
        if (hasMaj3 && !isDom) mode = 1;
      } else if (out.root === 2) {
        if (hasMin3 && hasB5) mode = 4;
      }
    }

    if (mode === 0 && newRoot === out.root) return out;

    const repl = (o, n) => { out.intervals = out.intervals.map((v) => (v === o ? n : v)); };
    if (mode === 1) { repl(4, 3); repl(11, 10); }
    else if (mode === 2) { repl(3, 4); repl(10, 11); }
    else if (mode === 5) { repl(3, 4); }
    else if (mode === 3) { repl(7, 6); }
    else if (mode === 4) { repl(6, 7); }
    else if (mode === 6) { repl(3, 4); repl(6, 7); repl(10, 11); }
    out.intervals = Array.from(new Set(out.intervals)).sort((a, b) => a - b);

    if (out.bass === out.root) {
      out.bass = newRoot;
    } else {
      let relB = mod12(out.bass - out.root);
      if (mode === 1) { if (relB === 4) relB = 3; else if (relB === 11) relB = 10; }
      else if (mode === 2) { if (relB === 3) relB = 4; else if (relB === 10) relB = 11; }
      else if (mode === 5) { if (relB === 3) relB = 4; }
      else if (mode === 3) { if (relB === 7) relB = 6; }
      else if (mode === 4) { if (relB === 6) relB = 7; }
      else if (mode === 6) { if (relB === 3) relB = 4; else if (relB === 6) relB = 7; else if (relB === 10) relB = 11; }
      out.bass = mod12(newRoot + relB);
    }
    out.root = newRoot;
    out.suffix = deriveChordSuffix(out.intervals);
    out.roman = deriveChordRoman(out.root, out.bass, out.intervals);
    return out;
  }

  function applyOrchidVoicing(notes, vSteps) {
    const n = notes.slice();
    if (!n.length) return n;
    let steps = clamp(vSteps, VOICING_MIN, VOICING_MAX);
    while (steps > 0) {
      let cand = n[0] + 12;
      while (cand + 12 <= 108 && n.includes(cand)) cand += 12;
      if (cand <= 108 && !n.includes(cand)) {
        n[0] = cand;
        n.sort((a, b) => a - b);
      }
      steps--;
    }
    while (steps < 0) {
      let cand = n[n.length - 1] - 12;
      while (cand - 12 >= 24 && n.includes(cand)) cand -= 12;
      if (cand >= 24 && !n.includes(cand)) {
        n[n.length - 1] = cand;
        n.sort((a, b) => a - b);
      }
      steps++;
    }
    return n;
  }

  function voiceCost(cand, prev, targetCenter) {
    if (!prev.length || !cand.length) return 0;
    const pSum = prev.reduce((a, b) => a + b, 0);
    const cSum = cand.reduce((a, b) => a + b, 0);
    const loSoft = clamp(targetCenter - 18, 24, 96);
    const hiSoft = clamp(targetCenter + 18, 36, 108);
    let total = 0;
    for (const c of cand) {
      let best = 127;
      for (const p of prev) best = Math.min(best, Math.abs(c - p));
      total += best;
      if (c < loSoft) total += (loSoft - c) * 2;
      if (c > hiSoft) total += (c - hiSoft) * 2;
    }
    return total * 4 + Math.abs(cSum * prev.length - pSum * cand.length) + Math.abs(cSum - targetCenter * cand.length);
  }

  function buildVoicing(chord, key, vPos, smartLead, octBias, targetNotes, prev) {
    const rawCount = Math.max(1, chord.intervals.length);
    const cap = targetNotes <= 0 ? rawCount : clamp(targetNotes, 1, 8);
    const tonic = tonicRootMidi(key, octBias);
    let baseRoot = tonic + signedRelRoot(chord.root);
    while (baseRoot < 24) baseRoot += 12;
    while (baseRoot > 96) baseRoot -= 12;
    let base = sortAndDedupe(chord.intervals.slice(0, cap).map((iv) => baseRoot + iv), cap);
    for (let octAdd = 12; octAdd <= 36 && base.length < cap; octAdd += 12) {
      for (let i = 0; i < base.length && base.length < cap; i++) {
        const p = base[i] + octAdd;
        if (p <= 104 && !base.includes(p)) base.push(p);
      }
    }
    base = sortAndDedupe(base, cap);
    base = sortAndDedupe(applyOrchidVoicing(base, vPos), cap);
    if (!smartLead || !prev.length) return base;

    const targetCenter = tonic + 4 + clamp(vPos, VOICING_MIN, VOICING_MAX) * 3;
    const loHard = clamp(targetCenter - 24, 24, 96);
    const hiHard = clamp(targetCenter + 24, 36, 108);
    let best = base;
    let bestCost = 1e9;
    for (let oct = -1; oct <= 1; oct++) {
      for (let inv = 0; inv < base.length; inv++) {
        const cand = sortAndDedupe(base.map((p, i) => p + oct * 12 + (i < inv ? 12 : 0)), cap);
        const oor = cand.reduce((a, p) => a + (p < loHard || p > hiHard ? 16 : 0), 0);
        const cost = voiceCost(cand, prev, targetCenter) + oor;
        if (cost < bestCost) {
          bestCost = cost;
          best = cand;
        }
      }
    }
    return best;
  }

  function computeBass(chord, key, bassMode, octBias, toggle) {
    if (bassMode === 0) return -1;
    let pcRel = (bassMode === 1 || bassMode === 4) ? chord.bass : chord.root;
    if (bassMode === 3 && (toggle & 1)) pcRel = mod12(pcRel + 7);
    const tonic = tonicRootMidi(key, octBias);
    let p = tonic + signedRelRoot(pcRel) - 12;
    while (p < 24) p += 12;
    while (p > 96) p -= 12;
    return p;
  }

  function computeMelody(chord, key, keyMinor, rhIdx, octBias) {
    const chordPcs = chord.intervals.map((iv) => mod12(key + chord.root + iv));
    const SCALE = keyMinor ? [0, 2, 3, 5, 7, 8, 10] : [0, 2, 4, 5, 7, 9, 11];
    const IS_WHITE = [1, 0, 1, 0, 1, 0, 1, 1, 0, 1, 0, 1];
    const RANK = [0, 0, 1, 1, 2, 2, 3, 4, 4, 5, 5, 6];
    const baseOct = 60 + clamp(octBias, OCT_MIN, OCT_MAX) * 12;
    const rank = RANK[rhIdx];
    const above = (pc) => baseOct + mod12(pc - mod12(baseOct));
    if (IS_WHITE[rhIdx]) {
      let idx = rank;
      let extra = 0;
      while (idx >= chordPcs.length) { idx -= chordPcs.length; extra += 12; }
      return clamp(above(chordPcs[idx]) + extra, 36, 108);
    }
    const scPc = mod12(key + SCALE[rank]);
    return clamp(above(scPc) + (rank >= 4 ? 12 : 0), 36, 108);
  }

  const SCALES = [
    [0, 2, 4, 5, 7, 9, 11], // 0: MAJOR
    [0, 2, 3, 5, 7, 9, 10], // 1: DORIAN
    [0, 1, 3, 5, 7, 8, 10], // 2: PHRYG
    [0, 2, 4, 6, 7, 9, 11], // 3: LYDIAN
    [0, 2, 4, 5, 7, 9, 10], // 4: MIXO
    [0, 2, 3, 5, 7, 8, 10], // 5: MINOR
    [0, 2, 3, 5, 7, 8, 11], // 6: HARM m
    [0, 2, 3, 4, 7, 9, 10], // 7: BLUES
    [0, 2, 3, 5, 6, 7, 10], // 8: mBLUES
    [0, 1, 4, 5, 7, 8, 10]  // 9: HIJAZ
  ];
  const SCALE_NAMES = [
    "MAJOR", "DORIAN", "PHRYG", "LYDIAN", "MIXO",
    "MINOR", "HARM m", "BLUES", "mBLUES", "HIJAZ"
  ];
  const SET_SCALES = [
    [3, 1], // PSYCH POP: Lydian / Dorian
    [0, 5], // INDIE ROCK: Major / Minor
    [0, 5], // CLASSIC POP: Major / Minor
    [7, 8], // BLUES / R&B: Maj Blues / Min Blues
    [0, 1], // NEO-SOUL: Major / Dorian
    [0, 6], // JAZZ BALLAD: Major / Harm Min
    [3, 5], // SHOEGAZE: Lydian / Minor
    [4, 1], // FOLK: Mixo / Dorian
    [3, 5], // CINEMATIC: Lydian / Minor
    [0, 1], // CITY POP: Major / Dorian
    [3, 6], // BOSSA / MPB: Lydian / Harm Min
    [9, 2]  // ANDALUSIAN: Hijaz / Phrygian
  ];

  function scaleIdForSet(setIdx, keyMinor) {
    return SET_SCALES[mod12(setIdx)][keyMinor ? 1 : 0];
  }

  function computeScaleNote(setIdx, key, keyMinor, rhIdx, octBias) {
    const scale = SCALES[scaleIdForSet(setIdx, keyMinor)];
    const idx = clamp(rhIdx, 0, 11);
    let rootMidi = tonicRootMidi(key, octBias);
    while (rootMidi < 36) rootMidi += 12;
    while (rootMidi > 84) rootMidi -= 12;
    const IS_WHITE = [1, 0, 1, 0, 1, 0, 1, 1, 0, 1, 0, 1];
    const WHITE_RANK = [0, 0, 1, 1, 2, 2, 3, 4, 4, 5, 5, 6];
    const BLACK_RANK = [0, 0, 0, 1, 1, 2, 2, 2, 3, 3, 4, 4];
    const UPPER_DEG = [0, 1, 2, 4, 5];
    const note = IS_WHITE[idx]
      ? rootMidi + scale[WHITE_RANK[idx]]
      : rootMidi + 12 + scale[UPPER_DEG[BLACK_RANK[idx]]];
    return clamp(note, 36, 108);
  }

  // ---------------- Web Audio Synth Engine (6-Voice Chord + Extra Patch Slots 1..8) ----------------
  class WebAudioSynth {
    constructor() {
      this.ctx = null;
      this.master = null;
      this.chordVoices = new Map();
      this.extraVoices = new Map(); // "slot:midi" -> { osc, sub, gain }
      this.preset = "rhodes";
    }

    ensure() {
      if (this.ctx) {
        if (this.ctx.state === "suspended") this.ctx.resume();
        return;
      }
      const AC = window.AudioContext || window.webkitAudioContext;
      this.ctx = new AC();
      this.master = this.ctx.createGain();
      this.master.gain.value = 0.34;

      const comp = this.ctx.createDynamicsCompressor();
      comp.threshold.value = -14;
      comp.ratio.value = 4;

      // Subtle tape delay / stereo shimmer
      const delay = this.ctx.createDelay(1.0);
      delay.delayTime.value = 0.24;
      const fb = this.ctx.createGain();
      fb.gain.value = 0.22;
      const wet = this.ctx.createGain();
      wet.gain.value = 0.16;

      this.master.connect(comp);
      this.master.connect(delay);
      delay.connect(fb);
      fb.connect(delay);
      delay.connect(wet);
      wet.connect(comp);
      comp.connect(this.ctx.destination);
    }

    midiToHz(m) {
      return 440 * Math.pow(2, (m - 69) / 12);
    }

    noteOn(midi, vel) {
      this.ensure();
      if (this.chordVoices.has(midi)) this.noteOff(midi);
      const t = this.ctx.currentTime;
      const freq = this.midiToHz(midi);
      const gain = this.ctx.createGain();
      const filter = this.ctx.createBiquadFilter();
      const osc1 = this.ctx.createOscillator();
      const osc2 = this.ctx.createOscillator();

      const amp = (vel / 127) * 0.22;
      if (this.preset === "rhodes") {
        osc1.type = "sine";
        osc2.type = "triangle";
        osc2.frequency.value = freq * 2;
        filter.type = "lowpass";
        filter.frequency.setValueAtTime(2400, t);
        filter.frequency.exponentialRampToValueAtTime(750, t + 0.45);
        gain.gain.setValueAtTime(0.0001, t);
        gain.gain.linearRampToValueAtTime(amp, t + 0.008);
        gain.gain.exponentialRampToValueAtTime(amp * 0.45, t + 0.6);
      } else if (this.preset === "pad") {
        osc1.type = "sawtooth";
        osc2.type = "sawtooth";
        osc2.detune.value = 8;
        osc1.detune.value = -7;
        filter.type = "lowpass";
        filter.frequency.setValueAtTime(950, t);
        filter.frequency.linearRampToValueAtTime(1600, t + 0.35);
        gain.gain.setValueAtTime(0.0001, t);
        gain.gain.linearRampToValueAtTime(amp * 0.7, t + 0.09);
      } else if (this.preset === "organ") {
        osc1.type = "triangle";
        osc2.type = "sine";
        osc2.frequency.value = freq * 1.5;
        filter.type = "lowpass";
        filter.frequency.value = 2200;
        gain.gain.setValueAtTime(0.0001, t);
        gain.gain.linearRampToValueAtTime(amp * 0.85, t + 0.015);
      } else {
        osc1.type = "triangle";
        osc2.type = "sine";
        osc2.detune.value = 4;
        filter.type = "lowpass";
        filter.frequency.setValueAtTime(3600, t);
        filter.frequency.exponentialRampToValueAtTime(520, t + 0.32);
        gain.gain.setValueAtTime(0.0001, t);
        gain.gain.linearRampToValueAtTime(amp * 0.9, t + 0.005);
        gain.gain.exponentialRampToValueAtTime(amp * 0.15, t + 0.35);
      }
      osc1.frequency.value = freq;
      if (this.preset === "pad" || this.preset === "pluck") osc2.frequency.value = freq;

      const subMix = this.ctx.createGain();
      subMix.gain.value = 0.35;
      osc1.connect(filter);
      osc2.connect(subMix);
      subMix.connect(filter);
      filter.connect(gain);
      gain.connect(this.master);

      osc1.start(t);
      osc2.start(t);
      this.chordVoices.set(midi, { osc1, osc2, gain });
    }

    noteOff(midi) {
      const v = this.chordVoices.get(midi);
      if (!v || !this.ctx) return;
      const t = this.ctx.currentTime;
      v.gain.gain.cancelScheduledValues(t);
      v.gain.gain.setValueAtTime(Math.max(v.gain.gain.value, 0.0001), t);
      v.gain.gain.exponentialRampToValueAtTime(0.0001, t + 0.18);
      v.osc1.stop(t + 0.2);
      v.osc2.stop(t + 0.2);
      this.chordVoices.delete(midi);
    }

    extraOn(slot, midi, vel) {
      this.ensure();
      const k = `${slot}:${midi}`;
      if (this.extraVoices.has(k)) this.extraOff(slot, midi);
      const t = this.ctx.currentTime;
      const freq = this.midiToHz(midi);
      const osc = this.ctx.createOscillator();
      const sub = this.ctx.createOscillator();
      const filter = this.ctx.createBiquadFilter();
      const gain = this.ctx.createGain();
      const amp = (vel / 127) * 0.23;

      // 8 distinct OP-1F Extra Patch timbres (0..7 => Patch 1..8)
      const PATCHES = [
        { w1: "sine", w2: "triangle", cut: 900, endCut: 420, det: 0, decay: 0 },        // P1 Warm Keys/Sub
        { w1: "triangle", w2: "sine", cut: 2800, endCut: 900, det: 5, decay: 0.28 },   // P2 Bell Pluck
        { w1: "sawtooth", w2: "triangle", cut: 1900, endCut: 800, det: 9, decay: 0 },  // P3 Analog Lead
        { w1: "square", w2: "sine", cut: 1400, endCut: 600, det: 4, decay: 0.2 },      // P4 FM Clav
        { w1: "sawtooth", w2: "sawtooth", cut: 1200, endCut: 700, det: 12, decay: 0 }, // P5 String/Pad
        { w1: "triangle", w2: "triangle", cut: 3200, endCut: 1400, det: 6, decay: 0 }, // P6 Flute/Organ
        { w1: "square", w2: "sawtooth", cut: 800, endCut: 280, det: -4, decay: 0.15 }, // P7 Mono Synth
        { w1: "sawtooth", w2: "sine", cut: 420, endCut: 190, det: 0, decay: 0 }        // P8 Deep Sub Bass
      ];
      const pt = PATCHES[clamp(slot, 0, 7)];
      osc.type = pt.w1;
      sub.type = pt.w2;
      osc.frequency.value = freq;
      sub.frequency.value = freq;
      sub.detune.value = pt.det;
      filter.type = "lowpass";
      filter.frequency.setValueAtTime(pt.cut, t);
      filter.frequency.exponentialRampToValueAtTime(pt.endCut, t + 0.3);

      gain.gain.setValueAtTime(0.0001, t);
      gain.gain.linearRampToValueAtTime(amp, t + 0.009);
      if (pt.decay > 0) gain.gain.exponentialRampToValueAtTime(amp * 0.25, t + pt.decay);

      osc.connect(filter);
      sub.connect(filter);
      filter.connect(gain);
      gain.connect(this.master);
      osc.start(t);
      sub.start(t);
      this.extraVoices.set(k, { osc, sub, gain });
    }

    extraOff(slot, midi) {
      const k = `${slot}:${midi}`;
      const v = this.extraVoices.get(k);
      if (!v || !this.ctx) return;
      const t = this.ctx.currentTime;
      v.gain.gain.cancelScheduledValues(t);
      v.gain.gain.setValueAtTime(Math.max(v.gain.gain.value, 0.0001), t);
      v.gain.gain.exponentialRampToValueAtTime(0.0001, t + 0.12);
      v.osc.stop(t + 0.14);
      v.sub.stop(t + 0.14);
      this.extraVoices.delete(k);
    }

    allOff() {
      for (const m of Array.from(this.chordVoices.keys())) this.noteOff(m);
      for (const k of Array.from(this.extraVoices.keys())) {
        const [s, m] = k.split(":").map(Number);
        this.extraOff(s, m);
      }
    }
  }

  // ---------------- Simulator State & 96-PPQN Scheduler ----------------
  const synth = new WebAudioSynth();
  const state = {
    seqOn: true,
    shift: false,
    bpm: 118,
    key: 0,
    keyMinor: 0,
    setIdx: 0,
    voicing: 0,
    chordNotes: CHORD_NOTES_SET,
    smartLead: 0,
    perform: 1, // STRUM v
    rateIdx: 2, // M / 1/16T
    slop: 25,
    savedSlop: 55,
    bassMode: 1, // SLASH
    savedBassMode: 1,
    bassSlot: 8, // 1..8
    leadSlot: 2, // 0=LIVE synth, 1..8=Synth Patch 1..8 for right-hand sound
    liveSound: 0, // 0..7 => Patch 1..8 active synth
    rhMode: 0,
    latch: 0,
    masterOctave: 0,
    activeTab: 0,
    activeMenu: 0, // 0=NONE, 1=LEAD, 2=BASS
    focusKind: 0,
    focusUntil: 0,

    hasChord: false,
    lastChordIdx: 7,
    lastBank: 0,
    activePitches: [],
    prevPitches: [],
    sparkAge: [16, 16, 16, 16, 16, 16, 16, 16],
    bassPitch: 0,
    bassActive: false,
    bassIsExtra: false,
    bassExtraSlot: 7,
    lastMelodyPitch: -1,
    heldKeys: new Map(), // keyIdx -> { type, pitch, isExtra, extraSlot, chordIdx }
    activeSynth: new Set(),
    voiceFifo: [],
    queue: [],
    tick: 0,
    nextArpTick: 0,
    arpStep: 0,
    arpDir: 1,
    strumFlip: 0,
    bassToggle: 0,
    lastVel: 104,
    knobAngles: [0, 0, 0, 0]
  };

  function bassUsesExtra() {
    return state.bassMode !== 0 && (state.bassSlot - 1) !== state.liveSound;
  }

  function leadUsesExtra() {
    return state.leadSlot > 0 && (state.leadSlot - 1) !== state.liveSound;
  }

  function maxLiveChordVoices() {
    if (state.bassMode === 4) return 0;
    let cap = 6;
    if (state.bassMode !== 0 && !bassUsesExtra()) cap--;
    return Math.max(1, cap);
  }

  function maxChordVoices() {
    if (state.bassMode === 4) return 0;
    if (state.chordNotes <= 0) return CHORD_NOTES_SET;
    return clamp(state.chordNotes, CHORD_NOTES_MIN, CHORD_NOTES_MAX);
  }

  function stepChordNotes(delta) {
    if (!delta) return;
    const STEPS = [0, 3, 4, 5, 6, 7, 8];
    let idx = state.chordNotes <= 0 ? 0 : (clamp(state.chordNotes, CHORD_NOTES_MIN, CHORD_NOTES_MAX) - 2);
    idx = clamp(idx + delta, 0, STEPS.length - 1);
    state.chordNotes = STEPS[idx];
  }

  function anyMelodyHolds(isExtra, extraSlot, pitch) {
    for (const v of state.heldKeys.values()) {
      if (v.type === "mel" && v.pitch === pitch && Boolean(v.isExtra) === Boolean(isExtra) &&
          (!isExtra || v.extraSlot === extraSlot)) {
        return true;
      }
    }
    return false;
  }

  function bassHolds(isExtra, extraSlot, pitch) {
    return state.bassActive && state.bassPitch === pitch && Boolean(state.bassIsExtra) === Boolean(isExtra) &&
      (!isExtra || state.bassExtraSlot === extraSlot);
  }

  function stopChordVoicesOnly() {
    state.queue = [];
    for (const p of state.voiceFifo) {
      if (state.activeSynth.has(p) && !bassHolds(false, 0, p) && !anyMelodyHolds(false, 0, p)) {
        state.activeSynth.delete(p);
        synth.noteOff(p);
      }
    }
    state.voiceFifo = [];
    if (state.bassActive) {
      const wasExtra = state.bassIsExtra;
      const wasSlot = state.bassExtraSlot;
      const wasPitch = state.bassPitch;
      state.bassActive = false;
      if (wasExtra) {
        if (!anyMelodyHolds(true, wasSlot, wasPitch)) {
          synth.extraOff(wasSlot, wasPitch);
        }
      } else if (!anyMelodyHolds(false, 0, wasPitch) && state.activeSynth.has(wasPitch)) {
        state.activeSynth.delete(wasPitch);
        synth.noteOff(wasPitch);
      }
    }
  }

  function emitChordNoteOn(pitch, vel) {
    if (state.activeSynth.has(pitch)) {
      state.activeSynth.delete(pitch);
      synth.noteOff(pitch);
      state.voiceFifo = state.voiceFifo.filter((x) => x !== pitch);
    }
    const cap = 6;
    while (state.activeSynth.size >= cap && state.voiceFifo.length > 0) {
      const oldest = state.voiceFifo.shift();
      if (!bassHolds(false, 0, oldest) && !anyMelodyHolds(false, 0, oldest)) {
        state.activeSynth.delete(oldest);
        synth.noteOff(oldest);
      }
    }
    if (state.activeSynth.size >= cap) return;
    state.activeSynth.add(pitch);
    state.voiceFifo.push(pitch);
    synth.noteOn(pitch, vel);
    const idx = state.activePitches.indexOf(pitch);
    if (idx >= 0) state.sparkAge[idx] = 0;
  }

  function emitChordNoteOff(pitch) {
    if (state.activeSynth.has(pitch) && !bassHolds(false, 0, pitch) && !anyMelodyHolds(false, 0, pitch)) {
      state.activeSynth.delete(pitch);
      synth.noteOff(pitch);
    }
    state.voiceFifo = state.voiceFifo.filter((x) => x !== pitch);
  }

  function humanizeVel(v) {
    if (state.slop <= 0) return clamp(v, 1, 127);
    const swing = (Math.random() - 0.5) * (state.slop * 0.45);
    return clamp(Math.round(v + swing), 18, 127);
  }

  function humanizeTicks() {
    if (state.slop <= 0) return 0;
    return Math.floor(Math.random() * (state.slop / 16));
  }

  function triggerChord(chordIdx, velocity, voicingPos) {
    const chord = resolveChord(SETS[state.setIdx], chordIdx, state.keyMinor);
    if (state.hasChord && state.activePitches.length) {
      state.prevPitches = state.activePitches.slice();
    }
    stopChordVoicesOnly();
    state.lastChordIdx = chordIdx;
    state.lastBank = chordIdx >= 12 ? 1 : 0;
    state.hasChord = true;
    state.lastVel = velocity;
    state.arpStep = 0;
    state.arpDir = 1;

    const bassP = computeBass(chord, state.key, state.bassMode, state.masterOctave, state.bassToggle++);
    if (bassP >= 0) {
      const bvel = clamp(velocity + 8, 1, 127);
      state.bassPitch = bassP;
      state.bassActive = true;
      if (bassUsesExtra()) {
        state.bassIsExtra = true;
        state.bassExtraSlot = clamp(state.bassSlot - 1, 0, 7);
        synth.extraOn(state.bassExtraSlot, bassP, bvel);
      } else {
        state.bassIsExtra = false;
        state.activeSynth.add(bassP);
        synth.noteOn(bassP, bvel);
      }
    }

    const notes = state.bassMode !== 4
      ? buildVoicing(chord, state.key, voicingPos, state.smartLead, state.masterOctave, state.chordNotes, state.prevPitches)
      : [];
    state.activePitches = notes;
    state.sparkAge = [16, 16, 16, 16, 16, 16, 16, 16];

    if (!notes.length) return;

    const arpTicks = ARP_GAPS[state.rateIdx];
    const strumGap = STRUM_GAPS[state.rateIdx];
    const harpGap = HARP_GAPS[state.rateIdx];
    if (state.perform === 0 || state.perform === 11) {
      const liveCap = maxLiveChordVoices();
      notes.slice(0, liveCap).forEach((p) => {
        const d = humanizeTicks();
        const v = humanizeVel(velocity);
        if (d === 0) emitChordNoteOn(p, v);
        else state.queue.push({ due: state.tick + d, pitch: p, vel: v, off: false });
      });
      if (state.perform === 11) state.nextArpTick = state.tick + arpTicks;
    } else if (state.perform === 1 || state.perform === 2 || state.perform === 4) {
      let up = state.perform === 2;
      if (state.perform === 4) { up = (state.strumFlip++ & 1) === 1; }
      notes.forEach((_, i) => {
        const p = notes[up ? notes.length - 1 - i : i];
        const d = i * strumGap + humanizeTicks();
        const v = humanizeVel(velocity);
        if (d === 0) emitChordNoteOn(p, v);
        else state.queue.push({ due: state.tick + d, pitch: p, vel: v, off: false });
      });
    } else if (state.perform === 3) {
      // STRUM ^v: ascending + descending double-strum without repeating apex note
      const fullSeq = notes.slice();
      for (let i = notes.length - 2; i >= 0; i--) fullSeq.push(notes[i]);
      fullSeq.forEach((p, i) => {
        const d = i * strumGap + humanizeTicks();
        const v = humanizeVel(velocity - (i >= notes.length ? (i - notes.length + 1) * 3 : 0));
        if (d === 0) emitChordNoteOn(p, v);
        else state.queue.push({ due: state.tick + d, pitch: p, vel: v, off: false });
      });
    } else if (state.perform >= 5 && state.perform <= 7) {
      const seq = notes.concat(notes.map((p) => p + 12).filter((p) => p <= 104));
      let fullSeq = [];
      if (state.perform === 6) {
        fullSeq = seq.slice().reverse();
      } else {
        fullSeq = seq.slice();
        if (state.perform === 7) {
          for (let i = seq.length - 2; i >= 0; i--) fullSeq.push(seq[i]);
        }
      }
      fullSeq.forEach((p, i) => {
        const d = i * harpGap + (humanizeTicks() >> 1);
        const v = humanizeVel(velocity - i);
        if (d === 0) emitChordNoteOn(p, v);
        else state.queue.push({ due: state.tick + d, pitch: p, vel: v, off: false });
      });
    } else if (state.perform >= 8 && state.perform <= 10) {
      const firstIdx = (state.perform === 9 && notes.length > 1) ? (notes.length - 1) : 0;
      emitChordNoteOn(notes[firstIdx], humanizeVel(velocity));
      const gate = Math.max(1, arpTicks - (arpTicks >> 2));
      state.queue.push({ due: state.tick + gate, pitch: notes[firstIdx], vel: 0, off: true });
      if (notes.length > 1) {
        if (state.perform === 8) state.arpStep = 1;
        else if (state.perform === 9) state.arpStep = notes.length - 2;
        else { state.arpStep = 1; state.arpDir = 1; }
      } else {
        state.arpStep = 0;
      }
      state.nextArpTick = state.tick + arpTicks;
    }
  }

  function pressKey(keyIdx, vel = 104) {
    if (state.heldKeys.has(keyIdx)) return;
    if (!state.seqOn) {
      const midi = clamp(53 + keyIdx + state.masterOctave * 12, 0, 127);
      state.heldKeys.set(keyIdx, { type: "raw", pitch: midi });
      synth.noteOn(midi, vel);
      refreshDomKeys();
      return;
    }
    if (keyIdx >= 12 && (state.rhMode === 1 || state.rhMode === 2)) {
      let mel = 60;
      if (state.rhMode === 2) {
        mel = computeScaleNote(state.setIdx, state.key, state.keyMinor, keyIdx - 12, state.masterOctave);
      } else {
        const ref = resolveChord(SETS[state.setIdx], state.hasChord ? state.lastChordIdx : 7, state.keyMinor);
        mel = computeMelody(ref, state.key, state.keyMinor, keyIdx - 12, state.masterOctave);
      }
      const useExtra = leadUsesExtra();
      const slot = clamp(state.leadSlot - 1, 0, 7);
      state.heldKeys.set(keyIdx, { type: "mel", pitch: mel, isExtra: useExtra, extraSlot: slot });
      state.lastMelodyPitch = mel;
      if (useExtra) {
        synth.extraOn(slot, mel, vel);
      } else {
        if (state.activeSynth.size >= 6 && state.voiceFifo.length) {
          emitChordNoteOff(state.voiceFifo[0]);
        }
        state.activeSynth.add(mel);
        synth.noteOn(mel, vel);
      }
      refreshDomKeys();
      return;
    }
    const chordIdx = keyIdx >= 12 && state.rhMode === 0 ? keyIdx : mod12(keyIdx);
    state.heldKeys.set(keyIdx, { type: "chord", chordIdx });
    triggerChord(chordIdx, vel, state.voicing);
    refreshDomKeys();
  }

  function releaseKey(keyIdx) {
    const info = state.heldKeys.get(keyIdx);
    if (!info) return;
    state.heldKeys.delete(keyIdx);
    if (info.type === "raw") {
      synth.noteOff(info.pitch);
    } else if (info.type === "mel") {
      if (info.isExtra) {
        if (!anyMelodyHolds(true, info.extraSlot, info.pitch) &&
            !bassHolds(true, info.extraSlot, info.pitch)) {
          synth.extraOff(info.extraSlot, info.pitch);
        }
      } else if (!anyMelodyHolds(false, 0, info.pitch) &&
                 !bassHolds(false, 0, info.pitch)) {
        state.activeSynth.delete(info.pitch);
        synth.noteOff(info.pitch);
      }
    } else if (info.type === "chord") {
      let anyChordHeld = false;
      for (const v of state.heldKeys.values()) if (v.type === "chord") anyChordHeld = true;
      if (!state.latch && !anyChordHeld) stopChordVoicesOnly();
    }
    refreshDomKeys();
  }

  // ---------------- 96-PPQN Master Timer ----------------
  let lastFrameTime = performance.now();
  let tickAcc = 0;

  function stepSequencer(dtMs) {
    const ticksPerMs = (state.bpm * 96) / 60000;
    tickAcc += dtMs * ticksPerMs;
    while (tickAcc >= 1) {
      tickAcc -= 1;
      state.tick++;
      for (let i = 0; i < 6; i++) if (state.sparkAge[i] < 16) state.sparkAge[i]++;

      const due = [];
      const keep = [];
      for (const ev of state.queue) {
        if (state.tick >= ev.due) due.push(ev);
        else keep.push(ev);
      }
      state.queue = keep;
      for (const ev of due) {
        if (ev.off) emitChordNoteOff(ev.pitch);
        else emitChordNoteOn(ev.pitch, ev.vel);
      }

      let anyChordHeld = false;
      for (const v of state.heldKeys.values()) if (v.type === "chord") anyChordHeld = true;
      if (state.seqOn && state.perform >= 8 && state.hasChord && state.activePitches.length && (anyChordHeld || state.latch)) {
        if (state.tick >= state.nextArpTick) {
          const stepTicks = ARP_GAPS[state.rateIdx];
          state.nextArpTick = state.tick + stepTicks;
          const gate = Math.max(1, stepTicks - (stepTicks >> 2));
          if (state.perform <= 10) {
            const cnt = state.activePitches.length;
            if (state.arpStep < 0 || state.arpStep >= cnt) state.arpStep = 0;
            const p = state.activePitches[state.arpStep];
            emitChordNoteOn(p, humanizeVel(100));
            state.queue.push({ due: state.tick + gate, pitch: p, vel: 0, off: true });
            if (cnt > 1) {
              if (state.perform === 8) {
                state.arpStep = (state.arpStep + 1) % cnt;
              } else if (state.perform === 9) {
                state.arpStep = (state.arpStep - 1 + cnt) % cnt;
              } else {
                state.arpStep += state.arpDir;
                if (state.arpStep >= cnt - 1) {
                  state.arpStep = cnt - 1;
                  state.arpDir = -1;
                } else if (state.arpStep <= 0) {
                  state.arpStep = 0;
                  state.arpDir = 1;
                }
              }
            }
          } else {
            stopChordVoicesOnly();
            for (const p of state.activePitches) {
              emitChordNoteOn(p, humanizeVel(100));
              state.queue.push({ due: state.tick + gate, pitch: p, vel: 0, off: true });
            }
          }
        }
      }
    }
  }

  // ---------------- 480x224 OP-1 Field Canvas Renderer ----------------
  const canvas = document.getElementById("op1f-screen");
  const ctx = canvas.getContext("2d");

  function box(x, y, w, h, c) {
    ctx.fillStyle = c;
    ctx.fillRect(Math.round(x), Math.round(y), Math.round(w), Math.round(h));
  }

  function borderBox(x, y, w, h, fill, border) {
    box(x, y, w, h, fill);
    ctx.strokeStyle = border;
    ctx.lineWidth = 1;
    ctx.strokeRect(Math.round(x) + 0.5, Math.round(y) + 0.5, Math.round(w) - 1, Math.round(h) - 1);
  }

  function line(x0, y0, x1, y1, w, c) {
    ctx.strokeStyle = c;
    ctx.lineWidth = w;
    ctx.beginPath();
    ctx.moveTo(x0, y0);
    ctx.lineTo(x1, y1);
    ctx.stroke();
  }

  function text(x, y, str, c, scale = 1) {
    ctx.fillStyle = c;
    ctx.font = `700 ${Math.round(8 * scale)}px ui-monospace, SFMono-Regular, Menlo, monospace`;
    ctx.textBaseline = "top";
    const step = 6 * scale;
    const rx = Math.round(x);
    const ry = Math.round(y);
    for (let i = 0; i < str.length; i++) {
      ctx.fillText(str[i], rx + i * step, ry);
    }
  }

  function textCenterX(str, scale = 1) {
    const w = str.length ? (6 * str.length - 1) * scale : 0;
    return Math.max(4, (480 - w) >> 1);
  }

  function formatCompactChord(c, key) {
    const full = formatChordName(c, key);
    if (full.length <= 5) return full;
    const names = useSharps(key) ? SHARP_NAMES : NOTE_NAMES;
    const r = mod12(key + c.root);
    const b = mod12(key + c.bass);
    const suf = c.suffix
      .replace(/maj/g, "M")
      .replace(/dim/g, "o")
      .replace(/sus/g, "s")
      .replace(/add/g, "+");
    let out = names[r] + suf;
    if (b !== r && out.length + 2 <= 5) out += "/" + names[b];
    return out.slice(0, 5);
  }

  function triggerFocus(kind) {
    if (state.activeTab === 0) {
      state.focusKind = kind;
      state.focusUntil = performance.now() + 3500;
    }
  }

  function drawPatchStrip(y, selectedSlot, accentCol, zeroLabel) {
    const zeroSel = selectedSlot === 0;
    const isLiveZero = zeroLabel && zeroLabel[0] === "L";
    const zfill = zeroSel ? (isLiveZero ? accentCol : COL.DIVIDER) : COL.PANEL;
    borderBox(14, y, 56, 28, zfill, zeroSel ? COL.WHITE : COL.DIVIDER);
    text(14 + ((56 - zeroLabel.length * 12) >> 1), y + 7, zeroLabel, zeroSel ? COL.WHITE : COL.DIM, 2);
    for (let s = 1; s <= 8; s++) {
      const bx = 78 + (s - 1) * 49;
      const sel = selectedSlot === s;
      const isLive = (s - 1) === state.liveSound;
      borderBox(bx, y, 44, 28, sel ? accentCol : COL.PANEL, sel ? COL.WHITE : COL.DIVIDER);
      text(bx + 17, y + 7, String(s), sel ? COL.WHITE : COL.DIM, 2);
      if (isLive) box(bx + 6, y + 31, 32, 3, COL.BLUE_HI);
    }
  }

  function formatKey24(idx24) {
    let x = idx24 % 24;
    if (x < 0) x += 24;
    const k = x >> 1;
    const min = (x & 1) === 1;
    const names = useSharps(k) ? SHARP_NAMES : NOTE_NAMES;
    return `${names[k]} ${min ? "MIN" : "MAJ"}`;
  }

  function drawLotusBlossom() {
    const cx = 240;
    const baseY = 152;
    const names = useSharps(state.key) ? SHARP_NAMES : NOTE_NAMES;
    box(110, baseY + 8, 260, 1, COL.DIVIDER);
    if (state.bassMode !== 0 && state.bassSlot > 0) {
      const bc = state.bassActive ? COL.RED_HI : COL.DIVIDER;
      const bw = state.bassActive ? 84 : 32;
      box(cx - (bw >> 1), baseY + 12, bw, 3, bc);
    }

    const spreadMag = clamp(Math.abs(state.voicing), 0, 6);
    const spreadX = 42 + spreadMag * 6;
    const ANGLE_X = [-2, -1, 0, 1, 2];
    const BASE_TIP_Y = [102, 82, 66, 82, 102];
    const NOTE_MAP = [
      [-1, -1, 0, -1, -1],
      [-1, 0, -1, 1, -1],
      [-1, 0, 1, 2, -1],
      [0, 1, -1, 2, 3],
      [0, 1, 2, 3, 4]
    ];
    const activeChord = resolveChord(SETS[state.setIdx], state.lastChordIdx, state.keyMinor);
    const nActive = clamp(state.activePitches.length, 0, 8);
    const mapRow = nActive >= 5 ? 4 : (nActive > 0 ? nActive - 1 : 0);

    for (let i = 0; i < 5; i++) {
      const tipX = cx + ANGLE_X[i] * spreadX;
      const tipY = clamp(BASE_TIP_Y[i] - state.voicing * 2, 54, 116);
      const midX = (cx + tipX) >> 1;
      const midY = (baseY + tipY) >> 1;
      const bulge = 26 + (spreadMag << 1);

      let noteIdx = (state.hasChord && nActive > 0) ? NOTE_MAP[mapRow][i] : -1;
      if (nActive > 5 && noteIdx >= 0) {
        if (i === 2) noteIdx = nActive >> 1;
        else if (i === 3) noteIdx = nActive - 2;
        else if (i === 4) noteIdx = nActive - 1;
      }
      const lit = noteIdx >= 0 && noteIdx < state.activePitches.length;
      const fresh = lit && state.sparkAge[noteIdx] < 6;
      let col = fresh ? COL.WHITE : (lit ? COL.GREY_HI : COL.DIVIDER);
      if (lit && i === 2) col = fresh ? COL.WHITE : roleColour(activeChord.role);

      const lx = midX - (bulge >> 1);
      const rx = midX + (bulge >> 1);
      line(cx, baseY, lx, midY, 2, col);
      line(lx, midY, tipX, tipY, 2, col);
      line(cx, baseY, rx, midY, 2, col);
      line(rx, midY, tipX, tipY, 2, col);
      if (lit) {
        box(tipX - 3, tipY - 3, 6, 6, fresh ? COL.WHITE : col);
        const nStr = names[mod12(state.activePitches[noteIdx])];
        const nw = nStr.length * 12;
        text(tipX - (nw >> 1), tipY - 20, nStr, fresh ? COL.WHITE : col, 2);
      }
    }
  }

  function currentPreviewNotes() {
    if (state.hasChord && state.activePitches.length) return state.activePitches;
    const rc = resolveChord(SETS[state.setIdx], state.lastChordIdx, state.keyMinor);
    const targetNotes = state.bassMode === 4 ? 6 : state.chordNotes;
    return buildVoicing(rc, state.key, state.voicing, 0, state.masterOctave, targetNotes, []);
  }

  function drawFocusOverlay(names, set, activeChord, cname) {
    if (state.focusKind === 1) {
      box(160, 10, 160, 3, COL.BLUE_HI);
      text(textCenterX("SONG KEY", 2), 18, "SONG KEY", COL.BLUE_HI, 2);
      const idx24 = (state.key << 1) | (state.keyMinor ? 1 : 0);
      const title = formatKey24(idx24);
      text(textCenterX(title, 4), 46, title, COL.WHITE, 4);

      const prevLbl = formatKey24(idx24 - 1);
      const nextLbl = formatKey24(idx24 + 1);
      text(64, 98, prevLbl, COL.DIM, 2);
      box(174, 92, 132, 26, COL.BLUE);
      text(textCenterX(title, 2), 98, title, COL.WHITE, 2);
      text(336, 98, nextLbl, COL.DIM, 2);

      for (let k = 0; k < 12; k++) {
        box(120 + k * 20, 130, 14, 5, k === state.key ? COL.BLUE_HI : COL.DIVIDER);
      }
      borderBox(168, 146, 66, 26, !state.keyMinor ? COL.BLUE : COL.PANEL, !state.keyMinor ? COL.WHITE : COL.DIVIDER);
      text(184, 152, "MAJ", !state.keyMinor ? COL.WHITE : COL.DIM, 2);
      borderBox(246, 146, 66, 26, state.keyMinor ? COL.BLUE : COL.PANEL, state.keyMinor ? COL.WHITE : COL.DIVIDER);
      text(262, 152, "MIN", state.keyMinor ? COL.WHITE : COL.DIM, 2);

      const sub = state.latch ? "LATCH ON" : "LATCH OFF";
      text(textCenterX(sub, 2), 192, sub, COL.BLUE_HI, 2);
      return;
    }

    if (state.focusKind === 2) {
      box(160, 10, 160, 3, COL.OCHRE_HI);
      const numStr = String(state.setIdx + 1).padStart(2, "0");
      text(textCenterX(`SET ${numStr}/12`, 2), 20, `SET ${numStr}/12`, COL.OCHRE_HI, 2);
      const nScale = set.name.length <= 11 ? 4 : 3;
      text(textCenterX(set.name, nScale), nScale === 4 ? 48 : 52, set.name, COL.WHITE, nScale);

      for (let i = 0; i < SETS.length; i++) {
        box(120 + i * 20, 92, 14, 6, i === state.setIdx ? COL.OCHRE_HI : COL.DIVIDER);
      }
      const SIG_KEYS = [7, 0, 2, 3];
      SIG_KEYS.forEach((sk, i) => {
        const cx = 18 + i * 114;
        const ch = resolveChord(set, sk, state.keyMinor);
        box(cx, 114, 102, 3, roleColour(ch.role));
        text(cx, 124, formatCompactChord(ch, state.key), COL.WHITE, 2);
        text(cx, 146, ch.roman, roleColour(ch.role), 2);
      });
      const sclTxt = state.rhMode === 2
        ? `SCL:${SCALE_NAMES[scaleIdForSet(state.setIdx, state.keyMinor)]}`
        : `RH:${RH_NAMES[state.rhMode]}`;
      const rh = `KEY:${names[state.key]} ${state.keyMinor ? "MIN" : "MAJ"}  ${sclTxt}`;
      text(textCenterX(rh, 2), 188, rh, COL.OCHRE_HI, 2);
      return;
    }

    if (state.focusKind === 3) {
      box(160, 10, 160, 3, COL.GREY_HI);
      text(18, 22, "VOICING", COL.GREY_HI, 2);
      const vLabel = state.voicing === 0 ? "ROOT" : `${state.voicing > 0 ? "+" : ""}${state.voicing}`;
      text(textCenterX(vLabel, 3), 20, vLabel, COL.WHITE, 3);
      text(462 - cname.length * 12, 22, cname, COL.GREY_HI, 2);

      const pNotes = currentPreviewNotes();
      let winBase = 36;
      if (pNotes.length) {
        const minP = Math.min(...pNotes);
        const maxP = Math.max(...pNotes);
        while (maxP > winBase + 47 && winBase < 60) winBase += 12;
        while (minP < winBase && winBase > 12) winBase -= 12;
      }

      const WHITE_IN_OCT = [0, 0, 1, 1, 2, 3, 3, 4, 4, 5, 5, 6];
      const IS_BLACK_PC = [0, 1, 0, 1, 0, 0, 1, 0, 1, 0, 1, 0];
      const lowestP = pNotes.length ? pNotes[0] : -1;
      const bassP = (state.bassMode !== 0 && state.bassSlot > 0 && state.bassActive && state.bassPitch > 0) ? state.bassPitch : -1;

      let spanLo = 999, spanHi = -1;
      for (const n of pNotes) {
        if (n >= winBase && n <= winBase + 47) {
          const oct = Math.floor((n - winBase) / 12);
          const pc = mod12(n);
          const widx = oct * 7 + WHITE_IN_OCT[pc];
          const kx = 30 + widx * 15 + (IS_BLACK_PC[pc] ? 14 : 7);
          spanLo = Math.min(spanLo, kx);
          spanHi = Math.max(spanHi, kx);
        }
      }
      if (spanHi >= spanLo) box(spanLo - 4, 56, (spanHi - spanLo) + 8, 3, COL.GREY_HI);

      for (let n = winBase; n < winBase + 48; n++) {
        const pc = mod12(n);
        if (IS_BLACK_PC[pc]) continue;
        const oct = Math.floor((n - winBase) / 12);
        const widx = oct * 7 + WHITE_IN_OCT[pc];
        const kx = 30 + widx * 15;
        const isChord = pNotes.includes(n);
        const isBass = n === bassP;
        let kcol = COL.PANEL_ALT;
        if (isChord) kcol = n === lowestP ? COL.WHITE : COL.GREY_HI;
        else if (isBass) kcol = COL.RED_HI;
        box(kx, 66, 14, 70, kcol);
      }

      for (let n = winBase; n < winBase + 48; n++) {
        const pc = mod12(n);
        if (!IS_BLACK_PC[pc]) continue;
        const oct = Math.floor((n - winBase) / 12);
        const widx = oct * 7 + WHITE_IN_OCT[pc];
        const bx = 30 + widx * 15 + 10;
        const isChord = pNotes.includes(n);
        const isBass = n === bassP;
        let fill = COL.BG, border = COL.DIVIDER;
        if (isChord) { fill = n === lowestP ? COL.WHITE : COL.GREY_HI; border = COL.WHITE; }
        else if (isBass) { fill = COL.RED_HI; border = COL.WHITE; }
        borderBox(bx, 66, 9, 42, fill, border);
      }

      const sep = pNotes.length <= 5 ? "  " : " ";
      const showCap = pNotes.length <= 7 ? pNotes.length : 7;
      const noteList = pNotes.slice(0, showCap).map((n) => `${names[mod12(n)]}${Math.floor(n / 12) - 1}`).join(sep);
      text(textCenterX(noteList, 2), 152, noteList, COL.WHITE, 2);

      const notesLbl = state.chordNotes <= 0 ? "SET" : String(state.chordNotes);
      const sub = `NOTES:${notesLbl}   ${state.smartLead ? "AUTO LEAD" : "DIAL MODE"}`;
      text(textCenterX(sub, 2), 192, sub, COL.GREY_HI, 2);
      return;
    }

    if (state.focusKind === 4) {
      box(160, 10, 160, 3, COL.RED_HI);
      text(textCenterX("PLAYSTYLE", 2), 20, "PLAYSTYLE", COL.RED_HI, 2);
      const pn = PERF_NAMES[state.perform];
      text(textCenterX(pn, 4), 48, pn, COL.WHITE, 4);
      const isArp = state.perform === 8 || state.perform === 9 || state.perform === 10;
      const isUd = state.perform === 3 || state.perform === 7 || state.perform === 10;
      const gapPx = 12 + state.rateIdx * 7;
      const nDots = isUd ? 7 : 5;
      const totalW = (nDots - 1) * gapPx;
      const x0 = (480 - totalW) >> 1;
      box(x0, 130, totalW, 2, COL.DIVIDER);
      for (let i = 0; i < nDots; i++) {
        const dx = x0 + i * gapPx;
        let dy = 130;
        if (isUd) {
          const peak = i <= 3 ? i : 6 - i;
          dy = 144 - peak * 11;
        } else if (state.perform === 2 || state.perform === 6 || state.perform === 9) {
          dy = 108 + i * 9;
        } else if (state.perform !== 0 && state.perform !== 11) {
          dy = 144 - i * 9;
        }
        box(dx - 5, dy - 5, 10, 10, i === 0 ? COL.WHITE : COL.RED_HI);
      }
      const gapPart = (isArp || state.perform === 11) ? `RATE ${RATE_LABELS[state.rateIdx]}` : `GAP ${GAP_LABELS[state.rateIdx]}`;
      text(textCenterX(gapPart, 2), 186, gapPart, COL.RED_HI, 2);
      return;
    }

    if (state.focusKind === 6) {
      box(160, 10, 160, 3, COL.GREY_HI);
      text(textCenterX("RH SOUND", 2), 18, "RH SOUND", COL.GREY_HI, 2);
      const modeLbl = state.rhMode === 2 ? SCALE_NAMES[scaleIdForSet(state.setIdx, state.keyMinor)] : RH_NAMES[state.rhMode];
      const slotLbl = state.leadSlot === 0 ? "LIVE" : `P${state.leadSlot}`;
      const rTitle = `${slotLbl}  ${modeLbl}`;
      text(textCenterX(rTitle, 3), 46, rTitle, COL.WHITE, 3);
      drawPatchStrip(98, state.leadSlot, COL.GREY_FILL, "LIVE");
      RH_NAMES.forEach((lbl, i) => {
        const ox = 24 + i * 148;
        const sel = state.rhMode === i;
        borderBox(ox, 168, 136, 28, sel ? COL.GREY_FILL : COL.PANEL, sel ? COL.WHITE : COL.DIVIDER);
        text(ox + ((136 - lbl.length * 12) >> 1), 174, lbl, sel ? COL.WHITE : COL.DIM, 2);
      });
      return;
    }

    // FOCUS_BASS (Bass Menu)
    box(160, 10, 160, 3, COL.RED_HI);
    text(textCenterX("BASS MENU", 2), 18, "BASS MENU", COL.RED_HI, 2);
    const bTitle = state.bassMode === 0 ? "BASS OFF" : `P${state.bassSlot} ${BASS_NAMES[state.bassMode]}`;
    text(textCenterX(bTitle, 3), 46, bTitle, COL.WHITE, 3);
    drawPatchStrip(98, state.bassMode === 0 ? 0 : state.bassSlot, COL.RED, "OFF");
    const BASS_OPTS = ["SLASH", "ROOT", "R+5", "SOLO"];
    BASS_OPTS.forEach((lbl, i) => {
      const ox = 24 + i * 110;
      const sel = state.bassMode === (i + 1);
      borderBox(ox, 168, 102, 28, sel ? COL.RED : COL.PANEL, sel ? COL.WHITE : COL.DIVIDER);
      text(ox + ((102 - lbl.length * 12) >> 1), 174, lbl, sel ? COL.WHITE : COL.DIM, 2);
    });
  }

  function drawTabFooter(activeTab) {
    const LABELS = ["1:MAIN", "2:MAP", "3:FEEL", "4:INST"];
    const XS = [66, 162, 246, 342];
    for (let i = 0; i < 4; i++) {
      const active = i === activeTab;
      text(XS[i], 204, LABELS[i], active ? COL.WHITE : COL.DIM, 2);
      if (active) box(XS[i], 220, LABELS[i].length * 12, 2, COL.WHITE);
    }
  }

  function drawScreen() {
    box(0, 0, 480, 224, COL.BG);
    const names = useSharps(state.key) ? SHARP_NAMES : NOTE_NAMES;
    const set = SETS[state.setIdx];
    const activeChord = resolveChord(set, state.lastChordIdx, state.keyMinor);
    const cname = formatChordName(activeChord, state.key);

    if (state.focusKind !== 0 && performance.now() >= state.focusUntil) {
      state.focusKind = 0;
    }

    if (state.activeTab === 0 && state.activeMenu === 1) {
      const saved = state.focusKind;
      state.focusKind = 6;
      drawFocusOverlay(names, set, activeChord, cname);
      state.focusKind = saved;
    } else if (state.activeTab === 0 && state.activeMenu === 2) {
      const saved = state.focusKind;
      state.focusKind = 5;
      drawFocusOverlay(names, set, activeChord, cname);
      state.focusKind = saved;
    } else if (state.activeTab === 0 && state.focusKind !== 0) {
      drawFocusOverlay(names, set, activeChord, cname);
    } else if (state.activeTab === 0) {
      const keyStr = `${names[state.key]} ${state.keyMinor ? "MIN" : "MAJ"}`;
      box(12, 11, 6, 14, COL.BLUE_HI);
      text(24, 11, keyStr, COL.WHITE, 2);
      if (state.latch) box(30 + keyStr.length * 12, 14, 8, 8, COL.BLUE_HI);

      const octStr = `OCT ${state.masterOctave > 0 ? "+" : ""}${state.masterOctave}`;
      text(textCenterX(octStr, 2), 11, octStr, state.masterOctave === 0 ? COL.DIM : COL.WHITE, 2);

      const sx = 456 - set.name.length * 12;
      text(sx, 11, set.name, COL.OCHRE_HI, 2);
      box(462, 11, 6, 14, COL.OCHRE_HI);

      drawLotusBlossom();

      const cScale = cname.length <= 7 ? 3 : 2;
      const cy = cScale === 3 ? 186 : 192;
      const rc = roleColour(activeChord.role);
      text(12, cy, cname, state.hasChord ? COL.WHITE : COL.DIM, cScale);
      const rx = 20 + cname.length * 6 * cScale;
      if (rx + activeChord.roman.length * 12 <= 300) text(rx, 192, activeChord.roman, state.hasChord ? rc : COL.DIM, 2);

      const pName = PERF_NAMES[state.perform];
      text(466 - pName.length * 12, 180, pName, COL.RED_HI, 2);
      for (let i = 0; i < 6; i++) {
        box(366 + i * 10, 202, 7, 6, i < state.activeSynth.size ? COL.GREY_HI : COL.DIVIDER);
      }
      box(434, 202, 6, 6, COL.BLUE_HI);
      box(443, 202, 6, 6, COL.OCHRE_HI);
      box(452, 202, 6, 6, COL.GREY_HI);
      box(461, 202, 6, 6, COL.RED_HI);
    } else if (state.activeTab === 1) {
      const bankOff = (state.lastBank && state.rhMode === 0) ? 12 : 0;
      text(10, 6, `${names[state.key]}${state.keyMinor ? "m" : " "}`, COL.BLUE_HI, 2);
      text(64, 6, set.name, COL.OCHRE_HI, 2);
      const voiHdr = `V${state.voicing > 0 ? "+" + state.voicing : state.voicing}`;
      text(224, 6, voiHdr, COL.GREY_HI, 2);
      text(274, 6, bankOff ? "B:B" : "B:A", COL.OCHRE_HI, 2);
      const pName = PERF_NAMES[state.perform];
      text(470 - pName.length * 12, 6, pName, COL.RED_HI, 2);
      box(10, 24, 460, 1, COL.DIVIDER);
      const IS_BLACK = [0, 1, 0, 1, 0, 1, 0, 0, 1, 0, 1, 0];
      const WHITE_POS = [0, 0, 1, 1, 2, 2, 3, 4, 4, 5, 5, 6];
      for (let k = 0; k < 12; k++) {
        const idx = bankOff + k;
        const c = resolveChord(set, idx, state.keyMinor);
        const rc = roleColour(c.role);
        const lit = (state.hasChord && state.lastChordIdx === idx) || state.heldKeys.has(idx);
        const title = formatCompactChord(c, state.key);
        if (IS_BLACK[k]) {
          const x = 42 + WHITE_POS[k] * 66;
          borderBox(x, 32, 64, 72, lit ? COL.OCHRE : COL.PANEL, lit ? COL.WHITE : COL.DIVIDER);
          box(x, 32, 64, 3, rc);
          text(x + 4, 40, KEY_LABELS[k], lit ? COL.WHITE : COL.DIM, 2);
          text(x + 3, 62, title, COL.WHITE, 2);
          text(x + 4, 84, c.roman, rc, 1);
        } else {
          const x = 10 + WHITE_POS[k] * 66;
          borderBox(x, 114, 64, 80, lit ? COL.BLUE : COL.PANEL, lit ? COL.WHITE : COL.DIVIDER);
          box(x, 114, 64, 3, rc);
          text(x + 4, 122, KEY_LABELS[k], lit ? COL.WHITE : COL.DIM, 2);
          text(x + 3, 146, title, COL.WHITE, 2);
          text(x + 4, 170, c.roman, rc, 1);
        }
      }
      drawTabFooter(1);
    } else if (state.activeTab === 2) {
      text(12, 8, "FEEL", COL.WHITE, 2);
      text(466 - PERF_NAMES[state.perform].length * 12, 8, PERF_NAMES[state.perform], COL.BLUE_HI, 2);
      box(12, 28, 456, 1, COL.DIVIDER);
      const rows = Math.max(1, Math.min(6, state.activePitches.length || 4));
      const isArp = state.perform === 8 || state.perform === 9 || state.perform === 10;
      const isUd = state.perform === 3 || state.perform === 7 || state.perform === 10;
      const stepPx = 8 + (state.rateIdx << 2);
      const udStepPx = 6 + (state.rateIdx << 1);
      for (let i = 0; i < rows; i++) {
        const ry = 46 + i * 24;
        box(14, ry + 5, 256, 1, COL.DIVIDER);
        let sx = 18;
        if (state.perform === 1 || state.perform === 4 || state.perform === 5 || state.perform === 8) sx += i * stepPx;
        else if (state.perform === 2 || state.perform === 6 || state.perform === 9) sx += (rows - 1 - i) * stepPx;
        else if (isUd) sx += i * udStepPx;
        sx = Math.min(258, sx);
        const bw = Math.min(270 - sx, (isArp || state.perform === 11) ? 26 : (isUd ? 30 : 66));
        const col = state.sparkAge[i] < 6 ? COL.WHITE : COL.BLUE_HI;
        box(sx, ry, bw, 10, col);
        if (isUd && i < rows - 1) {
          const rx = 18 + ((rows * 2 - 2 - i) * udStepPx);
          if (rx < 266) box(rx, ry, Math.min(270 - rx, isArp ? 26 : 30), 10, col);
        }
        if (state.slop > 0) box(sx - 2, ry + 3, (state.slop >> 3) + 2, 4, COL.GREY_HI);
      }
      box(286, 38, 1, 152, COL.DIVIDER);
      text(300, 40, (isArp || state.perform === 11) ? ("RATE " + RATE_LABELS[state.rateIdx]) : ("GAP " + GAP_LABELS[state.rateIdx]), COL.OCHRE_HI, 2);
      text(300, 68, state.slop === 0 ? "TIGHT" : `SLOP ${state.slop}%`, COL.GREY_HI, 2);
      box(300, 90, 160, 8, COL.PANEL_ALT);
      box(300, 90, Math.round((state.slop / 100) * 160), 8, COL.GREY_HI);
      const lstr = state.latch ? "LATCH ON" : "LATCH OFF";
      borderBox(300, 108, 160, 24, state.latch ? COL.RED : COL.PANEL, state.latch ? COL.WHITE : COL.RED);
      text(300 + ((160 - lstr.length * 12) >> 1), 113, lstr, state.latch ? COL.WHITE : COL.RED_HI, 2);
      text(300, 144, `BPM ${state.bpm}`, COL.WHITE, 2);
      text(300, 170, "CLK INT", COL.DIM, 2);
      drawTabFooter(2);
    } else {
      text(14, 6, "INST", COL.WHITE, 2);
      text(148, 6, `CHORD:P${state.liveSound + 1}`, COL.BLUE_HI, 2);
      const voiStr = `VOI ${state.voicing === 0 ? "0" : (state.voicing > 0 ? "+" + state.voicing : state.voicing)} ${state.smartLead ? "AUTO" : "DIAL"}`;
      text(466 - voiStr.length * 12, 6, voiStr, COL.RED_HI, 2);
      box(14, 24, 452, 1, COL.DIVIDER);

      text(14, 34, "NOTES", COL.BLUE_HI, 2);
      const setSel = state.chordNotes <= 0;
      borderBox(84, 29, 52, 24, setSel ? COL.BLUE : COL.PANEL, setSel ? COL.WHITE : COL.DIVIDER);
      text(92, 34, "SET", setSel ? COL.WHITE : COL.DIM, 2);
      for (let n = CHORD_NOTES_MIN; n <= CHORD_NOTES_MAX; n++) {
        const bx = 144 + (n - CHORD_NOTES_MIN) * 54;
        const sel = state.chordNotes === n;
        borderBox(bx, 29, 48, 24, sel ? COL.BLUE : COL.PANEL, sel ? COL.WHITE : COL.DIVIDER);
        text(bx + 18, 34, String(n), sel ? COL.WHITE : COL.DIM, 2);
      }

      text(14, 62, `BASS ${BASS_NAMES[state.bassMode]}`, state.bassMode !== 0 ? COL.OCHRE_HI : COL.DIM, 2);
      const bNote = (state.bassActive && state.bassPitch > 0)
        ? `${NOTE_NAMES[mod12(state.bassPitch)]}${Math.floor(state.bassPitch / 12) - 1} P${state.bassSlot}`
        : `P${state.bassSlot}`;
      text(466 - bNote.length * 12, 62, bNote, state.bassMode !== 0 ? COL.OCHRE_HI : COL.GREY, 2);
      drawPatchStrip(85, state.bassMode === 0 ? 0 : state.bassSlot, COL.OCHRE, "OFF");

      const rhModeTxt = state.rhMode === 2 ? SCALE_NAMES[scaleIdForSet(state.setIdx, state.keyMinor)] : RH_NAMES[state.rhMode];
      text(14, 126, `RH ${rhModeTxt}`, COL.GREY_HI, 2);
      const rSlotTxt = state.leadSlot === 0 ? "LIVE" : `P${state.leadSlot}`;
      text(466 - rSlotTxt.length * 12, 126, rSlotTxt, COL.GREY_HI, 2);
      drawPatchStrip(149, state.leadSlot, COL.GREY_FILL, "LIVE");

      drawTabFooter(3);
    }

    if (!state.seqOn) {
      ctx.fillStyle = "rgba(0, 0, 0, 0.72)";
      ctx.fillRect(0, 0, 480, 224);
      borderBox(70, 88, 340, 48, COL.PANEL, COL.RED_HI);
      text(textCenterX("SEQ OFF", 3), 102, "SEQ OFF", COL.WHITE, 3);
    }
  }

  function loop(now) {
    const dt = now - lastFrameTime;
    lastFrameTime = now;
    stepSequencer(dt);
    drawScreen();
    requestAnimationFrame(loop);
  }

  // ---------------- Encoder & UI Wiring ----------------
  function stepKey24(delta) {
    let idx = (state.key << 1) | (state.keyMinor ? 1 : 0);
    idx = ((idx + delta) % 24 + 24) % 24;
    state.key = idx >> 1;
    state.keyMinor = idx & 1;
  }

  function cycleBassPatchOnly(delta) {
    state.bassSlot = (((state.bassSlot - 1 + delta) % 8 + 8) % 8) + 1;
    revoiceIfActive();
  }

  function stepRhSlot(delta) {
    state.leadSlot = ((state.leadSlot + delta) % 9 + 9) % 9;
  }

  function stepRhMode(delta) {
    state.rhMode = ((state.rhMode + delta) % RH_NAMES.length + RH_NAMES.length) % RH_NAMES.length;
    updateRhLabel();
  }

  function stepBassMenuPatch(delta) {
    const cur = state.bassMode === 0 ? 0 : state.bassSlot;
    const next = ((cur + delta) % 9 + 9) % 9;
    if (next === 0) {
      if (state.bassMode !== 0) state.savedBassMode = state.bassMode;
      state.bassMode = 0;
    } else {
      state.bassSlot = next;
      if (state.bassMode === 0) state.bassMode = state.savedBassMode || 1;
    }
    revoiceIfActive();
  }

  function stepBassMode(delta, allowOff) {
    if (allowOff) {
      state.bassMode = clamp(state.bassMode + delta, 0, BASS_NAMES.length - 1);
      if (state.bassMode !== 0) state.savedBassMode = state.bassMode;
    } else {
      let s = state.bassMode === 0 ? 1 : (state.bassMode + delta);
      while (s < 1) s += 4;
      while (s > 4) s -= 4;
      state.bassMode = s;
      state.savedBassMode = s;
    }
    revoiceIfActive();
  }

  function revoiceIfActive() {
    let anyChordHeld = false;
    for (const v of state.heldKeys.values()) if (v.type === "chord") anyChordHeld = true;
    if (state.hasChord && (anyChordHeld || state.latch)) {
      triggerChord(state.lastChordIdx, state.lastVel, state.voicing);
    } else {
      stopChordVoicesOnly();
    }
  }

  function turnKnob(k, delta) {
    if (state.focusKind !== 0 && performance.now() >= state.focusUntil) {
      state.focusKind = 0;
    }
    state.knobAngles[k] += delta * 24;
    const el = document.getElementById(`knob-${k}`);
    if (el) el.style.setProperty("--angle", `${state.knobAngles[k]}deg`);

    // Active RH Sound Menu / Bass Menu on T1 MAIN
    if (state.activeTab === 0 && state.activeMenu === 1) {
      if (k === 2) {
        if (state.shift) stepRhMode(delta);
        else stepRhSlot(delta);
        refreshDomKeys();
        return;
      }
      state.activeMenu = 0;
      state.focusKind = 0;
      updateEncoderCards();
    } else if (state.activeTab === 0 && state.activeMenu === 2) {
      if (k === 3) {
        if (state.shift) stepBassMode(delta, false);
        else stepBassMenuPatch(delta);
        refreshDomKeys();
        return;
      }
      state.activeMenu = 0;
      state.focusKind = 0;
      updateEncoderCards();
    }

    // On T1 MAIN, first encoder detent wakes that parameter's focus overlay without editing
    if (state.activeTab === 0 && delta !== 0) {
      const targetFocus = k + 1;
      if (state.focusKind !== targetFocus) {
        triggerFocus(targetFocus);
        delta = delta > 0 ? delta - 1 : delta + 1;
        if (delta === 0) return;
      }
    }

    if (state.activeTab === 2) {
      if (state.shift) {
        if (k === 3) state.rateIdx = clamp(state.rateIdx + delta, 0, ARP_GAPS.length - 1);
      } else {
        if (k === 0) state.perform = clamp(state.perform + delta, 0, PERF_NAMES.length - 1);
        if (k === 1) state.rateIdx = clamp(state.rateIdx + delta, 0, ARP_GAPS.length - 1);
        if (k === 2) state.slop = clamp(state.slop + delta * 5, 0, 100);
        if (k === 3) state.latch ^= 1;
      }
      refreshDomKeys();
      return;
    }

    if (state.activeTab === 3) {
      if (!state.shift) {
        if (k === 0) { stepChordNotes(delta); revoiceIfActive(); }
        if (k === 1) stepBassMode(delta, true);
        if (k === 2) stepRhSlot(delta);
        if (k === 3) { state.voicing = clamp(state.voicing + delta, VOICING_MIN, VOICING_MAX); revoiceIfActive(); }
      }
      refreshDomKeys();
      return;
    }

    // T1 MAIN & T2 MAP
    if (state.shift) {
      if (k === 1) {
        stepRhMode(delta);
        triggerFocus(2);
      }
      if (k === 2) { stepChordNotes(delta); revoiceIfActive(); triggerFocus(3); }
      if (k === 3) { state.rateIdx = clamp(state.rateIdx + delta, 0, ARP_GAPS.length - 1); triggerFocus(4); }
      refreshDomKeys();
      return;
    }

    if (k === 0) { stepKey24(delta); revoiceIfActive(); triggerFocus(1); }
    if (k === 1) { state.setIdx = mod12(state.setIdx + delta); revoiceIfActive(); triggerFocus(2); }
    if (k === 2) { state.voicing = clamp(state.voicing + delta, VOICING_MIN, VOICING_MAX); revoiceIfActive(); triggerFocus(3); }
    if (k === 3) { state.perform = clamp(state.perform + delta, 0, PERF_NAMES.length - 1); triggerFocus(4); }
    refreshDomKeys();
  }

  function toggleTightSloppy() {
    if (state.slop > 0) {
      state.savedSlop = state.slop;
      state.slop = 0;
    } else {
      state.slop = state.savedSlop > 0 ? state.savedSlop : 55;
    }
  }

  function clickKnob(k) {
    if (state.activeTab === 2) {
      if (k === 0 || k === 3) { state.latch ^= 1; if (!state.latch && state.heldKeys.size === 0) stopChordVoicesOnly(); }
      if (k === 2) toggleTightSloppy();
      if (state.shift && k === 3) toggleTightSloppy();
      return;
    }
    if (state.activeTab === 3) {
      if (k === 0) { state.latch ^= 1; if (!state.latch && state.heldKeys.size === 0) stopChordVoicesOnly(); }
      if (k === 1) cycleBassPatchOnly(1);
      if (k === 2) stepRhMode(1);
      if (k === 3) { state.smartLead ^= 1; revoiceIfActive(); }
      refreshDomKeys();
      return;
    }
    if (state.shift && k === 0) {
      state.keyMinor ^= 1;
      revoiceIfActive();
      triggerFocus(1);
      refreshDomKeys();
      return;
    }
    if (k === 0) {
      state.latch ^= 1;
      if (!state.latch && state.heldKeys.size === 0) stopChordVoicesOnly();
      triggerFocus(1);
    } else if (k === 1) {
      setTab(state.activeTab === 1 ? 0 : 1);
    } else if (k === 2) {
      if (state.activeTab === 0) {
        state.activeMenu = state.activeMenu === 1 ? 0 : 1;
        state.focusKind = 0;
        updateEncoderCards();
      } else {
        state.smartLead ^= 1;
        revoiceIfActive();
      }
    } else if (k === 3) {
      if (state.activeTab === 0) {
        state.activeMenu = state.activeMenu === 2 ? 0 : 2;
        state.focusKind = 0;
        updateEncoderCards();
      } else {
        stepBassMode(1, true);
      }
    }
  }

  function updateEncoderCards() {
    let defs;
    if (state.activeTab === 0 && state.activeMenu === 1) {
      defs = [
        ["BLUE: SONG KEY", "Exit Menu · Turn: Exit"],
        ["OCHRE: SET", "Exit Menu · Turn: Exit"],
        ["GREY: RH SOUND", "Turn: LIVE/P1–8 · Shift: Mode · Clk: Exit"],
        ["RED: PERFORM", "Click: Switch to Bass Menu"]
      ];
    } else if (state.activeTab === 0 && state.activeMenu === 2) {
      defs = [
        ["BLUE: SONG KEY", "Exit Menu · Turn: Exit"],
        ["OCHRE: SET", "Exit Menu · Turn: Exit"],
        ["GREY: VOICING", "Click: Switch to RH Sound"],
        ["RED: BASS PATCH", "Shift: Mode (SLSH/RT/R+5/SOLO) · Clk: Exit"]
      ];
    } else if (state.activeTab === 2) {
      defs = [
        ["BLUE: PLAYSTYLE", "Click: Latch"],
        ["OCHRE: GAP / RATE", "Turn: Step / Strum Gap or Arp Rate"],
        ["GREY: SLOP", "Turn: Humanize 0–100% · Clk: Tight/Sloppy"],
        ["RED: LATCH", "Turn / Clk: Toggle · Shift: Gap / Rate"]
      ];
    } else if (state.activeTab === 3) {
      defs = [
        ["BLUE: NOTES", "Turn: SET / 3–8 · Clk: Latch"],
        ["OCHRE: BASS MODE", "Turn: OFF..SOLO · Click: Cycle Patch 1–8"],
        ["GREY: RH SOUND", "Turn: LIVE / Patch 1–8 · Clk: RH Mode"],
        ["RED: VOICING", "Turn: Dial -6..+6 · Click: Dial / Auto"]
      ];
    } else {
      defs = [
        ["BLUE: SONG KEY", "Click: Latch · S+Clk: Maj/Min"],
        ["OCHRE: SET", "Click: T2 Map · Shift: RH Mode"],
        ["GREY: VOICING", "Click: RH Sound · Shift: Notes (Set/3-8)"],
        ["RED: PERFORM", "Click: Bass Menu · Shift: Gap / Rate"]
      ];
    }
    for (let i = 0; i < 4; i++) {
      const el = document.getElementById(`enc-meta-${i}`);
      if (el) el.innerHTML = `<strong>${defs[i][0]}</strong>${defs[i][1]}`;
    }
  }

  function setTab(idx) {
    state.activeTab = idx;
    state.activeMenu = 0;
    state.focusKind = 0;
    document.querySelectorAll(".tab-btn").forEach((b) => {
      b.setAttribute("aria-pressed", Number(b.dataset.tab) === idx ? "true" : "false");
    });
    updateEncoderCards();
  }

  function updateRhLabel() {
    const el = document.getElementById("rh-label");
    if (!el) return;
    if (state.rhMode === 2) {
      const names = useSharps(state.key) ? SHARP_NAMES : NOTE_NAMES;
      const scName = SCALE_NAMES[scaleIdForSet(state.setIdx, state.keyMinor)];
      el.textContent = `RIGHT OCTAVE (F–E): SCALE (${names[state.key]} ${scName})`;
      return;
    }
    el.textContent = "RIGHT OCTAVE (F–E): " + [
      "BANK B CHORDS (24-CHORD)",
      "MELODY LOCK (SCALE TO ACTIVE CHORD)",
      "SCALE MODE"
    ][state.rhMode];
  }

  document.querySelectorAll(".tab-btn").forEach((b) => {
    b.addEventListener("click", () => setTab(Number(b.dataset.tab)));
  });

  document.querySelectorAll(".step-btn").forEach((b) => {
    b.addEventListener("click", () => turnKnob(Number(b.dataset.knob), Number(b.dataset.dir)));
  });

  document.querySelectorAll(".knob").forEach((knobEl) => {
    const k = Number(knobEl.dataset.knob);
    let dragging = false;
    let moved = false;
    let lastY = 0;

    knobEl.addEventListener("pointerdown", (e) => {
      dragging = true;
      moved = false;
      lastY = e.clientY;
      knobEl.setPointerCapture(e.pointerId);
    });
    knobEl.addEventListener("pointermove", (e) => {
      if (!dragging) return;
      const dy = lastY - e.clientY;
      if (Math.abs(dy) >= 12) {
        const steps = dy > 0 ? 1 : -1;
        turnKnob(k, steps);
        lastY = e.clientY;
        moved = true;
      }
    });
    knobEl.addEventListener("pointerup", () => {
      if (dragging && !moved) clickKnob(k);
      dragging = false;
    });
    knobEl.addEventListener("wheel", (e) => {
      e.preventDefault();
      turnKnob(k, e.deltaY < 0 ? 1 : -1);
    }, { passive: false });
  });

  const shiftBtn = document.getElementById("shift-btn");
  shiftBtn.addEventListener("click", () => {
    state.shift = !state.shift;
    shiftBtn.setAttribute("aria-pressed", state.shift ? "true" : "false");
  });

  function stepMasterOctave(delta) {
    const next = clamp(state.masterOctave + delta, OCT_MIN, OCT_MAX);
    const diff = next - state.masterOctave;
    if (!diff) return;
    state.masterOctave = next;
    state.prevPitches = state.prevPitches.map((p) => clamp(p + diff * 12, 24, 108));
    state.activePitches = state.activePitches.map((p) => clamp(p + diff * 12, 24, 108));
    revoiceIfActive();
    refreshDomKeys();
  }

  document.getElementById("oct-down-btn").addEventListener("click", () => stepMasterOctave(-1));
  const octUpBtn = document.getElementById("oct-up-btn");
  if (octUpBtn) octUpBtn.addEventListener("click", () => stepMasterOctave(1));

  const seqBtn = document.getElementById("seq-btn");
  seqBtn.addEventListener("click", () => {
    state.seqOn = !state.seqOn;
    seqBtn.setAttribute("aria-pressed", state.seqOn ? "true" : "false");
    seqBtn.textContent = state.seqOn ? "SEQ ON" : "SEQ OFF";
    if (!state.seqOn) {
      state.heldKeys.clear();
      stopChordVoicesOnly();
      synth.allOff();
      refreshDomKeys();
    }
  });

  document.getElementById("synth-preset").addEventListener("change", (e) => {
    synth.preset = e.target.value;
  });

  const bpmSlider = document.getElementById("bpm-slider");
  bpmSlider.addEventListener("input", () => {
    state.bpm = Number(bpmSlider.value);
    document.getElementById("bpm-val").textContent = String(state.bpm);
  });

  // ---------------- Build 24-Key OP-1 Field Piano ----------------
  const wLayer = document.getElementById("wkeys-layer");
  const bLayer = document.getElementById("bkeys-layer");
  const IS_BLACK = [0, 1, 0, 1, 0, 1, 0, 0, 1, 0, 1, 0];
  const WHITE_POS = [0, 0, 1, 1, 2, 2, 3, 4, 4, 5, 5, 6];
  const QWERTY_LEFT = {
    KeyZ: 0, KeyS: 1, KeyX: 2, KeyD: 3, KeyC: 4, KeyF: 5, KeyV: 6,
    KeyB: 7, KeyH: 8, KeyN: 9, KeyJ: 10, KeyM: 11,
    Comma: 12, KeyL: 13, Period: 14, Semicolon: 15, Slash: 16
  };
  const keyEls = new Map();

  for (let oct = 0; oct < 2; oct++) {
    for (let k = 0; k < 12; k++) {
      const idx = oct * 12 + k;
      const el = document.createElement("button");
      el.type = "button";
      el.className = IS_BLACK[k] ? "bkey" : "wkey";
      el.innerHTML = `<span class="kchord"></span><span class="kname">${KEY_LABELS[k]}</span>`;
      if (IS_BLACK[k]) {
        const wSlot = oct * 7 + WHITE_POS[k];
        el.style.left = `${((wSlot + 1) / 14) * 100}%`;
        bLayer.appendChild(el);
      } else {
        wLayer.appendChild(el);
      }
      el.addEventListener("pointerdown", (e) => {
        e.preventDefault();
        el.setPointerCapture(e.pointerId);
        pressKey(idx, 108);
      });
      el.addEventListener("pointerup", () => releaseKey(idx));
      el.addEventListener("pointercancel", () => releaseKey(idx));
      keyEls.set(idx, el);
    }
  }

  function refreshDomKeys() {
    const set = SETS[state.setIdx];
    const chordPcs = new Set(state.activePitches.map(mod12));
    const names = useSharps(state.key) ? SHARP_NAMES : NOTE_NAMES;
    for (let i = 0; i < 24; i++) {
      const el = keyEls.get(i);
      if (!el) continue;
      el.classList.toggle("active", state.heldKeys.has(i));
      const pc = mod12((i % 12) + 5);
      el.classList.toggle("in-chord", chordPcs.has(pc));
      let label = "";
      if (i < 12 || state.rhMode === 0) {
        label = formatChordName(resolveChord(set, i, state.keyMinor), state.key);
      } else if (state.rhMode === 1) {
        label = "MEL";
      } else {
        const scNote = computeScaleNote(state.setIdx, state.key, state.keyMinor, i - 12, state.masterOctave);
        label = names[mod12(scNote)] + (Math.floor(scNote / 12) - 1);
      }
      el.querySelector(".kchord").textContent = label;
    }
    updateRhLabel();
  }

  window.addEventListener("keydown", (e) => {
    if (e.repeat) return;
    if (e.code === "ShiftLeft" || e.code === "ShiftRight") {
      state.shift = true;
      shiftBtn.setAttribute("aria-pressed", "true");
      return;
    }
    if (e.code === "Space") {
      e.preventDefault();
      clickKnob(0);
      return;
    }
    if (e.code in QWERTY_LEFT) pressKey(QWERTY_LEFT[e.code], 108);
  });

  window.addEventListener("keyup", (e) => {
    if (e.code === "ShiftLeft" || e.code === "ShiftRight") {
      state.shift = false;
      shiftBtn.setAttribute("aria-pressed", "false");
      return;
    }
    if (e.code in QWERTY_LEFT) releaseKey(QWERTY_LEFT[e.code]);
  });

  const scaleBtn = document.getElementById("scale-btn");
  if (scaleBtn) {
    scaleBtn.addEventListener("click", () => {
      const real = canvas.classList.toggle("real-size");
      scaleBtn.setAttribute("aria-pressed", real ? "true" : "false");
      scaleBtn.textContent = real ? "VIEW: 1:1 (55mm)" : "VIEW: FIT";
    });
  }

  // ---------------- Optional Web MIDI Input ----------------
  const midiBtn = document.getElementById("midi-btn");
  midiBtn.addEventListener("click", async () => {
    if (!navigator.requestMIDIAccess) {
      midiBtn.textContent = "NO MIDI";
      return;
    }
    try {
      const access = await navigator.requestMIDIAccess();
      let count = 0;
      for (const input of access.inputs.values()) {
        count++;
        input.onmidimessage = (msg) => {
          const [st, d1, d2] = msg.data;
          const cmd = st & 0xf0;
          const kIdx = d1 - 53;
          const norm = kIdx >= 0 && kIdx < 24 ? kIdx : mod12(d1 - 53);
          if (cmd === 0x90 && d2 > 0) pressKey(norm, d2);
          else if (cmd === 0x80 || (cmd === 0x90 && d2 === 0)) releaseKey(norm);
        };
      }
      midiBtn.textContent = count > 0 ? `MIDI: ${count} IN` : "MIDI: NONE";
      midiBtn.setAttribute("aria-pressed", count > 0 ? "true" : "false");
    } catch (_) {
      midiBtn.textContent = "MIDI ERR";
    }
  });

  updateEncoderCards();
  refreshDomKeys();
  requestAnimationFrame(loop);
})();
