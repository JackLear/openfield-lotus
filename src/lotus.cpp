// Lotus: Orchid-inspired harmonic-premise chord sequencer pack for OP-1 Field (OpenField Level 7 + Base 59 Extra Sounds).
// Zero firmware patches. Zero runtime integer division/modulo by non-powers-of-two.

#include "build_r6e_card.h"
#include "lotus_ui.h"

typedef unsigned int u32;
typedef unsigned char u8;

enum {
    KEY_T1 = 6, KEY_T2 = 7, KEY_T3 = 8, KEY_T4 = 9,
    KEY_OCT_DOWN = 36, KEY_OCT_UP = 37,
    KNOB_BLUE = 0, KNOB_OCHRE = 1, KNOB_GREY = 2, KNOB_RED = 3,
    CLICK0 = 54,
    PRESS0 = 61,
    FRAME_LEVEL_4 = 40,
    INPUT_LEVEL_2 = 36,
    KEY_LEVEL_5 = 32,
    TICK_LEVEL_5 = 32,
    HOSTS = 2,
    PERSIST_DELAY_MS = 1000,
    FOCUS_DURATION_MS = 3500
};

static const char LOG_FILE[] = "op1f/lotus.cpp";
static const char KEEP_KEY[] = "lotus_state";

extern "C" const Op1fCard op1f_card_lotus OP1F_NAMED("op1f_card_lotus");

// Weak imports for Base 59+ Extra Sounds (independent Synth Slot Bass Engine)
extern "C" const char op1f_extra_1 OP1F_NAMED("op1f_extra_1") __attribute__((weak));
extern "C" int op1f_extra_join(const Op1fCard* card) OP1F_NAMED("op1f_extra_join") __attribute__((weak));
extern "C" int op1f_extra_note_on(const Op1fCard* card, unsigned sound, unsigned note, unsigned velocity) OP1F_NAMED("op1f_extra_note_on") __attribute__((weak));
extern "C" int op1f_extra_note_off(const Op1fCard* card, unsigned sound, unsigned note) OP1F_NAMED("op1f_extra_note_off") __attribute__((weak));
extern "C" int op1f_extra_stop(const Op1fCard* card) OP1F_NAMED("op1f_extra_stop") __attribute__((weak));
extern "C" const volatile Op1fExtraState* op1f_extra_state(void) OP1F_NAMED("op1f_extra_state") __attribute__((weak));
extern "C" int op1f_extra_lost(const Op1fCard* card, Op1fExtraLost* out) OP1F_NAMED("op1f_extra_lost") __attribute__((weak));

static LotusEngine engine;

// Single-word atomic handoff from input/shown/changed threads to frame/tick threads.
static volatile int in_knob_steps[4];
static volatile int in_shift_steps[4];
static volatile u32 in_clicks[4];
static volatile u32 in_shift_clicks[4];
static volatile int in_tab_req = -1;
static volatile u32 shown_where, shown_how;
static volatile u32 tape_told, tape_last_load;
static volatile u32 pending_cleanup, pending_revoice;

static struct {
    int started;
    int stood;
    int extra_joined;
    const volatile Op1fExtraState* extras;
    int active_host;
    int dirty;
    u32 dirty_since_ms;
    int wait_tape_load;
    int last_saved_hash;
    int focus_kind;
    int active_menu;
    u32 focus_until_ms;
    char json_buf[256];
} frame_state;

// ---------------------------------------------------------------- note sink flush (outside op1f_mask)

