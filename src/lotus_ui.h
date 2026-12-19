#ifndef LOTUS_UI_H
#define LOTUS_UI_H

#include "lotus_engine.h"

enum {
    LOTUS_SCREEN_W = 480,
    LOTUS_SCREEN_H = 224
};

#ifndef OP1F_COLOUR
#define OP1F_COLOUR(r, g, b) ((((unsigned)(r) & 0xF8u) << 8) | (((unsigned)(g) & 0xFCu) << 3) | (((unsigned)(b) & 0xF8u) >> 3))
#endif

// OP-1 Field Palette (minimal matte black + hardware encoder accents)
enum {
    COL_BG         = OP1F_COLOUR(0x00, 0x00, 0x00),
    COL_PANEL      = OP1F_COLOUR(0x10, 0x12, 0x15),
    COL_PANEL_ALT  = OP1F_COLOUR(0x1A, 0x1C, 0x20),
    COL_DIVIDER    = OP1F_COLOUR(0x28, 0x2B, 0x31),
    COL_WHITE      = OP1F_COLOUR(0xF5, 0xF6, 0xF8),
    COL_DIM        = OP1F_COLOUR(0x6C, 0x72, 0x7C),

    COL_BLUE       = OP1F_COLOUR(0x3C, 0x60, 0x87),
    COL_BLUE_HI    = OP1F_COLOUR(0x6E, 0xA8, 0xE5),

    COL_OCHRE      = OP1F_COLOUR(0x8A, 0x65, 0x3C),
    COL_OCHRE_HI   = OP1F_COLOUR(0xD9, 0x9E, 0x58),

    COL_GREY       = OP1F_COLOUR(0xA2, 0xA4, 0xA6),
    COL_GREY_HI    = OP1F_COLOUR(0xE0, 0xE2, 0xE5),
    COL_GREY_FILL  = OP1F_COLOUR(0x52, 0x56, 0x5E),

    COL_RED        = OP1F_COLOUR(0xE5, 0x28, 0x17),
    COL_RED_HI     = OP1F_COLOUR(0xFF, 0x56, 0x45),

    COL_PIVOT      = OP1F_COLOUR(0x9A, 0x66, 0xC4)
};

struct LotusPainter {
    void* ctx;
    void (*box)(void* ctx, int x, int y, int w, int h, unsigned colour);
    void (*line)(void* ctx, int x0, int y0, int x1, int y1, int width, unsigned colour);
    int (*text)(void* ctx, int x, int y, const char* str, unsigned colour, int scale);
};

static inline int ui_strlen(const char* s) {
    int n = 0;
    while (s && s[n] != '\0') ++n;
    return n;
}

static inline int ui_text_center_x(const char* s, int scale) {
    int len = ui_strlen(s);
    int w = (len > 0) ? ((6 * len - 1) * scale) : 0;
    int x = (LOTUS_SCREEN_W - w) >> 1;
    return x < 4 ? 4 : x;
}

static inline unsigned role_colour(int role) {
    switch (role) {
        case ROLE_HOME:    return COL_WHITE;
        case ROLE_ANCHOR:  return COL_BLUE_HI;
        case ROLE_BORROW:  return COL_OCHRE_HI;
        case ROLE_TENSION: return COL_RED_HI;
        case ROLE_PIVOT:   return COL_PIVOT;
        default:           return COL_GREY;
    }
}

static inline void draw_hairline_box(const LotusPainter& p, int x, int y, int w, int h, unsigned fill, unsigned border) {
    p.box(p.ctx, x, y, w, h, fill);
    p.box(p.ctx, x, y, w, 1, border);
    p.box(p.ctx, x, y + h - 1, w, 1, border);
    p.box(p.ctx, x, y, 1, h, border);
    p.box(p.ctx, x + w - 1, y, 1, h, border);
}

// Compact chord symbol (<= 5 chars) for scale-2 map tiles
static inline void format_compact_chord(const LotusResolvedChord& c, int key, char* out, int cap) {
    format_chord_name(c, key, out, cap);
    if (ui_strlen(out) <= 5) return;

    const char* const* names = use_sharps_for_key(key) ? LOTUS_SHARP_NAMES : LOTUS_NOTE_NAMES;
    int root_pc = mod12(key + c.root);
    char short_suf[10];
    int si = 0, di = 0;
    while (c.suffix[si] != '\0' && di < 8) {
        if (c.suffix[si] == 'm' && c.suffix[si + 1] == 'a' && c.suffix[si + 2] == 'j') {
            short_suf[di++] = 'M';
            si += 3;
        } else if (c.suffix[si] == 'd' && c.suffix[si + 1] == 'i' && c.suffix[si + 2] == 'm') {
            short_suf[di++] = 'o';
            si += 3;
        } else if (c.suffix[si] == 's' && c.suffix[si + 1] == 'u' && c.suffix[si + 2] == 's') {
            short_suf[di++] = 's';
            si += 3;
        } else if (c.suffix[si] == 'a' && c.suffix[si + 1] == 'd' && c.suffix[si + 2] == 'd') {
            short_suf[di++] = '+';
            si += 3;
        } else {
            short_suf[di++] = c.suffix[si++];
        }
    }
    short_suf[di] = '\0';

    int pos = 0;
    pos = str_append(out, pos, cap, names[root_pc]);
    pos = str_append(out, pos, cap, short_suf);
    int bass_pc = mod12(key + c.bass);
    if (bass_pc != root_pc && pos + 2 <= 5) {
        pos = str_append(out, pos, cap, "/");
        str_append(out, pos, cap, names[bass_pc]);
    }
    if (ui_strlen(out) > 5) out[5] = '\0';
}

