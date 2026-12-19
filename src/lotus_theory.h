#ifndef LOTUS_THEORY_H
#define LOTUS_THEORY_H

#include "lotus_sets.h"

enum {
    LOTUS_MAX_SYNTH_VOICES = 6,
    LOTUS_MAX_CHORD_VOICES = 8,
    LOTUS_CHORD_NOTES_SET = 0,
    LOTUS_CHORD_NOTES_MIN = 3,
    LOTUS_CHORD_NOTES_MAX = 8,
    LOTUS_OCT_MIN = -4,
    LOTUS_OCT_MAX = 4,
    LOTUS_KEY_COUNT = 12
};

enum {
    VOI_CLOSE = 0,
    VOI_INV1  = 1,
    VOI_INV2  = 2,
    VOI_DROP2 = 3,
    VOI_WIDE  = 4,
    VOI_HIGH  = 5,
    VOI_COUNT = 6
};

static const char* const LOTUS_VOICING_NAMES[VOI_COUNT] = {
    "CLOSE", "INV 1", "INV 2", "DROP 2", "WIDE", "HIGH"
};

static const char* const LOTUS_VOICING_SHORT[VOI_COUNT] = {
    "CLS", "I1", "I2", "DRP", "WID", "HI"
};

enum {
    BASS_SLASH = 0,
    BASS_ROOT  = 1,
    BASS_SUB   = 2,
    BASS_PEDAL = 3,
    BASS_SOLO  = 4,
    BASS_MODE_COUNT = 5
};