static void flush_ops(const LotusOpBuffer& ops, int host) {
    if (host != 0) return; // synth_only: true
    for (int i = 0; i < ops.count; ++i) {
        const LotusOp& op = ops.ops[i];
        if (op.kind == OP_NOTE_ON) {
            (void)op1f_note_on(&op1f_card_lotus, op.note, op.vel, 0);
        } else if (op.kind == OP_NOTE_OFF) {
            (void)op1f_note_off(&op1f_card_lotus, op.note, 0);
        } else if (op.kind == OP_EXTRA_ON) {
            if (&op1f_extra_note_on != 0) {
                (void)op1f_extra_note_on(&op1f_card_lotus, op.slot, op.note, op.vel);
            }
        } else if (op.kind == OP_EXTRA_OFF) {
            if (&op1f_extra_note_off != 0) {
                (void)op1f_extra_note_off(&op1f_card_lotus, op.slot, op.note);
            }
        } else if (op.kind == OP_EXTRA_STOP) {
            if (&op1f_extra_stop != 0) {
                (void)op1f_extra_stop(&op1f_card_lotus);
            }
        }
    }
}

// ---------------------------------------------------------------- sequencer callbacks

extern "C" int lotus_key(const Op1fKey* e) OP1F_NAMED("lotus_key");
extern "C" int lotus_key(const Op1fKey* e) {
    if (e->bytes < (u32)KEY_LEVEL_5 || e->host != 0 || e->note > 127u) return 0;
    int is_down = (e->what == (u32)OP1F_DOWN) ? 1 : 0;
    if (!is_down && e->what != (u32)OP1F_UP) return 0;
    int from_midi = (e->from == (u32)OP1F_FROM_MIDI) ? 1 : 0;

    LotusOpBuffer ops;
    ops.clear();
    u32 was = op1f_mask();
    int consumed = engine.on_key(is_down, from_midi, e->key, (int)e->note, (int)e->velocity, ops);
    op1f_unmask(was);

    flush_ops(ops, 0);
    return consumed;
}

extern "C" void lotus_tick(const Op1fTick* now) OP1F_NAMED("lotus_tick");
extern "C" void lotus_tick(const Op1fTick* now) {
    if (now->bytes < (u32)TICK_LEVEL_5 || now->host != 0) return;

    LotusOpBuffer ops;
    ops.clear();
    u32 was = op1f_mask();
    if (pending_cleanup) {
        pending_cleanup = 0;
        if (!engine.params.latch && engine.count_held_chords() == 0) {
            engine.stop_chords_and_bass_only(ops);
        } else {
            engine.on_alt_engine_changed(ops);
        }
    }
    if (pending_revoice) {
        pending_revoice = 0;
        engine.revoice_active_chord(ops);
    }
    engine.on_tick(now->count, now->tempo, (int)now->clock, ops);
    op1f_unmask(was);

    flush_ops(ops, 0);
}

extern "C" void lotus_run(unsigned host, unsigned how) OP1F_NAMED("lotus_run");
extern "C" void lotus_run(unsigned host, unsigned how) {
    if (host != 0) return;
    LotusOpBuffer ops;
    ops.clear();
    u32 was = op1f_mask();
    engine.on_run(how == (unsigned)OP1F_RUN_ON ? 1 : 0, ops);
    op1f_unmask(was);
    flush_ops(ops, 0);
    if (how != (unsigned)OP1F_RUN_ON && &op1f_extra_stop != 0) {
        (void)op1f_extra_stop(&op1f_card_lotus);
    }
}

extern "C" int lotus_octave(unsigned host, int steps) OP1F_NAMED("lotus_octave");
extern "C" int lotus_octave(unsigned host, int steps) {
    if (host != 0 || steps == 0) return 0;
    LotusOpBuffer ops;
    ops.clear();
    u32 was = op1f_mask();
    engine.on_master_octave_step(steps, ops);
    op1f_unmask(was);
    flush_ops(ops, 0);
    return 0;
}

extern "C" int lotus_playing(unsigned host) OP1F_NAMED("lotus_playing");
extern "C" int lotus_playing(unsigned host) {
    (void)host;
    return engine.seq_on;
}

extern "C" void lotus_shown(unsigned where, unsigned how) OP1F_NAMED("lotus_shown");
extern "C" void lotus_shown(unsigned where, unsigned how) {
    shown_where = where;
    shown_how = how;
}