// Single-row selector strip: [OFF or LIVE] [1] [2] [3] [4] [5] [6] [7] [8]
// Underlines the OP-1F's live active synth patch in Blue so routing is clear at a glance.
static inline void draw_patch_strip(const LotusPainter& p, int y, int selected_slot, int live_sound, unsigned accent_col, const char* zero_label) {
    int zero_sel = (selected_slot == 0);
    int is_live_zero = (zero_label && zero_label[0] == 'L');
    unsigned zfill = zero_sel ? (is_live_zero ? accent_col : COL_DIVIDER) : COL_PANEL;
    draw_hairline_box(p, 14, y, 56, 28, zfill, zero_sel ? COL_WHITE : COL_DIVIDER);
    int zw = ui_strlen(zero_label) * 12;
    p.text(p.ctx, 14 + ((56 - zw) >> 1), y + 7, zero_label, zero_sel ? COL_WHITE : COL_DIM, 2);

    char num_str[2];
    num_str[1] = '\0';
    for (int s = 1; s <= 8; ++s) {
        int bx = 78 + (s - 1) * 49;
        int sel = (selected_slot == s);
        int is_live = ((s - 1) == live_sound);
        draw_hairline_box(p, bx, y, 44, 28, sel ? accent_col : COL_PANEL, sel ? COL_WHITE : COL_DIVIDER);
        num_str[0] = (char)('0' + s);
        p.text(p.ctx, bx + 17, y + 7, num_str, sel ? COL_WHITE : COL_DIM, 2);
        if (is_live) {
            p.box(p.ctx, bx + 6, y + 31, 32, 3, COL_BLUE_HI);
        }
    }
}

// Geometric vector Lotus centerpiece with sounding note names at each petal tip
static inline void draw_lotus_blossom(const LotusPainter& p, const LotusVisualState& v) {
    const int cx = 240;
    const int base_y = 152;
    const char* const* names = use_sharps_for_key(v.key) ? LOTUS_SHARP_NAMES : LOTUS_NOTE_NAMES;

    // Minimalist horizon & bass sub-pulse
    p.box(p.ctx, 110, base_y + 8, 260, 1, COL_DIVIDER);
    if (v.bass_mode != BASS_OFF && v.bass_slot > 0) {
        unsigned bc = v.bass_active ? COL_RED_HI : COL_DIVIDER;
        int bw = v.bass_active ? 84 : 32;
        p.box(p.ctx, cx - (bw >> 1), base_y + 12, bw, 3, bc);
    }

    int spread_mag = clamp_i(abs_i(v.voicing), 0, 6);
    int spread_x = 42 + spread_mag * 6;
    static const int PETAL_ANGLE_X[5] = { -2, -1, 0, 1, 2 };
    static const int PETAL_BASE_TIP_Y[5] = { 102, 82, 66, 82, 102 };
    static const int PETAL_NOTE_MAP[5][5] = {
        { -1, -1,  0, -1, -1 }, // 1 note
        { -1,  0, -1,  1, -1 }, // 2 notes
        { -1,  0,  1,  2, -1 }, // 3 notes
        {  0,  1, -1,  2,  3 }, // 4 notes
        {  0,  1,  2,  3,  4 }  // 5+ notes
    };

    int n_active = clamp_i(v.active_count, 0, LOTUS_MAX_CHORD_VOICES);
    int map_row = (n_active >= 5) ? 4 : ((n_active > 0) ? (n_active - 1) : 0);

    for (int i = 0; i < 5; ++i) {
        int tip_x = cx + PETAL_ANGLE_X[i] * spread_x;
        int tip_y = clamp_i(PETAL_BASE_TIP_Y[i] - v.voicing * 2, 54, 116);
        int mid_x = (cx + tip_x) >> 1;
        int mid_y = (base_y + tip_y) >> 1;
        int bulge = 26 + (spread_mag << 1);

        int note_idx = (v.has_chord && n_active > 0) ? PETAL_NOTE_MAP[map_row][i] : -1;
        if (n_active > 5 && note_idx >= 0) {
            if (i == 2) note_idx = n_active >> 1;
            else if (i == 3) note_idx = n_active - 2;
            else if (i == 4) note_idx = n_active - 1;
        }
        int lit = (note_idx >= 0 && note_idx < v.active_count);
        int fresh = (lit && v.spark_age[note_idx] < 6);
        unsigned col = fresh ? COL_WHITE : (lit ? COL_GREY_HI : COL_DIVIDER);
        if (lit && i == 2) col = fresh ? COL_WHITE : role_colour(v.chord_role);

        int lx = mid_x - (bulge >> 1);
        int rx = mid_x + (bulge >> 1);
        p.line(p.ctx, cx, base_y, lx, mid_y, 2, col);
        p.line(p.ctx, lx, mid_y, tip_x, tip_y, 2, col);
        p.line(p.ctx, cx, base_y, rx, mid_y, 2, col);
        p.line(p.ctx, rx, mid_y, tip_x, tip_y, 2, col);

        if (lit) {
            p.box(p.ctx, tip_x - 3, tip_y - 3, 6, 6, fresh ? COL_WHITE : col);
            const char* n_str = names[mod12(v.active_pitches[note_idx])];
            int nw = ui_strlen(n_str) * 12;
            p.text(p.ctx, tip_x - (nw >> 1), tip_y - 20, n_str, fresh ? COL_WHITE : col, 2);
        }
    }
}