static inline int clamp_i(int v, int lo, int hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

static inline int abs_i(int v) {
    return v < 0 ? -v : v;
}

// Pure integer mod 12 (returns 0..11) without runtime '/' or '%' instructions.
static inline int mod12(int x) {
    while (x < 0) x += 12;
    while (x >= 12) x -= 12;
    return x;
}

// Pure integer floor division by 12 without runtime '/' or '%' instructions.
static inline int div12_floor(int x) {
    int q = 0;
    while (x < 0) {
        x += 12;
        --q;
    }
    while (x >= 12) {
        x -= 12;
        ++q;
    }
    return q;
}

// Signed semitone offset from C (-7..+4: F..B below C, C=0, C#..E above C)
// matching the OP-1 Field's 2-octave keyboard centered on C.
static inline int signed_key_offset(int key) {
    int k = mod12(key);
    return (k >= 5) ? (k - 12) : k;
}

// Tonic MIDI note anchored to the OP-1 Field keyboard's 'C' key for the active master octave.
static inline int tonic_root_midi(int key, int oct_bias) {
    return 60 + signed_key_offset(key) + clamp_i(oct_bias, LOTUS_OCT_MIN, LOTUS_OCT_MAX) * 12;
}

// Signed semitone offset of a chord root relative to the tonic (-7..+4) so chords stay grouped around 'C'.
static inline int signed_rel_root(int rel_pc) {
    int r = mod12(rel_pc);
    return (r >= 5) ? (r - 12) : r;
}

static const char* const LOTUS_NOTE_NAMES[12] = {
    "C", "Db", "D", "Eb", "E", "F", "Gb", "G", "Ab", "A", "Bb", "B"
};

static const char* const LOTUS_SHARP_NAMES[12] = {
    "C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"
};

static const char* const LOTUS_ROLE_NAMES[5] = {
    "HOME", "ANCHOR", "BORROW", "TENSN", "PIVOT"
};

static inline int str_append(char* dst, int pos, int cap, const char* src) {
    if (!src || cap <= 1) return pos;
    while (*src && pos < cap - 1) {
        dst[pos++] = *src++;
    }
    dst[pos] = '\0';
    return pos;
}

struct LotusResolvedChord {
    int root;
    int bass;
    int intervals[5];
    int count;
    int role;
    char suffix[12];
    char roman[10];
};

static inline void copy_str(char* dst, int cap, const char* src) {
    if (!dst || cap <= 0) return;
    int i = 0;
    if (src) {
        while (src[i] != '\0' && i < cap - 1) {
            dst[i] = src[i];
            ++i;
        }
    }
    dst[i] = '\0';
}

static inline int has_iv(const int* ivs, int count, int target) {
    for (int i = 0; i < count; ++i) {
        if (ivs[i] == target) return 1;
    }
    return 0;
}

static inline void replace_iv(int* ivs, int count, int old_v, int new_v) {
    for (int i = 0; i < count; ++i) {
        if (ivs[i] == old_v) ivs[i] = new_v;
    }
}

static inline void sort_dedupe_ivs(int* ivs, int& count) {
    for (int i = 0; i < count; ++i) {
        for (int j = i + 1; j < count; ++j) {
            if (ivs[j] < ivs[i]) {
                int t = ivs[i];
                ivs[i] = ivs[j];
                ivs[j] = t;
            }
        }
    }
    int out = 0;
    for (int i = 0; i < count; ++i) {
        if (out == 0 || ivs[out - 1] != ivs[i]) {
            ivs[out++] = ivs[i];
        }
    }
    count = out;
}

static inline void derive_chord_suffix(const int* ivs, int count, char* out, int cap) {
    int has_min3 = has_iv(ivs, count, 3);
    int has_maj3 = has_iv(ivs, count, 4);
    int has_sus2 = !has_min3 && !has_maj3 && has_iv(ivs, count, 2);
    int has_sus4 = !has_min3 && !has_maj3 && has_iv(ivs, count, 5);
    int has_b5   = has_iv(ivs, count, 6);
    int has_p5   = has_iv(ivs, count, 7);
    int has_aug5 = !has_p5 && has_iv(ivs, count, 8);
    int has_6    = has_iv(ivs, count, 9);
    int has_b7   = has_iv(ivs, count, 10);
    int has_maj7 = has_iv(ivs, count, 11);
    int has_b9   = has_iv(ivs, count, 13);
    int has_9    = has_iv(ivs, count, 14);
    int has_s9   = has_iv(ivs, count, 15);
    int has_11   = has_iv(ivs, count, 17);
    int has_s11  = has_iv(ivs, count, 18);
    int has_b13  = has_iv(ivs, count, 20);
    int has_13   = has_iv(ivs, count, 21);

    if (has_sus4) {
        if (has_b7 && has_9) { copy_str(out, cap, "9sus4"); return; }
        if (has_b7) { copy_str(out, cap, "7sus4"); return; }
        copy_str(out, cap, "sus4");
        return;
    }
    if (has_sus2) {
        if (has_maj7) { copy_str(out, cap, "sus2+"); return; }
        copy_str(out, cap, "sus2");
        return;
    }
    if (has_min3) {
        if (has_b5 && !has_p5) {
            if (has_6 && !has_b7 && !has_maj7) { copy_str(out, cap, "dim7"); return; }
            if (has_b7 && has_9) { copy_str(out, cap, "m9b5"); return; }
            if (has_b7) { copy_str(out, cap, "m7b5"); return; }
            if (has_maj7 && has_9) { copy_str(out, cap, "mM9b5"); return; }
            copy_str(out, cap, "dim");
            return;
        }
        if (has_maj7) { copy_str(out, cap, "mM7"); return; }
        if (has_b7) {
            if (has_11) { copy_str(out, cap, "m11"); return; }
            if (has_s11) { copy_str(out, cap, "m7#11"); return; }
            if (has_9) { copy_str(out, cap, "m9"); return; }
            copy_str(out, cap, "m7");
            return;
        }
        if (has_6 && has_9) { copy_str(out, cap, "m6/9"); return; }
        if (has_6) { copy_str(out, cap, "m6"); return; }
        if (has_9) { copy_str(out, cap, "madd9"); return; }
        copy_str(out, cap, "m");
        return;
    }
    if (has_aug5 && has_maj3) {
        if (has_b7) { copy_str(out, cap, "7#5"); return; }
        copy_str(out, cap, "aug");
        return;
    }
    if (has_maj7) {
        if (has_s11) { copy_str(out, cap, has_9 ? "M9#11" : "M7#11"); return; }
        if (has_9) { copy_str(out, cap, "maj9"); return; }
        copy_str(out, cap, "maj7");
        return;
    }
    if (has_b7) {
        if (has_s9 && has_b9) { copy_str(out, cap, "7alt"); return; }
        if (has_b13) { copy_str(out, cap, "7b13"); return; }
        if (has_13) { copy_str(out, cap, "13"); return; }
        if (has_s11) { copy_str(out, cap, "7#11"); return; }
        if (has_s9) { copy_str(out, cap, "7#9"); return; }
        if (has_b9) { copy_str(out, cap, "7b9"); return; }
        if (has_9) { copy_str(out, cap, "9"); return; }
        copy_str(out, cap, "7");
        return;
    }
    if (has_6 && has_9) { copy_str(out, cap, "6/9"); return; }
    if (has_6) { copy_str(out, cap, "6"); return; }
    if (has_9) { copy_str(out, cap, "add9"); return; }
    copy_str(out, cap, "");
}

static inline void derive_chord_roman(const LotusResolvedChord& c, char* out, int cap) {
    static const char* const MAJ_DEG[12] = {
        "I", "bII", "II", "bIII", "III", "IV", "#IV", "V", "bVI", "VI", "bVII", "VII"
    };
    static const char* const MIN_DEG[12] = {
        "i", "bii", "ii", "biii", "iii", "iv", "#iv", "v", "bvi", "vi", "bvii", "vii"
    };
    int r = mod12(c.root);
    int is_min3 = has_iv(c.intervals, c.count, 3);
    int is_b5 = has_iv(c.intervals, c.count, 6) && !has_iv(c.intervals, c.count, 7);
    int is_b7 = has_iv(c.intervals, c.count, 10);
    int is_maj3 = has_iv(c.intervals, c.count, 4);
    int pos = 0;
    pos = str_append(out, pos, cap, is_min3 ? MIN_DEG[r] : MAJ_DEG[r]);
    if (is_min3 && is_b5) {
        pos = str_append(out, pos, cap, is_b7 ? "0" : "o");
    } else if (is_maj3 && is_b7) {
        pos = str_append(out, pos, cap, "7");
    }
    if (mod12(c.bass) != r) {
        pos = str_append(out, pos, cap, "/");
        str_append(out, pos, cap, MAJ_DEG[mod12(c.bass)]);
    }
}

static inline void resolve_chord(const LotusHarmonicSet& set, int chord_idx, int want_minor, LotusResolvedChord& out) {
    int idx = clamp_i(chord_idx, 0, LOTUS_SET_CHORDS - 1);
    const LotusChordDef& c = set.chords[idx];
    out.root = mod12((int)c.root);
    out.bass = mod12((int)c.bass);
    out.count = clamp_i((int)c.count, 1, 5);
    for (int i = 0; i < out.count; ++i) out.intervals[i] = (int)c.intervals[i];
    out.role = (int)c.role;
    copy_str(out.suffix, sizeof(out.suffix), c.suffix);
    copy_str(out.roman, sizeof(out.roman), c.roman);

    int set_min = set.is_minor ? 1 : 0;
    int target_min = want_minor ? 1 : 0;
    if (set_min == target_min) return;

    int has_min3 = has_iv(out.intervals, out.count, 3);
    int has_maj3 = has_iv(out.intervals, out.count, 4);
    int has_b5   = has_iv(out.intervals, out.count, 6);
    int has_p5   = has_iv(out.intervals, out.count, 7);
    int has_b7   = has_iv(out.intervals, out.count, 10);
    int is_dom   = (has_maj3 && has_b7) ? 1 : 0;

    enum {
        M_KEEP = 0,
        M_MAJ_TO_MIN = 1,
        M_MIN_TO_MAJ = 2,
        M_MIN_TO_HDIM = 3,
        M_HDIM_TO_MIN = 4,
        M_MIN_TO_DOM = 5,
        M_DIM_TO_MAJ = 6
    };
    int mode = M_KEEP;
    int new_root = out.root;

    if (target_min) {
        if (out.root == 0 || out.root == 5) {
            if (has_maj3 && !is_dom) mode = M_MAJ_TO_MIN;
            else if (has_min3) mode = M_MIN_TO_MAJ;
        } else if (out.root == 4) {
            new_root = 3;
            if (has_min3) mode = M_MIN_TO_MAJ;
        } else if (out.root == 9) {
            new_root = 8;
            if (has_min3) mode = M_MIN_TO_MAJ;
        } else if (out.root == 2) {
            if (has_min3 && has_p5) mode = M_MIN_TO_HDIM;
        } else if (out.root == 7) {
            if (has_maj3 && !is_dom) mode = M_MAJ_TO_MIN;
        } else if (out.root == 11) {
            new_root = 10;
            if (has_min3 && has_b5) mode = M_DIM_TO_MAJ;
            else if (has_min3) mode = M_MIN_TO_MAJ;
        } else if (out.root == 3) {
            new_root = 4;
        } else if (out.root == 8) {
            new_root = 9;
            if (has_maj3 && !is_dom) mode = M_MAJ_TO_MIN;
        }
    } else {
        if (out.root == 0 || out.root == 5) {
            if (has_min3) mode = M_MIN_TO_MAJ;
            else if (out.root == 5 && has_maj3 && !is_dom) mode = M_MAJ_TO_MIN;
        } else if (out.root == 7) {
            if (has_min3 && has_b7) mode = M_MIN_TO_DOM;
            else if (has_min3) mode = M_MIN_TO_MAJ;
        } else if (out.root == 3) {
            new_root = 4;
            if (has_maj3 && !is_dom) mode = M_MAJ_TO_MIN;
        } else if (out.root == 8) {
            new_root = 9;
            if (has_maj3 && !is_dom) mode = M_MAJ_TO_MIN;
        } else if (out.root == 2) {
            if (has_min3 && has_b5) mode = M_HDIM_TO_MIN;
        }
    }

    if (mode == M_KEEP && new_root == out.root) return;

    if (mode == M_MAJ_TO_MIN) {
        replace_iv(out.intervals, out.count, 4, 3);
        replace_iv(out.intervals, out.count, 11, 10);
    } else if (mode == M_MIN_TO_MAJ) {
        replace_iv(out.intervals, out.count, 3, 4);
        replace_iv(out.intervals, out.count, 10, 11);
    } else if (mode == M_MIN_TO_DOM) {
        replace_iv(out.intervals, out.count, 3, 4);
    } else if (mode == M_MIN_TO_HDIM) {
        replace_iv(out.intervals, out.count, 7, 6);
    } else if (mode == M_HDIM_TO_MIN) {
        replace_iv(out.intervals, out.count, 6, 7);
    } else if (mode == M_DIM_TO_MAJ) {
        replace_iv(out.intervals, out.count, 3, 4);
        replace_iv(out.intervals, out.count, 6, 7);
        replace_iv(out.intervals, out.count, 10, 11);
    }
    sort_dedupe_ivs(out.intervals, out.count);

    if (out.bass == out.root) {
        out.bass = new_root;
    } else {
        int rel_b = mod12(out.bass - out.root);
        if (mode == M_MAJ_TO_MIN) {
            if (rel_b == 4) rel_b = 3;
            else if (rel_b == 11) rel_b = 10;
        } else if (mode == M_MIN_TO_MAJ) {
            if (rel_b == 3) rel_b = 4;
            else if (rel_b == 10) rel_b = 11;
        } else if (mode == M_MIN_TO_DOM) {
            if (rel_b == 3) rel_b = 4;
        } else if (mode == M_MIN_TO_HDIM) {
            if (rel_b == 7) rel_b = 6;
        } else if (mode == M_HDIM_TO_MIN) {
            if (rel_b == 6) rel_b = 7;
        } else if (mode == M_DIM_TO_MAJ) {
            if (rel_b == 3) rel_b = 4;
            else if (rel_b == 6) rel_b = 7;
            else if (rel_b == 10) rel_b = 11;
        }
        out.bass = mod12(new_root + rel_b);
    }
    out.root = new_root;

    derive_chord_suffix(out.intervals, out.count, out.suffix, sizeof(out.suffix));
    derive_chord_roman(out, out.roman, sizeof(out.roman));
}

// Keys on OP-1 Field run F..E (0..11): F=0, F#=1, G=2, G#=3, A=4, A#=5, B=6, C=7, C#=8, D=9, D#=10, E=11.
static const char* const LOTUS_KEY_LABELS[12] = {
    "F", "F#", "G", "G#", "A", "A#", "B", "C", "C#", "D", "D#", "E"
};

static inline int use_sharps_for_key(int key) {
    // G(7), D(2), A(9), E(4), B(11) prefer sharp spellings for natural roots.
    return (key == 7 || key == 2 || key == 9 || key == 4 || key == 11) ? 1 : 0;
}

static inline int int_append(char* dst, int pos, int cap, int val) {
    if (cap <= 1) return pos;
    if (val < 0) {
        if (pos < cap - 1) dst[pos++] = '-';
        val = -val;
    }
    char rev[12];
    int n = 0;
    if (val == 0) {
        rev[n++] = '0';
    } else {
        while (val > 0 && n < 11) {
            int q = 0;
            int rem = val;
            while (rem >= 10) { rem -= 10; ++q; }
            rev[n++] = (char)('0' + rem);
            val = q;
        }
    }
    while (n > 0 && pos < cap - 1) {
        dst[pos++] = rev[--n];
    }
    dst[pos] = '\0';
    return pos;
}

static inline void format_chord_name(const LotusResolvedChord& c, int key, char* out, int cap) {
    if (!out || cap <= 0) return;
    out[0] = '\0';
    int root_pc = mod12(key + c.root);
    int bass_pc = mod12(key + c.bass);
    const char* const* names = use_sharps_for_key(key) ? LOTUS_SHARP_NAMES : LOTUS_NOTE_NAMES;
    int pos = 0;
    pos = str_append(out, pos, cap, names[root_pc]);
    pos = str_append(out, pos, cap, c.suffix);
    if (bass_pc != root_pc) {
        pos = str_append(out, pos, cap, "/");
        pos = str_append(out, pos, cap, names[bass_pc]);
    }
}

static inline void format_chord_name(const LotusChordDef& c, int key, char* out, int cap) {
    LotusResolvedChord rc;
    rc.root = mod12((int)c.root);
    rc.bass = mod12((int)c.bass);
    rc.count = clamp_i((int)c.count, 1, 5);
    for (int i = 0; i < rc.count; ++i) rc.intervals[i] = (int)c.intervals[i];
    rc.role = (int)c.role;
    copy_str(rc.suffix, sizeof(rc.suffix), c.suffix);
    copy_str(rc.roman, sizeof(rc.roman), c.roman);
    format_chord_name(rc, key, out, cap);
}

static inline void sort_and_dedupe(int* notes, int& count, int max_voices) {
    for (int i = 0; i < count; ++i) {
        for (int j = i + 1; j < count; ++j) {
            if (notes[j] < notes[i]) {
                int t = notes[i];
                notes[i] = notes[j];
                notes[j] = t;
            }
        }
    }
    int out = 0;
    for (int i = 0; i < count; ++i) {
        int n = clamp_i(notes[i], 24, 108);
        if (out == 0 || notes[out - 1] != n) {
            notes[out++] = n;
        }
        if (out >= max_voices) break;
    }
    count = out;
}

// Classic chord voicings (CLOSE, INV 1, INV 2, DROP 2, WIDE, HIGH).
static inline void apply_classic_voicing(int* notes, int& count, int voicing) {
    if (count <= 0) return;
    int v = clamp_i(voicing, 0, VOI_COUNT - 1);
    if (v == VOI_CLOSE) return;

    if (v == VOI_INV1 || v == VOI_INV2) {
        int lifts = (v == VOI_INV2 && count >= 3) ? 2 : 1;
        while (lifts > 0) {
            int cand = notes[0] + 12;
            while (cand + 12 <= 108 && has_iv(notes, count, cand)) cand += 12;
            if (cand <= 108 && !has_iv(notes, count, cand)) {
                notes[0] = cand;
                sort_and_dedupe(notes, count, LOTUS_MAX_CHORD_VOICES);
            }
            --lifts;
        }
        return;
    }

    if (v == VOI_DROP2) {
        if (count >= 3) {
            int cand = notes[count - 2] - 12;
            if (cand >= 24 && !has_iv(notes, count, cand)) {
                notes[count - 2] = cand;
                sort_and_dedupe(notes, count, LOTUS_MAX_CHORD_VOICES);
            }
        }
        return;
    }

    if (v == VOI_WIDE) {
        int orig_n = count;
        int orig[LOTUS_MAX_CHORD_VOICES];
        for (int i = 0; i < orig_n; ++i) orig[i] = notes[i];
        if (orig_n >= 3) {
            int c1 = orig[1] + 12;
            if (c1 <= 108 && !has_iv(notes, count, c1)) notes[1] = c1;
        }
        if (orig_n >= 5) {
            int c3 = orig[3] + 12;
            if (c3 <= 108 && !has_iv(notes, count, c3)) notes[3] = c3;
        }
        sort_and_dedupe(notes, count, LOTUS_MAX_CHORD_VOICES);
        return;
    }

    if (v == VOI_HIGH) {
        if (notes[count - 1] + 12 <= 108) {
            for (int i = 0; i < count; ++i) notes[i] += 12;
            sort_and_dedupe(notes, count, LOTUS_MAX_CHORD_VOICES);
        }
    }
}

static inline int voice_leading_cost(const int* cand, int c_count, const int* prev, int p_count, int target_center) {
    if (p_count <= 0 || c_count <= 0) return 0;
    int prev_sum = 0;
    for (int i = 0; i < p_count; ++i) prev_sum += prev[i];
    int cand_sum = 0;
    for (int i = 0; i < c_count; ++i) cand_sum += cand[i];

    int lo_soft = clamp_i(target_center - 18, 24, 96);
    int hi_soft = clamp_i(target_center + 18, 36, 108);

    // Match each candidate note to its nearest previous pitch + penalize wide centroid drift.
    int total = 0;
    for (int i = 0; i < c_count; ++i) {
        int best = 127;
        for (int j = 0; j < p_count; ++j) {
            int d = abs_i(cand[i] - prev[j]);
            if (d < best) best = d;
        }
        total += best;
        if (cand[i] < lo_soft) total += (lo_soft - cand[i]) << 1;
        if (cand[i] > hi_soft) total += (cand[i] - hi_soft) << 1;
    }
    int avg_pen = abs_i((cand_sum * p_count) - (prev_sum * c_count));
    int dial_pen = abs_i(cand_sum - (target_center * c_count));
    return (total << 2) + avg_pen + dial_pen;
}

static inline int build_voicing(
    const LotusResolvedChord& chord,
    int key,
    int voicing_pos,
    int smart_lead,
    int oct_bias,
    int target_notes,
    const int* prev_pitches,
    int prev_count,
    int* out_pitches
) {
    int raw_count = clamp_i(chord.count, 1, 5);
    int cap = (target_notes <= 0) ? raw_count : clamp_i(target_notes, 1, LOTUS_MAX_CHORD_VOICES);
    int tonic = tonic_root_midi(key, oct_bias);
    int base_root = tonic + signed_rel_root(chord.root);
    while (base_root < 24) base_root += 12;
    while (base_root > 96) base_root -= 12;

    int base_notes[LOTUS_MAX_CHORD_VOICES];
    int base_len = (raw_count < cap) ? raw_count : cap;
    for (int i = 0; i < base_len; ++i) {
        base_notes[i] = clamp_i(base_root + chord.intervals[i], 24, 108);
    }
    sort_and_dedupe(base_notes, base_len, cap);

    // Expand to target note count (up to 8) via ascending octave doublings when chord has fewer tones
    int seed_n = base_len;
    for (int oct_add = 12; oct_add <= 36 && base_len < cap; oct_add += 12) {
        for (int i = 0; i < seed_n && base_len < cap; ++i) {
            int p = base_notes[i] + oct_add;
            if (p <= 104 && !has_iv(base_notes, base_len, p)) {
                base_notes[base_len++] = p;
            }
        }
    }
    sort_and_dedupe(base_notes, base_len, cap);
    int v_idx = clamp_i(voicing_pos, 0, VOI_COUNT - 1);
    apply_classic_voicing(base_notes, base_len, v_idx);
    sort_and_dedupe(base_notes, base_len, cap);

    if (!smart_lead || prev_count <= 0) {
        for (int i = 0; i < base_len; ++i) out_pitches[i] = base_notes[i];
        return base_len;
    }

    static const int VOI_CENTER_OFF[VOI_COUNT] = { 4, 7, 10, 2, 9, 16 };
    int target_center = tonic + VOI_CENTER_OFF[v_idx];
    int lo_hard = clamp_i(target_center - 24, 24, 96);
    int hi_hard = clamp_i(target_center + 24, 36, 108);
    int best_notes[LOTUS_MAX_CHORD_VOICES];
    int best_count = base_len;
    int best_cost = 0x3fffffff;

    for (int oct = -1; oct <= 1; ++oct) {
        for (int inv = 0; inv < base_len; ++inv) {
            int cand[LOTUS_MAX_CHORD_VOICES];
            int c_count = base_len;
            for (int i = 0; i < c_count; ++i) {
                cand[i] = base_notes[i] + oct * 12 + (i < inv ? 12 : 0);
            }
            sort_and_dedupe(cand, c_count, cap);
            int out_of_range = 0;
            for (int i = 0; i < c_count; ++i) {
                if (cand[i] < lo_hard || cand[i] > hi_hard) out_of_range += 16;
            }
            int cost = voice_leading_cost(cand, c_count, prev_pitches, prev_count, target_center) + out_of_range;
            if (cost < best_cost) {
                best_cost = cost;
                best_count = c_count;
                for (int i = 0; i < c_count; ++i) best_notes[i] = cand[i];
            }
        }
    }

    for (int i = 0; i < best_count; ++i) out_pitches[i] = best_notes[i];
    return best_count;
}

static inline int compute_bass_pitch(
    const LotusResolvedChord& chord,
    int key,
    int bass_mode,
    int oct_bias
) {
    int tonic = tonic_root_midi(key, oct_bias);
    int pitch = tonic - 12;
    if (bass_mode == BASS_PEDAL) {
        pitch = tonic - 12; // Steady Song-Key tonic pedal under every chord
    } else if (bass_mode == BASS_ROOT) {
        pitch = tonic + signed_rel_root(chord.root) - 12;
    } else if (bass_mode == BASS_SUB) {
        pitch = tonic + signed_rel_root(chord.bass) - 24; // Deep -2 octaves
    } else {
        // BASS_SLASH and BASS_SOLO follow written slash/inversion bass
        pitch = tonic + signed_rel_root(chord.bass) - 12;
    }
    while (pitch < 24) pitch += 12;
    while (pitch > 96) pitch -= 12;
    return pitch;
}

static inline int base_root_pc_above(int base_oct, int pc) {
    int base_pc = mod12(base_oct);
    int delta = mod12(pc - base_pc);
    return base_oct + delta;
}

// Compute a chord- and key-safe melody note for Right-Hand MELODY_LOCK / Lead mode (rh_idx 0..11).
static inline int compute_melody_note(
    const LotusResolvedChord& chord,
    int key,
    int key_minor,
    int rh_idx,
    int oct_bias
) {
    int chord_pcs[6];
    int n_pcs = clamp_i(chord.count, 1, 5);
    for (int i = 0; i < n_pcs; ++i) {
        chord_pcs[i] = mod12(key + chord.root + chord.intervals[i]);
    }

    static const int MAJ_SCALE_OFFSETS[7] = { 0, 2, 4, 5, 7, 9, 11 };
    static const int MIN_SCALE_OFFSETS[7] = { 0, 2, 3, 5, 7, 8, 10 };
    const int* scale = key_minor ? MIN_SCALE_OFFSETS : MAJ_SCALE_OFFSETS;

    int idx = clamp_i(rh_idx, 0, 11);
    int base_oct = 60 + clamp_i(oct_bias, LOTUS_OCT_MIN, LOTUS_OCT_MAX) * 12;

    static const int IS_WHITE[12] = { 1, 0, 1, 0, 1, 0, 1, 1, 0, 1, 0, 1 };
    static const int WHITE_RANK[12] = { 0, 0, 1, 1, 2, 2, 3, 4, 4, 5, 5, 6 };

    int note = 60;
    if (IS_WHITE[idx]) {
        int rank = WHITE_RANK[idx];
        int tone_idx = rank;
        int extra_oct = 0;
        while (tone_idx >= n_pcs) {
            tone_idx -= n_pcs;
            extra_oct += 12;
        }
        int pc = chord_pcs[tone_idx];
        note = base_root_pc_above(base_oct, pc) + extra_oct;
    } else {
        int rank = WHITE_RANK[idx];
        int sc_pc = mod12(key + scale[rank]);
        note = base_root_pc_above(base_oct, sc_pc) + (rank >= 4 ? 12 : 0);
    }
    return clamp_i(note, 36, 108);
}

enum {
    SCALE_IONIAN = 0,
    SCALE_DORIAN = 1,
    SCALE_PHRYGIAN = 2,
    SCALE_LYDIAN = 3,
    SCALE_MIXOLYDIAN = 4,
    SCALE_AEOLIAN = 5,
    SCALE_HARM_MIN = 6,
    SCALE_MAJ_BLUES = 7,
    SCALE_MIN_BLUES = 8,
    SCALE_HIJAZ = 9,
    SCALE_COUNT = 10
};

static const int LOTUS_SCALES[SCALE_COUNT][7] = {
    { 0, 2, 4, 5, 7, 9, 11 }, // MAJOR (Ionian)
    { 0, 2, 3, 5, 7, 9, 10 }, // DORIAN
    { 0, 1, 3, 5, 7, 8, 10 }, // PHRYG (Phrygian)
    { 0, 2, 4, 6, 7, 9, 11 }, // LYDIAN
    { 0, 2, 4, 5, 7, 9, 10 }, // MIXO (Mixolydian)
    { 0, 2, 3, 5, 7, 8, 10 }, // MINOR (Aeolian)
    { 0, 2, 3, 5, 7, 8, 11 }, // HARM m (Harmonic Minor)
    { 0, 2, 3, 4, 7, 9, 10 }, // BLUES (Major Blues / R&B)
    { 0, 2, 3, 5, 6, 7, 10 }, // mBLUES (Minor Blues w/ b5)
    { 0, 1, 4, 5, 7, 8, 10 }  // HIJAZ (Phrygian Dominant)
};

static const char* const LOTUS_SCALE_NAMES[SCALE_COUNT] = {
    "MAJOR", "DORIAN", "PHRYG", "LYDIAN", "MIXO",
    "MINOR", "HARM m", "BLUES", "mBLUES", "HIJAZ"
};

static const int LOTUS_SET_SCALES[LOTUS_SET_COUNT][2] = {
    { SCALE_LYDIAN,     SCALE_DORIAN    }, // 0: PSYCH POP
    { SCALE_IONIAN,     SCALE_AEOLIAN   }, // 1: INDIE ROCK
    { SCALE_IONIAN,     SCALE_AEOLIAN   }, // 2: CLASSIC POP
    { SCALE_MAJ_BLUES,  SCALE_MIN_BLUES }, // 3: BLUES / R&B
    { SCALE_IONIAN,     SCALE_DORIAN    }, // 4: NEO-SOUL
    { SCALE_IONIAN,     SCALE_HARM_MIN  }, // 5: JAZZ BALLAD
    { SCALE_LYDIAN,     SCALE_AEOLIAN   }, // 6: SHOEGAZE
    { SCALE_MIXOLYDIAN, SCALE_DORIAN    }, // 7: FOLK
    { SCALE_LYDIAN,     SCALE_AEOLIAN   }, // 8: CINEMATIC
    { SCALE_IONIAN,     SCALE_DORIAN    }, // 9: CITY POP
    { SCALE_LYDIAN,     SCALE_HARM_MIN  }, // 10: BOSSA / MPB
    { SCALE_HIJAZ,      SCALE_PHRYGIAN  }  // 11: ANDALUSIAN
};

static inline int scale_id_for_set(int set_idx, int key_minor) {
    return LOTUS_SET_SCALES[mod12(set_idx)][key_minor ? 1 : 0];
}

// Compute a genre- & key-appropriate right-hand scale note (rh_idx 0..11).
// White keys (0,2,4,6,7,9,11) play the 7 ascending scale degrees; black keys play upper-octave tonic + extensions.
static inline int compute_scale_note(int set_idx, int key, int key_minor, int rh_idx, int oct_bias) {
    int sc_id = scale_id_for_set(set_idx, key_minor);
    const int* scale = LOTUS_SCALES[sc_id];
    int idx = clamp_i(rh_idx, 0, 11);
    int root_midi = tonic_root_midi(key, oct_bias);
    while (root_midi < 36) root_midi += 12;
    while (root_midi > 84) root_midi -= 12;

    static const int IS_WHITE[12]   = { 1, 0, 1, 0, 1, 0, 1, 1, 0, 1, 0, 1 };
    static const int WHITE_RANK[12] = { 0, 0, 1, 1, 2, 2, 3, 4, 4, 5, 5, 6 };
    static const int BLACK_RANK[12] = { 0, 0, 0, 1, 1, 2, 2, 2, 3, 3, 4, 4 };
    static const int UPPER_DEG[5]   = { 0, 1, 2, 4, 5 };

    int note = root_midi;
    if (IS_WHITE[idx]) {
        note = root_midi + scale[WHITE_RANK[idx]];
    } else {
        note = root_midi + 12 + scale[UPPER_DEG[BLACK_RANK[idx]]];
    }
    return clamp_i(note, 36, 108);
}

#endif