// ---------------------------------------------------------------- input callback (audio-thread safe!)

extern "C" int lotus_input(const Op1fInput* e) OP1F_NAMED("lotus_input");
extern "C" int lotus_input(const Op1fInput* e) {
    if (e->bytes < (u32)INPUT_LEVEL_2 || !e->mine) return 0;

    if (e->what == (u32)OP1F_DOWN || e->what == (u32)OP1F_DOWN_SHIFT) {
        if (e->key == (u32)KEY_OCT_DOWN || e->key == (u32)KEY_OCT_UP) {
            return 0;
        }
        if (e->key >= (u32)KEY_T1 && e->key <= (u32)KEY_T4) {
            in_tab_req = (int)(e->key - (u32)KEY_T1);
            return 1;
        }
        if (e->key >= (u32)CLICK0 && e->key < (u32)(CLICK0 + 4)) {
            u32 k = e->key - (u32)CLICK0;
            if (e->what == (u32)OP1F_DOWN_SHIFT || e->shift) {
                in_shift_clicks[k] = in_shift_clicks[k] + 1u;
            } else {
                in_clicks[k] = in_clicks[k] + 1u;
            }
            return 1;
        }
        if (e->key >= (u32)PRESS0 && e->key < (u32)(PRESS0 + 4)) {
            return 1; // Suppress encoder press from underlying synth mode
        }
        return 0;
    }

    if (e->what == (u32)OP1F_UP) {
        if (e->key == (u32)KEY_OCT_DOWN || e->key == (u32)KEY_OCT_UP) return 0;
        if ((e->key >= (u32)KEY_T1 && e->key <= (u32)KEY_T4) ||
            (e->key >= (u32)CLICK0 && e->key < (u32)(CLICK0 + 4)) ||
            (e->key >= (u32)PRESS0 && e->key < (u32)(PRESS0 + 4))) {
            return 1;
        }
        return 0;
    }

    if (e->what == (u32)OP1F_TURN && e->key < 4u) {
        int step = e->turn >> 10;
        if (step != 0) {
            if (e->shift) in_shift_steps[e->key] = in_shift_steps[e->key] + step;
            else in_knob_steps[e->key] = in_knob_steps[e->key] + step;
        }
        return 1; // Consume all 4 encoders while our stand-in page is visible
    }

    return 0;
}

// ---------------------------------------------------------------- Level 7 JSON persistence (no stdio/division)

extern "C" void lotus_changed(unsigned where, unsigned which, unsigned how) OP1F_NAMED("lotus_changed");
extern "C" void lotus_changed(unsigned where, unsigned which, unsigned how) {
    (void)which;
    if (where != (unsigned)OP1F_KEEP_TAPE || how > 31u) return;
    tape_told |= (1u << how);
    if (how == (unsigned)OP1F_KEPT_LOADED || how == (unsigned)OP1F_KEPT_MADE) {
        tape_last_load = how;
    }
}

static int parse_json_int(const char* json, const char* field, int& out_val) {
    int flen = 0;
    while (field[flen]) ++flen;
    for (int i = 0; json[i]; ++i) {
        if (json[i] != '"') continue;
        int match = 1;
        for (int j = 0; j < flen; ++j) {
            if (json[i + 1 + j] != field[j]) { match = 0; break; }
        }
        if (!match || json[i + 1 + flen] != '"') continue;
        int p = i + 2 + flen;
        while (json[p] == ' ' || json[p] == ':' || json[p] == '\t') ++p;
        int sign = 1;
        if (json[p] == '-') { sign = -1; ++p; }
        if (json[p] < '0' || json[p] > '9') continue;
        int val = 0;
        while (json[p] >= '0' && json[p] <= '9') {
            val = (val * 10) + (json[p] - '0');
            ++p;
        }
        out_val = val * sign;
        return 1;
    }
    return 0;
}