static inline void draw_main_minimal(const LotusPainter& p, const LotusVisualState& v) {
    const LotusHarmonicSet& set = LOTUS_SETS[v.set_idx];
    const char* const* names = use_sharps_for_key(v.key) ? LOTUS_SHARP_NAMES : LOTUS_NOTE_NAMES;

    // Top-left: Song Key (MAJ or MIN for any set) at scale 2 + Latch pip
    char key_buf[24];
    int kp = 0;
    kp = str_append(key_buf, kp, sizeof(key_buf), names[v.key]);
    str_append(key_buf, kp, sizeof(key_buf), v.key_minor ? " MIN" : " MAJ");
    p.box(p.ctx, 12, 11, 6, 14, COL_BLUE_HI);
    p.text(p.ctx, 24, 11, key_buf, COL_WHITE, 2);
    if (v.latch) {
        int lw = ui_strlen(key_buf) * 12;
        p.box(p.ctx, 30 + lw, 14, 8, 8, COL_BLUE_HI);
    }

    // Top-center: Master Keyboard Octave indicator at scale 2
    char oct_buf[12];
    int op = str_append(oct_buf, 0, sizeof(oct_buf), "OCT ");
    if (v.master_octave > 0) op = str_append(oct_buf, op, sizeof(oct_buf), "+");
    int_append(oct_buf, op, sizeof(oct_buf), v.master_octave);
    p.text(p.ctx, ui_text_center_x(oct_buf, 2), 11, oct_buf, (v.master_octave == 0) ? COL_DIM : COL_WHITE, 2);

    // Top-right: Harmonic Set Name at scale 2 (1.6 mm tall)
    int s_len = ui_strlen(set.name) * 12;
    int sx = 456 - s_len;
    p.text(p.ctx, sx, 11, set.name, COL_OCHRE_HI, 2);
    p.box(p.ctx, 462, 11, 6, 14, COL_OCHRE_HI);

    // Centerpiece: Living Lotus Blossom
    draw_lotus_blossom(p, v);

    // Bottom-left: Active Chord Name at scale 3 (2.4 mm) + Roman Tag at scale 2
    int cname_len = ui_strlen(v.chord_name);
    int c_scale = (cname_len <= 7) ? 3 : 2;
    int cy = (c_scale == 3) ? 186 : 192;
    unsigned rc = role_colour(v.chord_role);
    p.text(p.ctx, 12, cy, v.chord_name, v.has_chord ? COL_WHITE : COL_DIM, c_scale);

    int cw = cname_len * 6 * c_scale;
    int rx = 20 + cw;
    if (rx + ui_strlen(v.roman) * 12 <= 300) {
        p.text(p.ctx, rx, 192, v.roman, v.has_chord ? rc : COL_DIM, 2);
    }

    // Bottom-right: Playstyle at scale 2 + 6 voice pips (no slop on MAIN; slop lives in FEEL)
    const char* p_name = LOTUS_PERF_NAMES[v.perform];
    int pw = ui_strlen(p_name) * 12;
    p.text(p.ctx, 466 - pw, 180, p_name, COL_RED_HI, 2);

    for (int i = 0; i < 6; ++i) {
        p.box(p.ctx, 366 + i * 10, 202, 7, 6, (i < v.active_voice_count) ? COL_GREY_HI : COL_DIVIDER);
    }
    p.box(p.ctx, 434, 202, 6, 6, COL_BLUE_HI);
    p.box(p.ctx, 443, 202, 6, 6, COL_OCHRE_HI);
    p.box(p.ctx, 452, 202, 6, 6, COL_GREY_HI);
    p.box(p.ctx, 461, 202, 6, 6, COL_RED_HI);
}

// ---------------- Transient Focus Overlays (scale >= 2 for instant hardware legibility) ----------------

static inline void format_key_24_label(int idx24, char* out, int cap) {
    while (idx24 < 0) idx24 += 24;
    while (idx24 >= 24) idx24 -= 24;
    int k = idx24 >> 1;
    int min = idx24 & 1;
    const char* const* names = use_sharps_for_key(k) ? LOTUS_SHARP_NAMES : LOTUS_NOTE_NAMES;
    int pos = 0;
    pos = str_append(out, pos, cap, names[k]);
    str_append(out, pos, cap, min ? " MIN" : " MAJ");
}

