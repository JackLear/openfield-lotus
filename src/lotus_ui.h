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

static inline int ui_card_center_x(int card_x, int card_w, const char* s, int scale) {
    int len = ui_strlen(s);
    int w = (len > 0) ? ((6 * len - 1) * scale) : 0;
    return card_x + ((card_w - w) >> 1);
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
    if (v.alt_engine == ALT_BASS || v.alt_engine == ALT_BOTH) {
        unsigned bc = v.bass_active ? COL_RED_HI : COL_DIVIDER;
        int bw = v.bass_active ? 84 : 32;
        p.box(p.ctx, cx - (bw >> 1), base_y + 12, bw, 3, bc);
    }

    static const int VOI_SPREAD_X[VOI_COUNT] = { 42, 46, 50, 58, 64, 52 };
    static const int VOI_Y_OFF[VOI_COUNT]    = {  0, -3, -6,  2, -4, -10 };
    static const int VOI_BULGE[VOI_COUNT]    = { 26, 28, 30, 32, 34, 28 };
    int v_idx = clamp_i(v.voicing, 0, VOI_COUNT - 1);
    int spread_x = VOI_SPREAD_X[v_idx];
    int y_off = VOI_Y_OFF[v_idx];
    int bulge = VOI_BULGE[v_idx];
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
        int tip_y = clamp_i(PETAL_BASE_TIP_Y[i] + y_off, 54, 116);
        int mid_x = (cx + tip_x) >> 1;
        int mid_y = (base_y + tip_y) >> 1;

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
        // Classic Voicing UI: 4-octave piano keyboard showing exact voicing shape
        p.box(p.ctx, 160, 10, 160, 3, COL_GREY_HI);
        p.text(p.ctx, 18, 22, "VOICING", COL_GREY_HI, 2);

        const char* v_label = LOTUS_VOICING_NAMES[clamp_i(v.voicing, 0, VOI_COUNT - 1)];
        p.text(p.ctx, ui_text_center_x(v_label, 3), 20, v_label, COL_WHITE, 3);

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

        int bass_p = ((v.alt_engine == ALT_BASS || v.alt_engine == ALT_BOTH) && v.bass_active && v.bass_pitch > 0)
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
        str_append(buf, pos, sizeof(buf), v.smart_lead ? "AUTO LEAD" : "FIXED");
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

    // FOCUS_ALT: Minimal centered overlay matching sibling encoder menus
    int alt = clamp_i(v.alt_engine, 0, ALT_COUNT - 1);
    int alt_slot = 0;
    if (alt == ALT_BASS || alt == ALT_BOTH) alt_slot = v.bass_slot;
    else if (alt == ALT_LEAD) alt_slot = v.lead_slot;
    int sh = v.shift_held ? 1 : 0;

    static const char* const ALT_TITLES[ALT_COUNT] = { "ALT OFF", "BASS", "LEAD", "BASS + LEAD" };
    static const char* const SLOT_LABELS[9] = { "S", "1", "2", "3", "4", "5", "6", "7", "8" };

    // 1. Top Accent Bar (matches KEY/SET/VOICING/PLAYSTYLE)
    p.box(p.ctx, 160, 10, 160, 3, COL_RED_HI);

    // 2. Centered Engine Subtitle
    p.text(p.ctx, ui_text_center_x(ALT_TITLES[alt], 2), 20, ALT_TITLES[alt], COL_RED_HI, 2);

    // 3. Centered Hero Value
    unsigned hero_col = COL_WHITE;
    if (alt == ALT_OFF) {
        pos = 0;
        str_append(buf, pos, sizeof(buf), "OFF");
        hero_col = COL_DIM;
    } else if (alt_slot == 0) {
        pos = 0;
        str_append(buf, pos, sizeof(buf), "SAME");
    } else {
        pos = 0;
        pos = str_append(buf, pos, sizeof(buf), "PATCH ");
        int_append(buf, pos, sizeof(buf), alt_slot);
    }
    p.text(p.ctx, ui_text_center_x(buf, 4), 48, buf, hero_col, 4);

    // 4. Floating Centered 9-Slot Patch Strip (S 1..8)
    for (int i = 0; i < 9; ++i) {
        int sx = 66 + i * 40;
        int is_sel = (alt != ALT_OFF && alt_slot == i);
        int is_live = (i > 0 && (i - 1) == v.live_sound);
        unsigned lbl_col = is_sel ? COL_WHITE : (is_live ? COL_BLUE_HI : COL_DIM);
        p.text(p.ctx, sx + 9, 108, SLOT_LABELS[i], lbl_col, 2);
        if (is_sel) {
            unsigned bar_col = (i == 0 || is_live) ? COL_BLUE_HI : COL_RED_HI;
            p.box(p.ctx, sx, 130, 28, 8, bar_col);
        } else {
            p.box(p.ctx, sx, 134, 28, 4, COL_DIVIDER);
        }
        if (is_live) {
            p.box(p.ctx, sx + 8, 144, 12, 2, (alt == ALT_OFF) ? COL_BLUE : COL_BLUE_HI);
        }
    }

    // 5. Single Centered Bottom Shift Row
    pos = 0;
    if (alt == ALT_BASS) {
        pos = str_append(buf, pos, sizeof(buf), "MODE:");
        pos = str_append(buf, pos, sizeof(buf), LOTUS_BASS_NAMES[clamp_i(v.bass_mode, 0, BASS_MODE_COUNT - 1)]);
        str_append(buf, pos, sizeof(buf), "  ALT:BASS");
    } else if (alt == ALT_BOTH) {
        pos = str_append(buf, pos, sizeof(buf), "MODE:");
        pos = str_append(buf, pos, sizeof(buf), LOTUS_BASS_NAMES[clamp_i(v.bass_mode, 0, BASS_MODE_COUNT - 1)]);
        str_append(buf, pos, sizeof(buf), "  ALT:B+L");
    } else if (alt == ALT_LEAD) {
        pos = str_append(buf, pos, sizeof(buf), "RH:");
        if (v.rh_mode == RH_SCALE) {
            pos = str_append(buf, pos, sizeof(buf), LOTUS_SCALE_NAMES[scale_id_for_set(v.set_idx, v.key_minor)]);
        } else {
            pos = str_append(buf, pos, sizeof(buf), LOTUS_RH_NAMES[clamp_i(v.rh_mode, 0, RH_COUNT - 1)]);
        }
        str_append(buf, pos, sizeof(buf), "  ALT:LEAD");
    } else {
        str_append(buf, pos, sizeof(buf), "ALT:OFF");
    }

    int pill_w = 66;
    int tw = ui_strlen(buf) * 12 - 2;
    int total_w = pill_w + 12 + tw;
    int gx = (LOTUS_SCREEN_W - total_w) >> 1;
    if (sh) {
        p.box(p.ctx, gx, 182, pill_w, 20, COL_WHITE);
        p.text(p.ctx, gx + 4, 185, "SHIFT", COL_BG, 2);
        p.text(p.ctx, gx + pill_w + 12, 185, buf, COL_WHITE, 2);
    } else {
        draw_hairline_box(p, gx, 182, pill_w, 20, COL_BG, COL_RED_HI);
        p.text(p.ctx, gx + 4, 185, "SHIFT", COL_RED_HI, 2);
        p.text(p.ctx, gx + pill_w + 12, 185, buf, COL_RED_HI, 2);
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

    p.text(p.ctx, 224, 6, LOTUS_VOICING_SHORT[clamp_i(v.voicing, 0, VOI_COUNT - 1)], COL_GREY_HI, 2);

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

static inline void draw_feel_bar(const LotusPainter& p, int sx, int y, int w, int h, unsigned col) {
    if (sx < 14) { w -= (14 - sx); sx = 14; }
    if (sx >= 270 || w <= 0) return;
    if (sx + w > 270) w = 270 - sx;
    p.box(p.ctx, sx, y, w, h, col);
}

static inline void draw_feel_slop(const LotusPainter& p, int sx, int ry, int slop) {
    if (slop <= 0) return;
    int jx = sx - 2;
    int jw = (slop >> 3) + 2;
    draw_feel_bar(p, jx, ry + 3, jw, 4, COL_GREY_HI);
}

static inline void draw_tab_feel(const LotusPainter& p, const LotusVisualState& v) {
    // T3 FEEL: Enc1=Playstyle (BLUE), Enc2=Gap/Rate (OCHRE), Enc3=Slop (GREY), Enc4=Latch (RED)
    p.text(p.ctx, 12, 8, "FEEL", COL_WHITE, 2);
    int pw = ui_strlen(LOTUS_PERF_NAMES[v.perform]) * 12;
    p.text(p.ctx, 466 - pw, 8, LOTUS_PERF_NAMES[v.perform], COL_BLUE_HI, 2);
    p.box(p.ctx, 12, 28, 456, 1, COL_DIVIDER);

    static const int GAP_FRAC[RATE_COUNT]    = { 16, 28, 42, 60, 82, 104, 128 };
    static const int SLOP_OFF[6]             = { 0, 5, 2, 7, 3, 6 };
    static const int STRUM_MAX_STEP[7]       = { 0, 0, 216, 108, 72, 54, 43 };
    static const int STRUM_BAR_W[7]          = { 0, 256, 40, 40, 40, 40, 41 };
    static const int UD_MAX_STEP[7]          = { 0, 0, 114, 57, 38, 29, 24 };
    static const int UD_BAR_W[7]             = { 0, 256, 28, 28, 28, 24, 16 };
    static const int HARP1_MAX_STEP[7]       = { 0, 228, 76, 46, 33, 26, 22 };
    static const int HARP1_BAR_W[7]          = { 0, 28, 28, 26, 25, 22, 14 };
    static const int HARPUD_MAX_STEP[7]      = { 0, 114, 38, 24, 17, 13, 11 };
    static const int HARPUD_BAR_W[7]         = { 0, 28, 28, 16, 18, 22, 14 };
    static const int ARP1_MAX_STEP[7]        = { 0, 76, 228, 114, 76, 57, 46 };
    static const int ARP1_BAR_W[7]           = { 0, 28, 28, 28, 28, 28, 26 };

    int rows = v.active_count > 0 ? v.active_count : 4;
    if (rows > 6) rows = 6;
    int is_arp = (v.perform == PERF_ARP_UP || v.perform == PERF_ARP_DN || v.perform == PERF_ARP_UD);
    int r_idx = clamp_i(v.rate_idx, 0, RATE_COUNT - 1);
    int frac = GAP_FRAC[r_idx];

    // Horizontal track hairlines
    for (int i = 0; i < rows; ++i) {
        int ry = 46 + i * 24;
        p.box(p.ctx, 14, ry + 5, 256, 1, COL_DIVIDER);
    }

    if (v.perform == PERF_BLOCK) {
        for (int i = 0; i < rows; ++i) {
            int ry = 46 + i * 24;
            unsigned col = (v.spark_age[i] < 6) ? COL_WHITE : COL_BLUE_HI;
            int sx = 14 + (v.slop > 0 ? ((SLOP_OFF[i] * v.slop) >> 5) : 0);
            int bw = 270 - sx;
            draw_feel_bar(p, sx, ry, bw, 10, col);
            if (v.slop > 0) {
                int jw = (v.slop >> 3) + 2;
                draw_feel_bar(p, sx, ry + 3, jw, 4, COL_GREY_HI);
            }
        }
    } else if (v.perform == PERF_STRUM_DN || v.perform == PERF_STRUM_UP || v.perform == PERF_STRUM_ALT) {
        int step = (rows > 1) ? ((STRUM_MAX_STEP[rows] * frac) >> 7) : 0;
        if (rows > 1 && step < 4) step = 4;
        int bw = STRUM_BAR_W[rows];
        for (int i = 0; i < rows; ++i) {
            int ry = 46 + i * 24;
            unsigned col = (v.spark_age[i] < 6) ? COL_WHITE : COL_BLUE_HI;
            if (v.perform == PERF_STRUM_ALT) {
                int gx = 14 + (rows - 1 - i) * step;
                draw_feel_bar(p, gx, ry + 3, bw, 4, COL_BLUE);
            }
            int s = (v.perform == PERF_STRUM_UP) ? (rows - 1 - i) : i;
            int sx = 14 + s * step;
            draw_feel_bar(p, sx, ry, bw, 10, col);
            draw_feel_slop(p, sx, ry, v.slop);
        }
    } else if (v.perform == PERF_STRUM_UD) {
        int step = (rows > 1) ? ((UD_MAX_STEP[rows] * frac) >> 7) : 0;
        if (rows > 1 && step < 4) step = 4;
        int max_bw = UD_BAR_W[rows];
        int bw = (rows > 1) ? clamp_i((step << 1) - 2, 5, max_bw) : 256;
        for (int i = 0; i < rows; ++i) {
            int ry = 46 + i * 24;
            unsigned col = (v.spark_age[i] < 6) ? COL_WHITE : COL_BLUE_HI;
            int sx = 14 + i * step;
            draw_feel_bar(p, sx, ry, bw, 10, col);
            if (i < rows - 1) {
                int rx = 14 + ((rows * 2 - 2 - i) * step);
                draw_feel_bar(p, rx, ry, bw, 10, col);
            }
            draw_feel_slop(p, sx, ry, v.slop);
        }
    } else if (v.perform == PERF_HARP_UP || v.perform == PERF_HARP_DN) {
        int step = (HARP1_MAX_STEP[rows] * frac) >> 7;
        if (step < 3) step = 3;
        int max_bw = HARP1_BAR_W[rows];
        int bw = clamp_i(rows * step - 2, 5, max_bw);
        int total_hits = rows << 1;
        for (int s = 0; s < total_hits; ++s) {
            int m = (v.perform == PERF_HARP_DN) ? (total_hits - 1 - s) : s;
            int oct2 = (m >= rows) ? 1 : 0;
            int row = oct2 ? (m - rows) : m;
            int ry = 46 + row * 24;
            int sx = 14 + s * step;
            unsigned col = (v.spark_age[row] < 6) ? COL_WHITE : COL_BLUE_HI;
            if (oct2) {
                draw_feel_bar(p, sx, ry + 2, bw, 6, COL_BLUE);
            } else {
                draw_feel_bar(p, sx, ry, bw, 10, col);
                draw_feel_slop(p, sx, ry, v.slop);
            }
        }
    } else if (v.perform == PERF_HARP_UD) {
        int step = (HARPUD_MAX_STEP[rows] * frac) >> 7;
        if (step < 2) step = 2;
        int max_bw = HARPUD_BAR_W[rows];
        int bw = clamp_i((step << 1) - 1, 3, max_bw);
        int seq_len = rows << 1;
        int total_hits = (rows << 2) - 1;
        for (int s = 0; s < total_hits; ++s) {
            int m = (s < seq_len) ? s : (total_hits - 1 - s);
            int oct2 = (m >= rows) ? 1 : 0;
            int row = oct2 ? (m - rows) : m;
            int ry = 46 + row * 24;
            int sx = 14 + s * step;
            unsigned col = (v.spark_age[row] < 6) ? COL_WHITE : COL_BLUE_HI;
            if (oct2) {
                draw_feel_bar(p, sx, ry + 2, bw, 6, COL_BLUE);
            } else {
                draw_feel_bar(p, sx, ry, bw, 10, col);
                if (s < rows) draw_feel_slop(p, sx, ry, v.slop);
            }
        }
    } else if (v.perform == PERF_ARP_UP || v.perform == PERF_ARP_DN) {
        int step = (ARP1_MAX_STEP[rows] * frac) >> 7;
        if (step < 4) step = 4;
        int bw = clamp_i(step - (step >> 3), 6, ARP1_BAR_W[rows]);
        if (rows == 1) {
            unsigned col = (v.spark_age[0] < 6) ? COL_WHITE : COL_BLUE_HI;
            for (int k = 0; k < 4; ++k) {
                int sx = 14 + k * step;
                draw_feel_bar(p, sx, 46, bw, 10, col);
                if (k == 0) draw_feel_slop(p, sx, 46, v.slop);
            }
        } else {
            for (int i = 0; i < rows; ++i) {
                int ry = 46 + i * 24;
                unsigned col = (v.spark_age[i] < 6) ? COL_WHITE : COL_BLUE_HI;
                int s = (v.perform == PERF_ARP_DN) ? (rows - 1 - i) : i;
                int sx = 14 + s * step;
                draw_feel_bar(p, sx, ry, bw, 10, col);
                draw_feel_slop(p, sx, ry, v.slop);
            }
        }
    } else if (v.perform == PERF_ARP_UD) {
        if (rows == 1) {
            int step = (76 * frac) >> 7;
            if (step < 4) step = 4;
            int bw = clamp_i(step - (step >> 3), 6, 28);
            unsigned col = (v.spark_age[0] < 6) ? COL_WHITE : COL_BLUE_HI;
            for (int k = 0; k < 4; ++k) {
                int sx = 14 + k * step;
                draw_feel_bar(p, sx, 46, bw, 10, col);
                if (k == 0) draw_feel_slop(p, sx, 46, v.slop);
            }
        } else {
            int step = (UD_MAX_STEP[rows] * frac) >> 7;
            if (step < 4) step = 4;
            int bw = clamp_i(step - (step >> 3), 6, UD_BAR_W[rows]);
            for (int i = 0; i < rows; ++i) {
                int ry = 46 + i * 24;
                unsigned col = (v.spark_age[i] < 6) ? COL_WHITE : COL_BLUE_HI;
                int sx = 14 + i * step;
                draw_feel_bar(p, sx, ry, bw, 10, col);
                if (i < rows - 1) {
                    int rx = 14 + ((rows * 2 - 2 - i) * step);
                    draw_feel_bar(p, rx, ry, bw, 10, col);
                }
                draw_feel_slop(p, sx, ry, v.slop);
            }
        }
    } else { // PERF_PULSE
        int step = (76 * frac) >> 7;
        if (step < 6) step = 6;
        int bw = clamp_i(step - (step >> 2), 6, 28);
        for (int i = 0; i < rows; ++i) {
            int ry = 46 + i * 24;
            unsigned col = (v.spark_age[i] < 6) ? COL_WHITE : COL_BLUE_HI;
            for (int k = 0; k < 4; ++k) {
                int off_idx = i + k;
                if (off_idx >= 6) off_idx -= 6;
                int ox = (v.slop > 0) ? ((SLOP_OFF[off_idx] * v.slop) >> 6) : 0;
                int sx = 14 + k * step + ox;
                draw_feel_bar(p, sx, ry, bw, 10, col);
                if (k == 0) draw_feel_slop(p, sx, ry, v.slop);
            }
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

    // Minimal Header: Title + concise live routing summary
    p.text(p.ctx, 12, 6, "INST", COL_WHITE, 2);
    int alt = clamp_i(v.alt_engine, 0, ALT_COUNT - 1);
    int alt_slot = 0;
    if (alt == ALT_BASS || alt == ALT_BOTH) alt_slot = v.bass_slot;
    else if (alt == ALT_LEAD) alt_slot = v.lead_slot;

    pos = 0;
    if (alt == ALT_OFF) {
        pos = str_append(buf, pos, sizeof(buf), "CHORD:P");
        int_append(buf, pos, sizeof(buf), v.live_sound + 1);
    } else {
        pos = str_append(buf, pos, sizeof(buf), "P");
        pos = int_append(buf, pos, sizeof(buf), v.live_sound + 1);
        pos = str_append(buf, pos, sizeof(buf), " + ");
        pos = str_append(buf, pos, sizeof(buf), LOTUS_ALT_NAMES[alt]);
        if (alt_slot == 0) {
            str_append(buf, pos, sizeof(buf), ":SAME");
        } else {
            pos = str_append(buf, pos, sizeof(buf), ":P");
            int_append(buf, pos, sizeof(buf), alt_slot);
        }
    }
    int hw = ui_strlen(buf) * 12;
    p.text(p.ctx, 468 - hw, 6, buf, (alt == ALT_OFF) ? COL_DIM : COL_WHITE, 2);
    p.box(p.ctx, 12, 26, 456, 1, COL_DIVIDER);

    // 4 Equal Vertical Encoder Cards (108x158, 8px gutter)
    static const int CARD_W = 108;
    static const int CARD_Y = 34;
    static const int CARD_H = 158;
    static const int CARD_X[4] = { 12, 128, 244, 360 };
    static const unsigned CARD_ACC[4] = { COL_BLUE_HI, COL_OCHRE_HI, COL_GREY_HI, COL_RED_HI };

    for (int i = 0; i < 4; ++i) {
        draw_hairline_box(p, CARD_X[i], CARD_Y, CARD_W, CARD_H, COL_PANEL, COL_DIVIDER);
        p.box(p.ctx, CARD_X[i], CARD_Y, CARD_W, 3, CARD_ACC[i]);
    }

    // ---- Col 1 (Blue): NOTES ----
    {
        int cx = CARD_X[0];
        p.text(p.ctx, ui_card_center_x(cx, CARD_W, "NOTES", 2), 44, "NOTES", COL_BLUE_HI, 2);
        int active_bar = 0;
        if (v.chord_notes <= 0) {
            p.text(p.ctx, ui_card_center_x(cx, CARD_W, "SET", 3), 74, "SET", COL_WHITE, 3);
        } else {
            int cn = clamp_i(v.chord_notes, LOTUS_CHORD_NOTES_MIN, LOTUS_CHORD_NOTES_MAX);
            active_bar = cn - 2; // 1..6
            buf[0] = (char)('0' + cn);
            buf[1] = '\0';
            p.text(p.ctx, ui_card_center_x(cx, CARD_W, buf, 4), 70, buf, COL_WHITE, 4);
        }
        // 7 ascending density bars (SET, 3..8) bottom-aligned at y=144
        for (int i = 0; i < 7; ++i) {
            int bh = 10 + i * 3;
            int bx = 26 + i * 12;
            int by = 144 - bh;
            unsigned bc = (i == active_bar) ? COL_WHITE : ((i < active_bar) ? COL_BLUE_HI : COL_DIVIDER);
            p.box(p.ctx, bx, by, 8, bh, bc);
        }
        draw_hairline_box(p, 22, 158, 88, 24, v.latch ? COL_BLUE : COL_BG, v.latch ? COL_WHITE : COL_DIVIDER);
        p.text(p.ctx, ui_card_center_x(22, 88, "LATCH", 2), 163, "LATCH", v.latch ? COL_WHITE : COL_DIM, 2);
    }

    // ---- Col 2 (Ochre): ALT ENGINE ----
    {
        int cx = CARD_X[1];
        p.text(p.ctx, ui_card_center_x(cx, CARD_W, "ALT", 2), 44, "ALT", COL_OCHRE_HI, 2);
        const char* alt_lbl = LOTUS_ALT_NAMES[alt];
        p.text(p.ctx, ui_card_center_x(cx, CARD_W, alt_lbl, 3), 74, alt_lbl, COL_WHITE, 3);

        // 2-engine routing graphic (y=110..144)
        draw_hairline_box(p, 144, 116, 18, 18, COL_BLUE, COL_BLUE_HI);
        unsigned wire_col = (alt != ALT_OFF) ? COL_OCHRE_HI : COL_DIVIDER;
        p.box(p.ctx, 162, 125, (alt == ALT_BOTH) ? 28 : 34, 2, wire_col);
        if (alt == ALT_OFF) {
            draw_hairline_box(p, 196, 116, 18, 18, COL_PANEL_ALT, COL_DIVIDER);
        } else if (alt == ALT_BASS) {
            draw_hairline_box(p, 196, 124, 18, 14, COL_OCHRE, COL_OCHRE_HI);
        } else if (alt == ALT_LEAD) {
            draw_hairline_box(p, 196, 110, 18, 14, COL_OCHRE, COL_OCHRE_HI);
        } else {
            p.box(p.ctx, 190, 115, 2, 18, COL_OCHRE_HI);
            p.box(p.ctx, 192, 115, 4, 2, COL_OCHRE_HI);
            p.box(p.ctx, 192, 131, 4, 2, COL_OCHRE_HI);
            draw_hairline_box(p, 196, 110, 18, 11, COL_OCHRE, COL_OCHRE_HI);
            draw_hairline_box(p, 196, 127, 18, 11, COL_OCHRE, COL_OCHRE_HI);
        }

        // 4-mode indicator pips
        for (int i = 0; i < ALT_COUNT; ++i) {
            p.box(p.ctx, 140 + i * 22, 166, 18, 6, (i == alt) ? COL_OCHRE_HI : COL_DIVIDER);
        }
    }

    // ---- Col 3 (Grey): ACTIVE ALT MODE ----
    {
        int cx = CARD_X[2];
        static const char* const SUB_HDR[ALT_COUNT] = { "RH", "BASS", "LEAD", "B+L" };
        static const char* const RH_HERO[RH_COUNT]  = { "24CH", "MEL", "SCALE" };
        static const char* const RH_TAG[RH_COUNT]   = { "RH 24", "RH ML", "RH SC" };

        p.text(p.ctx, ui_card_center_x(cx, CARD_W, SUB_HDR[alt], 2), 44, SUB_HDR[alt], COL_GREY_HI, 2);
        const char* hero = (alt == ALT_BASS || alt == ALT_BOTH)
            ? LOTUS_BASS_NAMES[clamp_i(v.bass_mode, 0, BASS_MODE_COUNT - 1)]
            : RH_HERO[clamp_i(v.rh_mode, 0, RH_COUNT - 1)];
        p.text(p.ctx, ui_card_center_x(cx, CARD_W, hero, 3), 74, hero, COL_WHITE, 3);

        // Minimal mode bar track
        if (alt == ALT_BASS || alt == ALT_BOTH) {
            for (int i = 0; i < BASS_MODE_COUNT; ++i) {
                p.box(p.ctx, 255 + i * 18, 126, 14, 8, (i == v.bass_mode) ? COL_WHITE : COL_DIVIDER);
            }
        } else {
            for (int i = 0; i < RH_COUNT; ++i) {
                p.box(p.ctx, 256 + i * 30, 126, 24, 8, (i == v.rh_mode) ? COL_WHITE : COL_DIVIDER);
            }
        }

        // Bottom pill
        pos = 0;
        int filled = 0;
        if (alt == ALT_BOTH) {
            str_append(buf, pos, sizeof(buf), RH_TAG[clamp_i(v.rh_mode, 0, RH_COUNT - 1)]);
            filled = 1;
        } else if (alt == ALT_BASS) {
            if (v.bass_active && v.bass_pitch > 0) {
                pos = str_append(buf, pos, sizeof(buf), LOTUS_NOTE_NAMES[mod12(v.bass_pitch)]);
                int_append(buf, pos, sizeof(buf), div12_floor(v.bass_pitch) - 1);
            } else {
                str_append(buf, pos, sizeof(buf), "MODE");
            }
        } else {
            if (v.rh_mode == RH_SCALE) {
                str_append(buf, pos, sizeof(buf), LOTUS_SCALE_NAMES[scale_id_for_set(v.set_idx, v.key_minor)]);
            } else if (v.rh_mode == RH_MELODY) {
                str_append(buf, pos, sizeof(buf), "LOCK");
            } else {
                str_append(buf, pos, sizeof(buf), "24-CH");
            }
        }
        draw_hairline_box(p, 254, 158, 88, 24, filled ? COL_GREY_FILL : COL_BG, filled ? COL_WHITE : COL_DIVIDER);
        p.text(p.ctx, ui_card_center_x(254, 88, buf, 2), 163, buf, filled ? COL_WHITE : COL_GREY_HI, 2);
    }

    // ---- Col 4 (Red): SYNTH PATCH (SAME, P1..P8) ----
    {
        int cx = CARD_X[3];
        p.text(p.ctx, ui_card_center_x(cx, CARD_W, "PATCH", 2), 44, "PATCH", COL_RED_HI, 2);

        if (alt == ALT_OFF) {
            p.text(p.ctx, ui_card_center_x(cx, CARD_W, "---", 3), 74, "---", COL_DIM, 3);
        } else if (alt_slot == 0) {
            p.text(p.ctx, ui_card_center_x(cx, CARD_W, "SAME", 3), 74, "SAME", COL_WHITE, 3);
        } else {
            pos = 0;
            pos = str_append(buf, pos, sizeof(buf), "P");
            int_append(buf, pos, sizeof(buf), alt_slot);
            p.text(p.ctx, ui_card_center_x(cx, CARD_W, buf, 4), 70, buf, COL_WHITE, 4);
        }

        // 8 crisp vertical synth-slot bars (live chord underlined Blue)
        for (int s = 0; s < 8; ++s) {
            int sx = 371 + s * 11;
            int is_live = (s == v.live_sound);
            int is_sel = (alt != ALT_OFF && alt_slot == (s + 1));
            int is_same = (alt != ALT_OFF && alt_slot == 0 && is_live);
            unsigned fill = COL_PANEL_ALT;
            unsigned border = COL_DIVIDER;
            if (is_same || (is_sel && is_live)) {
                fill = COL_BLUE_HI;
                border = COL_BLUE_HI;
            } else if (is_sel) {
                fill = COL_RED_HI;
                border = COL_RED_HI;
            }
            draw_hairline_box(p, sx, 118, 9, 16, fill, border);
            if (is_live) {
                p.box(p.ctx, sx, 137, 9, 3, COL_BLUE_HI);
            }
        }

        int is_shared = (alt != ALT_OFF && (alt_slot == 0 || (alt_slot - 1) == v.live_sound));
        int is_extra = (alt != ALT_OFF && !is_shared);
        const char* badge = (alt == ALT_OFF) ? "OFF" : (is_shared ? "SHARED" : "EXTRA");
        unsigned pfill = is_extra ? COL_RED : (is_shared ? COL_PANEL_ALT : COL_BG);
        unsigned pborder = is_extra ? COL_WHITE : (is_shared ? COL_BLUE_HI : COL_DIVIDER);
        unsigned ptxt = is_extra ? COL_WHITE : (is_shared ? COL_BLUE_HI : COL_DIM);
        draw_hairline_box(p, 370, 158, 88, 24, pfill, pborder);
        p.text(p.ctx, ui_card_center_x(370, 88, badge, 2), 163, badge, ptxt, 2);
    }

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
    } else if (v.active_menu == MENU_ALT) {
        LotusVisualState mv = v;
        mv.focus_kind = FOCUS_ALT;
        draw_focus_overlay(p, mv);
    } else if (v.focus_kind != FOCUS_NONE) {
        draw_focus_overlay(p, v);
    } else {
        draw_main_minimal(p, v);
    }
}

#endif