static int params_hash(const LotusParams& p) {
    return ((p.key) | (p.key_minor << 4) | (p.set_idx << 5) | (p.voicing << 9) |
            (p.chord_notes << 14) | (p.smart_lead << 18) | (p.perform << 19) | (p.rate_idx << 23)) ^
           ((p.slop) | (p.bass_mode << 7) | (p.bass_slot << 10) |
            (p.lead_slot << 15) | (p.rh_mode << 20) | (p.alt_engine << 22) | (p.latch << 25));
}

static void encode_params_json(const LotusParams& p, char* out, int cap) {
    int pos = 0;
    pos = str_append(out, pos, cap, "{\"ae\":");
    pos = int_append(out, pos, cap, p.alt_engine);
    pos = str_append(out, pos, cap, ",\"b\":");
    pos = int_append(out, pos, cap, p.bass_mode);
    pos = str_append(out, pos, cap, ",\"bs\":");
    pos = int_append(out, pos, cap, p.bass_slot);
    pos = str_append(out, pos, cap, ",\"cn\":");
    pos = int_append(out, pos, cap, p.chord_notes);
    pos = str_append(out, pos, cap, ",\"k\":");
    pos = int_append(out, pos, cap, p.key);
    pos = str_append(out, pos, cap, ",\"km\":");
    pos = int_append(out, pos, cap, p.key_minor);
    pos = str_append(out, pos, cap, ",\"l\":");
    pos = int_append(out, pos, cap, p.latch);
    pos = str_append(out, pos, cap, ",\"ld\":");
    pos = int_append(out, pos, cap, p.smart_lead);
    pos = str_append(out, pos, cap, ",\"ls\":");
    pos = int_append(out, pos, cap, p.lead_slot);
    pos = str_append(out, pos, cap, ",\"p\":");
    pos = int_append(out, pos, cap, p.perform);
    pos = str_append(out, pos, cap, ",\"r\":");
    pos = int_append(out, pos, cap, p.rate_idx);
    pos = str_append(out, pos, cap, ",\"rh\":");
    pos = int_append(out, pos, cap, p.rh_mode);
    pos = str_append(out, pos, cap, ",\"s\":");
    pos = int_append(out, pos, cap, p.set_idx);
    pos = str_append(out, pos, cap, ",\"sl\":");
    pos = int_append(out, pos, cap, p.slop);
    pos = str_append(out, pos, cap, ",\"t\":");
    pos = int_append(out, pos, cap, p.active_tab);
    pos = str_append(out, pos, cap, ",\"v\":");
    pos = int_append(out, pos, cap, p.voicing);
    pos = str_append(out, pos, cap, ",\"ver\":4}");
}

static void load_from_tape() {
    char buf[256];
    int len = op1f_value_get(&op1f_card_lotus, OP1F_KEEP_TAPE, 0, KEEP_KEY, buf, sizeof(buf));
    if (len <= 0) return;
    LotusParams loaded = engine.params;
    (void)parse_json_int(buf, "ae", loaded.alt_engine);
    (void)parse_json_int(buf, "k", loaded.key);
    (void)parse_json_int(buf, "km", loaded.key_minor);
    (void)parse_json_int(buf, "s", loaded.set_idx);
    (void)parse_json_int(buf, "v", loaded.voicing);
    (void)parse_json_int(buf, "cn", loaded.chord_notes);
    (void)parse_json_int(buf, "ld", loaded.smart_lead);
    (void)parse_json_int(buf, "ls", loaded.lead_slot);
    (void)parse_json_int(buf, "p", loaded.perform);
    (void)parse_json_int(buf, "r", loaded.rate_idx);
    (void)parse_json_int(buf, "sl", loaded.slop);
    (void)parse_json_int(buf, "b", loaded.bass_mode);
    (void)parse_json_int(buf, "bs", loaded.bass_slot);
    (void)parse_json_int(buf, "rh", loaded.rh_mode);
    (void)parse_json_int(buf, "l", loaded.latch);
    (void)parse_json_int(buf, "t", loaded.active_tab);

    u32 was = op1f_mask();
    engine.params = loaded;
    engine.sanitize_params();
    op1f_unmask(was);
    frame_state.last_saved_hash = params_hash(engine.params);
    frame_state.dirty = 0;
}