static inline void draw_focus_overlay(const LotusPainter& p, const LotusVisualState& v) {
    const LotusHarmonicSet& set = LOTUS_SETS[v.set_idx];
    const char* const* names = use_sharps_for_key(v.key) ? LOTUS_SHARP_NAMES : LOTUS_NOTE_NAMES;
    char buf[40];
    char buf2[24];
    int pos = 0;

    if (v.focus_kind == FOCUS_KEY) {
        p.box(p.ctx, 160, 10, 160, 3, COL_BLUE_HI);
        p.text(p.ctx, ui_text_center_x("SONG KEY", 2), 18, "SONG KEY", COL_BLUE_HI, 2);

        int idx24 = (v.key << 1) | (v.key_minor ? 1 : 0);
        format_key_24_label(idx24, buf, sizeof(buf));
        p.text(p.ctx, ui_text_center_x(buf, 4), 46, buf, COL_WHITE, 4);

        // Neighboring 24-key preview: prev [ ACTIVE ] next
        format_key_24_label(idx24 - 1, buf, sizeof(buf));
        format_key_24_label(idx24 + 1, buf2, sizeof(buf2));
        p.text(p.ctx, 64, 98, buf, COL_DIM, 2);
        p.box(p.ctx, 174, 92, 132, 26, COL_BLUE);
        format_key_24_label(idx24, buf, sizeof(buf));
        p.text(p.ctx, ui_text_center_x(buf, 2), 98, buf, COL_WHITE, 2);
        p.text(p.ctx, 336, 98, buf2, COL_DIM, 2);

        // 12-pip chromatic bar + MAJ/MIN mode pills
        for (int k = 0; k < 12; ++k) {
            p.box(p.ctx, 120 + k * 20, 130, 14, 5, (k == v.key) ? COL_BLUE_HI : COL_DIVIDER);
        }
        draw_hairline_box(p, 168, 146, 66, 26, !v.key_minor ? COL_BLUE : COL_PANEL, !v.key_minor ? COL_WHITE : COL_DIVIDER);
        p.text(p.ctx, 184, 152, "MAJ", !v.key_minor ? COL_WHITE : COL_DIM, 2);
        draw_hairline_box(p, 246, 146, 66, 26, v.key_minor ? COL_BLUE : COL_PANEL, v.key_minor ? COL_WHITE : COL_DIVIDER);
        p.text(p.ctx, 262, 152, "MIN", v.key_minor ? COL_WHITE : COL_DIM, 2);

        pos = 0;
        pos = str_append(buf, pos, sizeof(buf), v.latch ? "LATCH ON" : "LATCH OFF");
        p.text(p.ctx, ui_text_center_x(buf, 2), 192, buf, COL_BLUE_HI, 2);
        return;
    }

    if (v.focus_kind == FOCUS_SET) {
        p.box(p.ctx, 160, 10, 160, 3, COL_OCHRE_HI);
        pos = 0;
        pos = str_append(buf, pos, sizeof(buf), "SET ");
        int snum = v.set_idx + 1;
        if (snum < 10) pos = str_append(buf, pos, sizeof(buf), "0");
        pos = int_append(buf, pos, sizeof(buf), snum);
        str_append(buf, pos, sizeof(buf), "/12");
        p.text(p.ctx, ui_text_center_x(buf, 2), 20, buf, COL_OCHRE_HI, 2);

        int name_scale = (ui_strlen(set.name) <= 11) ? 4 : 3;
        int ny = (name_scale == 4) ? 48 : 52;
        p.text(p.ctx, ui_text_center_x(set.name, name_scale), ny, set.name, COL_WHITE, name_scale);

        // 12 crisp set-index pips
        for (int i = 0; i < LOTUS_SET_COUNT; ++i) {
            p.box(p.ctx, 120 + i * 20, 92, 14, 6, (i == v.set_idx) ? COL_OCHRE_HI : COL_DIVIDER);
        }

        // Spacious 4-signature-chord preview resolved for current Key Mode (MAJ or MIN)
        static const int SIG_KEYS[4] = { 7, 0, 2, 3 };
        char cname[16];
        LotusResolvedChord rc;
        for (int i = 0; i < 4; ++i) {
            int cx = 18 + i * 114;
            resolve_chord(set, SIG_KEYS[i], v.key_minor, rc);
            format_compact_chord(rc, v.key, cname, sizeof(cname));
            p.box(p.ctx, cx, 114, 102, 3, role_colour(rc.role));
            p.text(p.ctx, cx, 124, cname, COL_WHITE, 2);
            p.text(p.ctx, cx, 146, rc.roman, role_colour(rc.role), 2);
        }

        pos = 0;
        pos = str_append(buf, pos, sizeof(buf), "KEY:");
        pos = str_append(buf, pos, sizeof(buf), names[v.key]);
        pos = str_append(buf, pos, sizeof(buf), v.key_minor ? " MIN  " : " MAJ  ");
        if (v.rh_mode == RH_SCALE) {
            pos = str_append(buf, pos, sizeof(buf), "SCL:");
            str_append(buf, pos, sizeof(buf), LOTUS_SCALE_NAMES[scale_id_for_set(v.set_idx, v.key_minor)]);
        } else {
            pos = str_append(buf, pos, sizeof(buf), "RH:");
            str_append(buf, pos, sizeof(buf), LOTUS_RH_NAMES[v.rh_mode]);
        }
        p.text(p.ctx, ui_text_center_x(buf, 2), 188, buf, COL_OCHRE_HI, 2);
        return;
    }

    if (v.focus_kind == FOCUS_VOICING) {
        // Orchid-style Voicing Dial UI: 4-octave piano keyboard showing exact chord inversions
        p.box(p.ctx, 160, 10, 160, 3, COL_GREY_HI);
        p.text(p.ctx, 18, 22, "VOICING", COL_GREY_HI, 2);

        pos = 0;
        if (v.voicing == 0) {
            str_append(buf, pos, sizeof(buf), "ROOT");
        } else {
            if (v.voicing > 0) pos = str_append(buf, pos, sizeof(buf), "+");
            int_append(buf, pos, sizeof(buf), v.voicing);
        }
        p.text(p.ctx, ui_text_center_x(buf, 3), 20, buf, COL_WHITE, 3);

        int cw = ui_strlen(v.chord_name) * 12;
        p.text(p.ctx, 462 - cw, 22, v.chord_name, COL_GREY_HI, 2);

        // Adaptive 4-octave window (default C2=36..B5=83; shifts by 12 if oct_bias pushes out of bounds)
        int min_p = 127, max_p = 0;
        int pcount = clamp_i(v.preview_count, 0, LOTUS_MAX_CHORD_VOICES);
        for (int i = 0; i < pcount; ++i) {
            int n = v.preview_pitches[i];
            if (n < min_p) min_p = n;
            if (n > max_p) max_p = n;
        }
        int win_base = 36; // C2
        if (pcount > 0) {
            while (max_p > win_base + 47 && win_base < 60) win_base += 12;
            while (min_p < win_base && win_base > 12) win_base -= 12;
        }

        static const int WHITE_IN_OCT[12] = { 0, 0, 1, 1, 2, 3, 3, 4, 4, 5, 5, 6 };
        static const int IS_BLACK_PC[12]  = { 0, 1, 0, 1, 0, 0, 1, 0, 1, 0, 1, 0 };

        // Determine chord span bracket across visible keys
        int span_lo = 999, span_hi = -1;
        int lowest_p = (pcount > 0) ? v.preview_pitches[0] : -1;
        for (int i = 0; i < pcount; ++i) {
            int n = v.preview_pitches[i];
            if (n >= win_base && n <= win_base + 47) {
                int oct = div12_floor(n - win_base);
                int pc = mod12(n);
                int widx = oct * 7 + WHITE_IN_OCT[pc];
                int kx = 30 + widx * 15 + (IS_BLACK_PC[pc] ? 14 : 7);
                if (kx < span_lo) span_lo = kx;
                if (kx > span_hi) span_hi = kx;
            }
        }
        if (span_hi >= span_lo) {
            p.box(p.ctx, span_lo - 4, 56, (span_hi - span_lo) + 8, 3, COL_GREY_HI);
        }

        int bass_p = (v.bass_mode != BASS_OFF && v.bass_slot > 0 && v.bass_active && v.bass_pitch > 0)
            ? v.bass_pitch : -1;

        // Pass 1: 28 white keys (x=30..450, y=66..136)
        for (int n = win_base; n < win_base + 48; ++n) {
            int pc = mod12(n);
            if (IS_BLACK_PC[pc]) continue;
            int oct = div12_floor(n - win_base);
            int widx = oct * 7 + WHITE_IN_OCT[pc];
            int kx = 30 + widx * 15;
            int is_chord = 0;
            for (int i = 0; i < pcount; ++i) {
                if (v.preview_pitches[i] == n) { is_chord = 1; break; }
            }
            int is_bass = (n == bass_p);
            unsigned kcol = COL_PANEL_ALT;
            if (is_chord) kcol = (n == lowest_p) ? COL_WHITE : COL_GREY_HI;
            else if (is_bass) kcol = COL_RED_HI;
            p.box(p.ctx, kx, 66, 14, 70, kcol);
        }

        // Pass 2: 20 black keys overlaid cleanly
        for (int n = win_base; n < win_base + 48; ++n) {
            int pc = mod12(n);
            if (!IS_BLACK_PC[pc]) continue;
            int oct = div12_floor(n - win_base);
            int widx = oct * 7 + WHITE_IN_OCT[pc];
            int bx = 30 + widx * 15 + 10;
            int is_chord = 0;
            for (int i = 0; i < pcount; ++i) {
                if (v.preview_pitches[i] == n) { is_chord = 1; break; }
            }
            int is_bass = (n == bass_p);
            unsigned fill = COL_BG;
            unsigned border = COL_DIVIDER;
            if (is_chord) {
                fill = (n == lowest_p) ? COL_WHITE : COL_GREY_HI;
                border = COL_WHITE;
            } else if (is_bass) {
                fill = COL_RED_HI;
                border = COL_WHITE;
            }
            draw_hairline_box(p, bx, 66, 9, 42, fill, border);
        }

        // Centered live note list (fit up to 8 chord notes cleanly)
        pos = 0;
        buf[0] = '\0';
        const char* sep = (pcount <= 5) ? "  " : " ";
        int show_cap = (pcount <= 7) ? pcount : 7;
        for (int i = 0; i < show_cap; ++i) {
            if (i > 0) pos = str_append(buf, pos, sizeof(buf), sep);
            int np = v.preview_pitches[i];
            pos = str_append(buf, pos, sizeof(buf), names[mod12(np)]);
            pos = int_append(buf, pos, sizeof(buf), div12_floor(np) - 1);
        }
        p.text(p.ctx, ui_text_center_x(buf, 2), 152, buf, COL_WHITE, 2);

        pos = 0;
        pos = str_append(buf, pos, sizeof(buf), "NOTES:");
        if (v.chord_notes <= 0) {
            pos = str_append(buf, pos, sizeof(buf), "SET");
        } else {
            pos = int_append(buf, pos, sizeof(buf), clamp_i(v.chord_notes, LOTUS_CHORD_NOTES_MIN, LOTUS_CHORD_NOTES_MAX));
        }
        pos = str_append(buf, pos, sizeof(buf), "   ");
        str_append(buf, pos, sizeof(buf), v.smart_lead ? "AUTO LEAD" : "DIAL MODE");
        p.text(p.ctx, ui_text_center_x(buf, 2), 192, buf, COL_GREY_HI, 2);
        return;
    }

    if (v.focus_kind == FOCUS_PERFORM) {
        p.box(p.ctx, 160, 10, 160, 3, COL_RED_HI);
        p.text(p.ctx, ui_text_center_x("PLAYSTYLE", 2), 20, "PLAYSTYLE", COL_RED_HI, 2);
        const char* pname = LOTUS_PERF_NAMES[v.perform];
        p.text(p.ctx, ui_text_center_x(pname, 4), 48, pname, COL_WHITE, 4);

        int r_idx = clamp_i(v.rate_idx, 0, RATE_COUNT - 1);
        int is_arp = (v.perform == PERF_ARP_UP || v.perform == PERF_ARP_DN || v.perform == PERF_ARP_UD);
        int is_ud = (v.perform == PERF_STRUM_UD || v.perform == PERF_HARP_UD || v.perform == PERF_ARP_UD);
        int gap_px = 12 + r_idx * 7; // 12..54 px
        int n_dots = is_ud ? 7 : 5;
        int total_w = (n_dots - 1) * gap_px;
        int x0 = (LOTUS_SCREEN_W - total_w) >> 1;
        p.box(p.ctx, x0, 130, total_w, 2, COL_DIVIDER);
        for (int i = 0; i < n_dots; ++i) {
            int dx = x0 + i * gap_px;
            int dy = 130;
            if (is_ud) {
                int peak = (i <= 3) ? i : (6 - i);
                dy = 144 - peak * 11;
            } else if (v.perform == PERF_STRUM_UP || v.perform == PERF_HARP_DN || v.perform == PERF_ARP_DN) {
                dy = 108 + i * 9;
            } else if (v.perform != PERF_BLOCK && v.perform != PERF_PULSE) {
                dy = 144 - i * 9;
            }
            p.box(p.ctx, dx - 5, dy - 5, 10, 10, (i == 0) ? COL_WHITE : COL_RED_HI);
        }

        pos = 0;
        if (is_arp || v.perform == PERF_PULSE) {
            pos = str_append(buf, pos, sizeof(buf), "RATE ");
            str_append(buf, pos, sizeof(buf), LOTUS_RATE_LABELS[r_idx]);
        } else {
            pos = str_append(buf, pos, sizeof(buf), "GAP ");
            str_append(buf, pos, sizeof(buf), LOTUS_GAP_LABELS[r_idx]);
        }
        p.text(p.ctx, ui_text_center_x(buf, 2), 186, buf, COL_RED_HI, 2);
        return;
    }

    if (v.focus_kind == FOCUS_LEAD) {
        p.box(p.ctx, 160, 10, 160, 3, COL_GREY_HI);
        p.text(p.ctx, ui_text_center_x("RH SOUND", 2), 18, "RH SOUND", COL_GREY_HI, 2);

        pos = 0;
        if (v.lead_slot == 0) {
            pos = str_append(buf, pos, sizeof(buf), "LIVE  ");
        } else {
            pos = str_append(buf, pos, sizeof(buf), "P");
            pos = int_append(buf, pos, sizeof(buf), v.lead_slot);
            pos = str_append(buf, pos, sizeof(buf), "  ");
        }
        if (v.rh_mode == RH_SCALE) {
            str_append(buf, pos, sizeof(buf), LOTUS_SCALE_NAMES[scale_id_for_set(v.set_idx, v.key_minor)]);
        } else {
            str_append(buf, pos, sizeof(buf), LOTUS_RH_NAMES[v.rh_mode]);
        }
        p.text(p.ctx, ui_text_center_x(buf, 3), 46, buf, COL_WHITE, 3);

        draw_patch_strip(p, 98, v.lead_slot, v.live_sound, COL_GREY_FILL, "LIVE");

        for (int i = 0; i < RH_COUNT; ++i) {
            int ox = 24 + i * 148;
            int sel = (v.rh_mode == i);
            draw_hairline_box(p, ox, 168, 136, 28, sel ? COL_GREY_FILL : COL_PANEL, sel ? COL_WHITE : COL_DIVIDER);
            int tw = ui_strlen(LOTUS_RH_NAMES[i]) * 12;
            p.text(p.ctx, ox + ((136 - tw) >> 1), 174, LOTUS_RH_NAMES[i], sel ? COL_WHITE : COL_DIM, 2);
        }
        return;
    }

    // FOCUS_BASS (Bass Menu)
    p.box(p.ctx, 160, 10, 160, 3, COL_RED_HI);
    p.text(p.ctx, ui_text_center_x("BASS MENU", 2), 18, "BASS MENU", COL_RED_HI, 2);

    pos = 0;
    if (v.bass_mode == BASS_OFF) {
        str_append(buf, pos, sizeof(buf), "BASS OFF");
    } else {
        pos = str_append(buf, pos, sizeof(buf), "P");
        pos = int_append(buf, pos, sizeof(buf), v.bass_slot);
        pos = str_append(buf, pos, sizeof(buf), " ");
        str_append(buf, pos, sizeof(buf), LOTUS_BASS_NAMES[v.bass_mode]);
    }
    p.text(p.ctx, ui_text_center_x(buf, 3), 46, buf, COL_WHITE, 3);

    draw_patch_strip(p, 98, (v.bass_mode == BASS_OFF) ? 0 : v.bass_slot, v.live_sound, COL_RED, "OFF");

    static const char* const BASS_OPTS[4] = { "SLASH", "ROOT", "R+5", "SOLO" };
    for (int i = 0; i < 4; ++i) {
        int ox = 24 + i * 110;
        int sel = (v.bass_mode == (i + 1));
        draw_hairline_box(p, ox, 168, 102, 28, sel ? COL_RED : COL_PANEL, sel ? COL_WHITE : COL_DIVIDER);
        int tw = ui_strlen(BASS_OPTS[i]) * 12;
        p.text(p.ctx, ox + ((102 - tw) >> 1), 174, BASS_OPTS[i], sel ? COL_WHITE : COL_DIM, 2);
    }
}

// ---------------- Pinned Utility Tabs (scale >= 2 legibility) ----------------

static inline void draw_tab_footer(const LotusPainter& p, int active_tab) {
    static const char* const LABELS[4] = { "1:MAIN", "2:MAP", "3:FEEL", "4:INST" };
    static const int XS[4] = { 66, 162, 246, 342 };
    for (int i = 0; i < 4; ++i) {
        int active = (i == active_tab);
        p.text(p.ctx, XS[i], 204, LABELS[i], active ? COL_WHITE : COL_DIM, 2);
        if (active) {
            int w = ui_strlen(LABELS[i]) * 12;
            p.box(p.ctx, XS[i], 220, w, 2, COL_WHITE);
        }
    }
}

static inline void draw_tab_map(const LotusPainter& p, const LotusVisualState& v) {
    const LotusHarmonicSet& set = LOTUS_SETS[v.set_idx];
    const char* const* names = use_sharps_for_key(v.key) ? LOTUS_SHARP_NAMES : LOTUS_NOTE_NAMES;
    int bank_offset = (v.last_bank && v.rh_mode == RH_BANK_B) ? 12 : 0;

    // Header matched 1:1 to Encoders: Blue=Key, Ochre=Set/Bank, Grey=Voicing, Red=Perform
    char buf[24];
    int pos = 0;
    pos = str_append(buf, pos, sizeof(buf), names[v.key]);
    str_append(buf, pos, sizeof(buf), v.key_minor ? "m" : " ");
    p.text(p.ctx, 10, 6, buf, COL_BLUE_HI, 2);

    p.text(p.ctx, 64, 6, set.name, COL_OCHRE_HI, 2);

    pos = 0;
    pos = str_append(buf, pos, sizeof(buf), "V");
    if (v.voicing > 0) pos = str_append(buf, pos, sizeof(buf), "+");
    int_append(buf, pos, sizeof(buf), v.voicing);
    p.text(p.ctx, 224, 6, buf, COL_GREY_HI, 2);

    p.text(p.ctx, 274, 6, bank_offset ? "B:B" : "B:A", COL_OCHRE_HI, 2);

    const char* pname = LOTUS_PERF_NAMES[v.perform];
    int pw = ui_strlen(pname) * 12;
    p.text(p.ctx, 470 - pw, 6, pname, COL_RED_HI, 2);
    p.box(p.ctx, 10, 24, 460, 1, COL_DIVIDER);

    static const int IS_BLACK[12] = { 0, 1, 0, 1, 0, 1, 0, 0, 1, 0, 1, 0 };
    static const int WHITE_POS[12] = { 0, 0, 1, 1, 2, 2, 3, 4, 4, 5, 5, 6 };

    char cname[24];
    LotusResolvedChord rc;

    // Row 1: 5 Black Keys (Borrowed / Color Pivots) at scale 2
    for (int k = 0; k < 12; ++k) {
        if (!IS_BLACK[k]) continue;
        int slot = WHITE_POS[k];
        int x = 42 + slot * 66;
        int idx = bank_offset + k;
        resolve_chord(set, idx, v.key_minor, rc);
        int lit = (v.has_chord && v.last_chord_idx == idx) || ((v.held_key_mask & (1u << idx)) != 0);
        unsigned role_c = role_colour(rc.role);
        draw_hairline_box(p, x, 32, 64, 72, lit ? COL_OCHRE : COL_PANEL, lit ? COL_WHITE : COL_DIVIDER);
        p.box(p.ctx, x, 32, 64, 3, role_c);
        p.text(p.ctx, x + 4, 40, LOTUS_KEY_LABELS[k], lit ? COL_WHITE : COL_DIM, 2);
        format_compact_chord(rc, v.key, cname, sizeof(cname));
        p.text(p.ctx, x + 3, 62, cname, COL_WHITE, 2);
        p.text(p.ctx, x + 4, 84, rc.roman, role_c, 1);
    }

    // Row 2: 7 White Keys (Core Harmonic Anchors) at scale 2
    for (int k = 0; k < 12; ++k) {
        if (IS_BLACK[k]) continue;
        int slot = WHITE_POS[k];
        int x = 10 + slot * 66;
        int idx = bank_offset + k;
        resolve_chord(set, idx, v.key_minor, rc);
        int lit = (v.has_chord && v.last_chord_idx == idx) || ((v.held_key_mask & (1u << idx)) != 0);
        unsigned role_c = role_colour(rc.role);
        draw_hairline_box(p, x, 114, 64, 80, lit ? COL_BLUE : COL_PANEL, lit ? COL_WHITE : COL_DIVIDER);
        p.box(p.ctx, x, 114, 64, 3, role_c);
        p.text(p.ctx, x + 4, 122, LOTUS_KEY_LABELS[k], lit ? COL_WHITE : COL_DIM, 2);
        format_compact_chord(rc, v.key, cname, sizeof(cname));
        p.text(p.ctx, x + 3, 146, cname, COL_WHITE, 2);
        p.text(p.ctx, x + 4, 170, rc.roman, role_c, 1);
    }

    draw_tab_footer(p, TAB_MAP);
}