// ---------------------------------------------------------------- canvas painter bridge

static void paint_box(void* ctx, int x, int y, int w, int h, unsigned colour) {
    op1f_paint_box(ctx, x, y, w, h, colour);
}

static void paint_line(void* ctx, int x0, int y0, int x1, int y1, int width, unsigned colour) {
    op1f_paint_line(ctx, x0, y0, x1, y1, width, colour);
}

static int paint_text(void* ctx, int x, int y, const char* str, unsigned colour, int scale) {
    return op1f_paint_text(ctx, x, y, str, colour, scale);
}

// ---------------------------------------------------------------- frame callback (display thread)

static void apply_pending_inputs(u32 now_ms) {
    int ks[4], ss[4];
    u32 cl[4], scl[4];
    for (int i = 0; i < 4; ++i) {
        ks[i] = in_knob_steps[i];
        ss[i] = in_shift_steps[i];
        cl[i] = in_clicks[i];
        scl[i] = in_shift_clicks[i];
        in_knob_steps[i] -= ks[i];
        in_shift_steps[i] -= ss[i];
        in_clicks[i] -= cl[i];
        in_shift_clicks[i] -= scl[i];
    }
    int tab_req = in_tab_req;
    in_tab_req = -1;

    int any_change = (tab_req >= 0);
    for (int i = 0; i < 4; ++i) {
        if (ks[i] || ss[i] || cl[i] || scl[i]) any_change = 1;
    }
    if (!any_change) return;

    u32 was = op1f_mask();
    int cur_focus = (tab_req >= 0) ? FOCUS_NONE : frame_state.focus_kind;
    int new_focus = -1;
    int edited = 0;
    if (tab_req >= 0 && tab_req < TAB_COUNT) {
        engine.params.active_tab = tab_req;
        frame_state.active_menu = MENU_NONE;
        new_focus = FOCUS_NONE;
        edited = 1;
    }

    int tab = engine.params.active_tab;
    int old_latch = engine.params.latch;
    int old_alt = engine.params.alt_engine;
    int old_bass = engine.params.bass_mode;
    int old_bass_slot = engine.params.bass_slot;
    int old_lead_slot = engine.params.lead_slot;

    // Handle active Alt-Engine Menu (Bass or Lead) on T1 MAIN first
    if (tab == TAB_MAIN && frame_state.active_menu == MENU_ALT) {
        if (ks[3]) {
            engine.step_active_alt_slot(ks[3]);
            ks[3] = 0;
            pending_revoice = 1;
            edited = 1;
        }
        if (ss[3]) {
            if (engine.params.alt_engine == ALT_BASS || engine.params.alt_engine == ALT_BOTH) {
                engine.step_bass_mode(ss[3]);
                pending_revoice = 1;
            } else if (engine.params.alt_engine == ALT_LEAD) {
                engine.step_rh_mode(ss[3]);
            } else {
                engine.step_alt_engine(ss[3], 0);
                pending_revoice = 1;
            }
            ss[3] = 0;
            edited = 1;
        }
        if (scl[3] & 1u) {
            scl[3] = 0;
            engine.step_alt_engine(1, 1);
            pending_revoice = 1;
            edited = 1;
        } else if (cl[3] & 1u) {
            cl[3] = 0;
            frame_state.active_menu = MENU_NONE;
            new_focus = FOCUS_NONE;
        }
        if (ks[0] || ks[1] || ks[2] || ss[0] || ss[1] || ss[2] || (cl[0] & 1u) || (cl[1] & 1u) || (cl[2] & 1u)) {
            frame_state.active_menu = MENU_NONE;
            cur_focus = FOCUS_NONE;
        }
    }

    if (tab == TAB_FEEL) {
        // Slop lives exclusively in FEEL
        if (ks[0]) { engine.params.perform = clamp_i(engine.params.perform + ks[0], 0, PERF_COUNT - 1); edited = 1; }
        if (ks[1]) { engine.params.rate_idx = clamp_i(engine.params.rate_idx + ks[1], 0, RATE_COUNT - 1); edited = 1; }
        if (ks[2]) { engine.params.slop = clamp_i(engine.params.slop + ks[2] * 5, 0, 100); edited = 1; }
        if (ks[3]) { engine.params.latch = (engine.params.latch ^ (ks[3] & 1)); edited = 1; }
        if (ss[3]) { engine.params.rate_idx = clamp_i(engine.params.rate_idx + ss[3], 0, RATE_COUNT - 1); edited = 1; }
        if (cl[0] & 1u) { engine.params.latch ^= 1; edited = 1; }
        if ((cl[2] & 1u) || (scl[2] & 1u) || (scl[3] & 1u)) { engine.toggle_tight_sloppy(); edited = 1; }
        if (cl[3] & 1u) { engine.params.latch ^= 1; edited = 1; }
    } else if (tab == TAB_BASS) {
        // T4 INST: Enc1=Notes(SET, 3..8), Enc2=Alt Engine (OFF/BASS/LEAD/B+L), Enc3=Active Alt Mode (B+L Click/Shift=RH), Enc4=Patch (SAME, P1..P8)
        if (ks[0]) { engine.step_chord_notes(ks[0]); pending_revoice = 1; edited = 1; }
        if (ks[1]) { engine.step_alt_engine(ks[1], 0); pending_revoice = 1; edited = 1; }
        if (ks[2]) {
            if (engine.params.alt_engine == ALT_BASS || engine.params.alt_engine == ALT_BOTH) {
                engine.step_bass_mode(ks[2]);
                pending_revoice = 1;
            } else {
                engine.step_rh_mode(ks[2]);
            }
            edited = 1;
        }
        if (ss[2] && engine.params.alt_engine == ALT_BOTH) {
            engine.step_rh_mode(ss[2]);
            edited = 1;
        }
        if (ks[3]) {
            engine.step_active_alt_slot(ks[3]);
            pending_revoice = 1;
            edited = 1;
        }
        if (cl[0] & 1u) { engine.params.latch ^= 1; edited = 1; }
        if (cl[1] & 1u) { engine.step_alt_engine(1, 1); pending_revoice = 1; edited = 1; }
        if (cl[2] & 1u) {
            if (engine.params.alt_engine == ALT_BASS) {
                engine.step_bass_mode(1);
                pending_revoice = 1;
            } else {
                engine.step_rh_mode(1);
            }
            edited = 1;
        }
        if ((scl[2] & 1u) && engine.params.alt_engine == ALT_BOTH) {
            engine.step_rh_mode(1);
            edited = 1;
        }
        if (cl[3] & 1u) {
            engine.step_active_alt_slot(1);
            pending_revoice = 1;
            edited = 1;
        }
    } else if (frame_state.active_menu == MENU_NONE) {
        // T1 MAIN & T2 MAP (wake-on-1st-detent on T1 MAIN; edits immediately on T2 MAP)
        if (consume_wake_step(tab, cur_focus, FOCUS_KEY, ks[0])) {
            new_focus = FOCUS_KEY;
            if (ks[0]) { engine.step_key_24(ks[0]); pending_revoice = 1; edited = 1; }
        }
        if (consume_wake_step(tab, cur_focus, FOCUS_SET, ks[1])) {
            new_focus = FOCUS_SET;
            if (ks[1]) { engine.params.set_idx = mod12(engine.params.set_idx + ks[1]); pending_revoice = 1; edited = 1; }
        }
        if (consume_wake_step(tab, cur_focus, FOCUS_VOICING, ks[2])) {
            new_focus = FOCUS_VOICING;
            if (ks[2]) {
                engine.step_voicing(ks[2]);
                pending_revoice = 1;
                edited = 1;
            }
        }
        if (consume_wake_step(tab, cur_focus, FOCUS_PERFORM, ks[3])) {
            new_focus = FOCUS_PERFORM;
            if (ks[3]) { engine.params.perform = clamp_i(engine.params.perform + ks[3], 0, PERF_COUNT - 1); edited = 1; }
        }

        // Shift + Turn on MAIN/MAP: Enc2=RH Mode, Enc3=Chord Notes (SET/3..8), Enc4=Gap/Rate
        if (consume_wake_step(tab, cur_focus, FOCUS_SET, ss[1])) {
            if (tab == TAB_MAIN) new_focus = FOCUS_SET;
            if (ss[1]) {
                engine.step_rh_mode(ss[1]);
                edited = 1;
            }
        }
        if (consume_wake_step(tab, cur_focus, FOCUS_VOICING, ss[2])) {
            if (tab == TAB_MAIN) new_focus = FOCUS_VOICING;
            if (ss[2]) {
                engine.step_chord_notes(ss[2]);
                pending_revoice = 1;
                edited = 1;
            }
        }
        if (consume_wake_step(tab, cur_focus, FOCUS_PERFORM, ss[3])) {
            if (tab == TAB_MAIN) new_focus = FOCUS_PERFORM;
            if (ss[3]) { engine.params.rate_idx = clamp_i(engine.params.rate_idx + ss[3], 0, RATE_COUNT - 1); edited = 1; }
        }

        // Clicks on MAIN/MAP
        if (cl[0] & 1u) {
            engine.params.latch ^= 1;
            if (tab == TAB_MAIN) new_focus = FOCUS_KEY;
            edited = 1;
        }
        if (cl[1] & 1u) {
            engine.params.active_tab = (tab == TAB_MAP) ? TAB_MAIN : TAB_MAP;
            new_focus = FOCUS_NONE;
            edited = 1;
        }
        if (cl[2] & 1u) {
            engine.params.smart_lead ^= 1;
            pending_revoice = 1;
            if (tab == TAB_MAIN) new_focus = FOCUS_VOICING;
            edited = 1;
        }
        if (cl[3] & 1u) {
            if (tab == TAB_MAIN) {
                frame_state.active_menu = MENU_ALT;
                new_focus = FOCUS_NONE;
            } else {
                engine.step_alt_engine(1, 1);
                pending_revoice = 1;
                edited = 1;
            }
        }
        if (scl[0] & 1u) {
            engine.params.key_minor ^= 1;
            pending_revoice = 1;
            if (tab == TAB_MAIN) new_focus = FOCUS_KEY;
            edited = 1;
        }
    }

    if (edited) {
        engine.sanitize_params();
        if ((old_latch && !engine.params.latch) ||
            (old_alt != engine.params.alt_engine) ||
            (old_bass != engine.params.bass_mode) ||
            (old_bass_slot != engine.params.bass_slot) ||
            (old_lead_slot != engine.params.lead_slot)) {
            pending_cleanup = 1;
            pending_revoice = 1;
        }
    }
    op1f_unmask(was);

    if (new_focus >= 0) {
        frame_state.focus_kind = new_focus;
        frame_state.focus_until_ms = now_ms + (u32)FOCUS_DURATION_MS;
    }
    if (edited) {
        frame_state.dirty = 1;
        frame_state.dirty_since_ms = now_ms;
    }
}