static inline void draw_tab_feel(const LotusPainter& p, const LotusVisualState& v) {
    // T3 FEEL: Enc1=Playstyle (BLUE), Enc2=Gap/Rate (OCHRE), Enc3=Slop (GREY), Enc4=Latch (RED)
    p.text(p.ctx, 12, 8, "FEEL", COL_WHITE, 2);
    int pw = ui_strlen(LOTUS_PERF_NAMES[v.perform]) * 12;
    p.text(p.ctx, 466 - pw, 8, LOTUS_PERF_NAMES[v.perform], COL_BLUE_HI, 2);
    p.box(p.ctx, 12, 28, 456, 1, COL_DIVIDER);

    int rows = v.active_count > 0 ? v.active_count : 4;
    if (rows > 6) rows = 6;
    int is_arp = (v.perform == PERF_ARP_UP || v.perform == PERF_ARP_DN || v.perform == PERF_ARP_UD);
    int is_ud = (v.perform == PERF_STRUM_UD || v.perform == PERF_HARP_UD || v.perform == PERF_ARP_UD);
    int r_idx = clamp_i(v.rate_idx, 0, RATE_COUNT - 1);
    int step_px = 8 + (r_idx << 2);
    int ud_step_px = 6 + (r_idx << 1);

    for (int i = 0; i < rows; ++i) {
        int ry = 46 + i * 24;
        p.box(p.ctx, 14, ry + 5, 256, 1, COL_DIVIDER);
        int start_x = 18;
        if (v.perform == PERF_STRUM_DN || v.perform == PERF_STRUM_ALT || v.perform == PERF_HARP_UP || v.perform == PERF_ARP_UP) {
            start_x += i * step_px;
        } else if (v.perform == PERF_STRUM_UP || v.perform == PERF_HARP_DN || v.perform == PERF_ARP_DN) {
            start_x += (rows - 1 - i) * step_px;
        } else if (is_ud) {
            start_x += i * ud_step_px;
        }

        if (start_x > 258) start_x = 258;
        int bar_w = (is_arp || v.perform == PERF_PULSE) ? 26 : (is_ud ? 30 : 66);
        if (start_x + bar_w > 270) bar_w = 270 - start_x;
        unsigned col = (v.spark_age[i] < 6) ? COL_WHITE : COL_BLUE_HI;
        p.box(p.ctx, start_x, ry, bar_w, 10, col);
        if (is_ud && i < rows - 1) {
            int ret_x = 18 + ((rows * 2 - 2 - i) * ud_step_px);
            int ret_w = is_arp ? 26 : 30;
            if (ret_x < 266) {
                if (ret_x + ret_w > 270) ret_w = 270 - ret_x;
                p.box(p.ctx, ret_x, ry, ret_w, 10, col);
            }
        }
        if (v.slop > 0) {
            int jw = (v.slop >> 3) + 2;
            p.box(p.ctx, start_x - 2, ry + 3, jw, 4, COL_GREY_HI);
        }
    }

    p.box(p.ctx, 286, 38, 1, 152, COL_DIVIDER);
    char buf[24];
    int pos = 0;
    if (is_arp || v.perform == PERF_PULSE) {
        pos = str_append(buf, pos, sizeof(buf), "RATE ");
        str_append(buf, pos, sizeof(buf), LOTUS_RATE_LABELS[r_idx]);
    } else {
        pos = str_append(buf, pos, sizeof(buf), "GAP ");
        str_append(buf, pos, sizeof(buf), LOTUS_GAP_LABELS[r_idx]);
    }
    p.text(p.ctx, 300, 40, buf, COL_OCHRE_HI, 2);

    pos = 0;
    if (v.slop == 0) {
        str_append(buf, pos, sizeof(buf), "TIGHT");
        p.text(p.ctx, 300, 68, buf, COL_GREY_HI, 2);
    } else {
        pos = str_append(buf, pos, sizeof(buf), "SLOP ");
        pos = int_append(buf, pos, sizeof(buf), v.slop);
        str_append(buf, pos, sizeof(buf), "%");
        p.text(p.ctx, 300, 68, buf, COL_GREY_HI, 2);
    }

    p.box(p.ctx, 300, 90, 160, 8, COL_PANEL_ALT);
    int fill_w = (v.slop * 160) >> 7;
    if (v.slop >= 95) fill_w = 160;
    p.box(p.ctx, 300, 90, fill_w, 8, COL_GREY_HI);

    const char* lstr = v.latch ? "LATCH ON" : "LATCH OFF";
    draw_hairline_box(p, 300, 108, 160, 24, v.latch ? COL_RED : COL_PANEL, v.latch ? COL_WHITE : COL_RED);
    int lw = ui_strlen(lstr) * 12;
    p.text(p.ctx, 300 + ((160 - lw) >> 1), 113, lstr, v.latch ? COL_WHITE : COL_RED_HI, 2);

    int bpm = 0;
    int t = (int)v.tempo_x100;
    while (t >= 100) { t -= 100; ++bpm; }
    pos = 0;
    pos = str_append(buf, pos, sizeof(buf), "BPM ");
    int_append(buf, pos, sizeof(buf), bpm);
    p.text(p.ctx, 300, 144, buf, COL_WHITE, 2);

    const char* clk_str = (v.clock_source == 1) ? "CLK TAPE" : ((v.clock_source == 2) ? "CLK MIDI" : "CLK INT");
    p.text(p.ctx, 300, 170, clk_str, COL_DIM, 2);

    draw_tab_footer(p, TAB_FEEL);
}

static inline void draw_tab_bass(const LotusPainter& p, const LotusVisualState& v) {
    char buf[32];
    int pos = 0;

    p.text(p.ctx, 14, 6, "INST", COL_WHITE, 2);
    pos = 0;
    pos = str_append(buf, pos, sizeof(buf), "CHORD:P");
    int_append(buf, pos, sizeof(buf), v.live_sound + 1);
    p.text(p.ctx, 148, 6, buf, COL_BLUE_HI, 2);

    pos = 0;
    pos = str_append(buf, pos, sizeof(buf), "VOI ");
    if (v.voicing == 0) str_append(buf, pos, sizeof(buf), "0");
    else {
        if (v.voicing > 0) pos = str_append(buf, pos, sizeof(buf), "+");
        pos = int_append(buf, pos, sizeof(buf), v.voicing);
    }
    str_append(buf, pos, sizeof(buf), v.smart_lead ? " AUTO" : " DIAL");
    int vw = ui_strlen(buf) * 12;
    p.text(p.ctx, 466 - vw, 6, buf, COL_RED_HI, 2);
    p.box(p.ctx, 14, 24, 452, 1, COL_DIVIDER);

    // Row 1 (Enc 1 Blue): Chord Notes (SET, 3..8)
    p.text(p.ctx, 14, 34, "NOTES", COL_BLUE_HI, 2);
    int set_sel = (v.chord_notes <= 0);
    draw_hairline_box(p, 84, 29, 52, 24, set_sel ? COL_BLUE : COL_PANEL, set_sel ? COL_WHITE : COL_DIVIDER);
    p.text(p.ctx, 92, 34, "SET", set_sel ? COL_WHITE : COL_DIM, 2);
    char nstr[2];
    nstr[1] = '\0';
    for (int n = LOTUS_CHORD_NOTES_MIN; n <= LOTUS_CHORD_NOTES_MAX; ++n) {
        int bx = 144 + (n - LOTUS_CHORD_NOTES_MIN) * 54;
        int sel = (v.chord_notes == n);
        draw_hairline_box(p, bx, 29, 48, 24, sel ? COL_BLUE : COL_PANEL, sel ? COL_WHITE : COL_DIVIDER);
        nstr[0] = (char)('0' + n);
        p.text(p.ctx, bx + 18, 34, nstr, sel ? COL_WHITE : COL_DIM, 2);
    }

    // Row 2 (Enc 2 Ochre): Bass mode (turn) + Bass patch 1..8 (click)
    pos = 0;
    pos = str_append(buf, pos, sizeof(buf), "BASS ");
    str_append(buf, pos, sizeof(buf), LOTUS_BASS_NAMES[v.bass_mode]);
    p.text(p.ctx, 14, 62, buf, (v.bass_mode != BASS_OFF) ? COL_OCHRE_HI : COL_DIM, 2);

    pos = 0;
    if (v.bass_active && v.bass_pitch > 0) {
        pos = str_append(buf, pos, sizeof(buf), LOTUS_NOTE_NAMES[mod12(v.bass_pitch)]);
        pos = int_append(buf, pos, sizeof(buf), div12_floor(v.bass_pitch) - 1);
        pos = str_append(buf, pos, sizeof(buf), " P");
    } else {
        pos = str_append(buf, pos, sizeof(buf), "P");
    }
    int_append(buf, pos, sizeof(buf), v.bass_slot);
    int brw = ui_strlen(buf) * 12;
    p.text(p.ctx, 466 - brw, 62, buf, (v.bass_mode != BASS_OFF) ? COL_OCHRE_HI : COL_GREY, 2);
    draw_patch_strip(p, 85, (v.bass_mode == BASS_OFF) ? 0 : v.bass_slot, v.live_sound, COL_OCHRE, "OFF");

    // Row 3 (Enc 3 Grey): Right-Hand Sound (turn: LIVE / P1..P8) + RH Mode (click: 24-CHORD / MELODY / SCALE)
    pos = 0;
    pos = str_append(buf, pos, sizeof(buf), "RH ");
    if (v.rh_mode == RH_SCALE) {
        str_append(buf, pos, sizeof(buf), LOTUS_SCALE_NAMES[scale_id_for_set(v.set_idx, v.key_minor)]);
    } else {
        str_append(buf, pos, sizeof(buf), LOTUS_RH_NAMES[v.rh_mode]);
    }
    p.text(p.ctx, 14, 126, buf, COL_GREY_HI, 2);

    pos = 0;
    if (v.lead_slot == 0) {
        str_append(buf, pos, sizeof(buf), "LIVE");
    } else {
        pos = str_append(buf, pos, sizeof(buf), "P");
        int_append(buf, pos, sizeof(buf), v.lead_slot);
    }
    int lrw = ui_strlen(buf) * 12;
    p.text(p.ctx, 466 - lrw, 126, buf, COL_GREY_HI, 2);
    draw_patch_strip(p, 149, v.lead_slot, v.live_sound, COL_GREY_FILL, "LIVE");

    draw_tab_footer(p, TAB_INST);
}

static inline void render_lotus_ui(const LotusPainter& p, const LotusVisualState& v) {
    p.box(p.ctx, 0, 0, LOTUS_SCREEN_W, LOTUS_SCREEN_H, COL_BG);
    if (v.active_tab == TAB_MAP) {
        draw_tab_map(p, v);
    } else if (v.active_tab == TAB_FEEL) {
        draw_tab_feel(p, v);
    } else if (v.active_tab == TAB_BASS) {
        draw_tab_bass(p, v);
    } else if (v.active_menu == MENU_LEAD) {
        LotusVisualState mv = v;
        mv.focus_kind = FOCUS_LEAD;
        draw_focus_overlay(p, mv);
    } else if (v.active_menu == MENU_BASS) {
        LotusVisualState mv = v;
        mv.focus_kind = FOCUS_BASS;
        draw_focus_overlay(p, mv);
    } else if (v.focus_kind != FOCUS_NONE) {
        draw_focus_overlay(p, v);
    } else {
        draw_main_minimal(p, v);
    }
}

#endif