extern "C" void lotus_frame(const Op1fFrame* now) OP1F_NAMED("lotus_frame");
extern "C" void lotus_frame(const Op1fFrame* now) {
    if (now->bytes < (u32)FRAME_LEVEL_4) return;

    if (!frame_state.started) {
        frame_state.started = 1;
        engine.init_defaults();
        if (&op1f_extra_1 != 0 && &op1f_extra_state != 0) {
            frame_state.extras = op1f_extra_state();
        }
        op1f_log(3, LOG_FILE, 1, "lotus: initialized (12 harmonic sets, 288 chords)");
    }

    if (!frame_state.stood) {
        if (op1f_page_stand_in(&op1f_card_lotus, 0, 0)) {
            frame_state.stood = 1;
        }
    }

    // Join Base 59 Extra Sounds when available
    if (!frame_state.extra_joined && &op1f_extra_join != 0) {
        if (op1f_extra_join(&op1f_card_lotus) == 1) {
            frame_state.extra_joined = 1;
        }
    }
    if (frame_state.extras) {
        engine.extra_ready = frame_state.extras->ready ? 1 : 0;
        int lv = frame_state.extras->live;
        if (lv >= 0 && lv < 8) engine.live_sound = lv;
    }
    if (frame_state.extra_joined && &op1f_extra_lost != 0) {
        Op1fExtraLost lost;
        for (int i = 0; i < 4; ++i) {
            if (!op1f_extra_lost(&op1f_card_lotus, &lost)) break;
            ++engine.extra_drops;
        }
    }

    // Handle Level 7 tape load notifications
    if (tape_told) {
        u32 told = tape_told;
        tape_told = 0;
        if (told & ((1u << OP1F_KEPT_LOADED) | (1u << OP1F_KEPT_MADE) | (1u << OP1F_KEPT_START))) {
            if (tape_last_load == (u32)OP1F_KEPT_MADE) {
                tape_last_load = 0;
                u32 was = op1f_mask();
                engine.init_defaults();
                op1f_unmask(was);
            }
            load_from_tape();
            frame_state.wait_tape_load = 0;
        }
    }

    if (frame_state.focus_kind != FOCUS_NONE && (int)(now->ms - frame_state.focus_until_ms) >= 0) {
        frame_state.focus_kind = FOCUS_NONE;
    }

    apply_pending_inputs(now->ms);

    // Debounced Level 7 tape save
    if (frame_state.dirty && (now->ms - frame_state.dirty_since_ms >= (u32)PERSIST_DELAY_MS)) {
        int h = params_hash(engine.params);
        if (h != frame_state.last_saved_hash) {
            encode_params_json(engine.params, frame_state.json_buf, sizeof(frame_state.json_buf));
            int res = op1f_value_set(&op1f_card_lotus, OP1F_KEEP_TAPE, 0, KEEP_KEY, frame_state.json_buf);
            if (res == 0) {
                frame_state.last_saved_hash = h;
                frame_state.dirty = 0;
                frame_state.wait_tape_load = 0;
            } else if (res == OP1F_NOT_NOW) {
                frame_state.wait_tape_load = 1; // Silent retry next frame on tape switch
            } else {
                frame_state.dirty = 0;
            }
        } else {
            frame_state.dirty = 0;
        }
    }

    // Render 480x224 canvas when our stand-in page is active
    if (now->page == &op1f_card_lotus && now->canvas != 0) {
        LotusVisualState vis;
        u32 was = op1f_mask();
        engine.seq_covered = (shown_how & (u32)OP1F_SHOWN_COVERED) ? 1 : 0;
        engine.snapshot_visual(vis);
        op1f_unmask(was);
        vis.focus_kind = frame_state.focus_kind;
        vis.active_menu = frame_state.active_menu;
        vis.shift_held = now->shift ? 1 : 0;

        LotusPainter painter;
        painter.ctx = now->canvas;
        painter.box = paint_box;
        painter.line = paint_line;
        painter.text = paint_text;
        render_lotus_ui(painter, vis);
    }
}
