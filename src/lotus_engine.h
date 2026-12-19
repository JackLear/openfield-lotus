#ifndef LOTUS_ENGINE_H
#define LOTUS_ENGINE_H

#include "lotus_theory.h"

typedef unsigned char u8;
typedef unsigned int u32;

enum {
    PERF_BLOCK = 0,
    PERF_STRUM_DN = 1,
    PERF_STRUM_UP = 2,
    PERF_STRUM_UD = 3,
    PERF_STRUM_ALT = 4,
    PERF_HARP_UP = 5,
    PERF_HARP_DN = 6,
    PERF_HARP_UD = 7,
    PERF_ARP_UP = 8,
    PERF_ARP_DN = 9,
    PERF_ARP_UD = 10,
    PERF_PULSE = 11,
    PERF_COUNT = 12
};

enum {
    RH_BANK_B = 0,
    RH_MELODY = 1,
    RH_SCALE  = 2,
    RH_COUNT  = 3
};

enum {
    TAB_MAIN = 0,
    TAB_MAP = 1,
    TAB_FEEL = 2,
    TAB_BASS = 3,
    TAB_INST = 3,
    TAB_MIX = 3,
    TAB_COUNT = 4
};

enum {
    ALT_OFF  = 0,
    ALT_BASS = 1,
    ALT_LEAD = 2,
    ALT_BOTH = 3,
    ALT_COUNT = 4
};

enum {
    MENU_NONE = 0,
    MENU_ALT  = 1
};

enum {
    FOCUS_NONE    = 0,
    FOCUS_KEY     = 1,
    FOCUS_SET     = 2,
    FOCUS_VOICING = 3,
    FOCUS_PERFORM = 4,
    FOCUS_ALT     = 5,
    FOCUS_COUNT   = 6
};

// Consume 1 encoder detent to wake a focus overlay on T1 MAIN without editing.
static inline int consume_wake_step(int tab, int cur_focus, int target_focus, int& step) {
    if (step == 0) return 0;
    if (tab == TAB_MAIN && cur_focus != target_focus) {
        step = (step > 0) ? (step - 1) : (step + 1);
    }
    return 1;
}

enum {
    RATE_COUNT = 7,
    LOTUS_QUEUE_CAP = 48,
    LOTUS_HELD_SLOTS = 96,
    LOTUS_HELD_OFFSET = 32,
    LOTUS_MAX_OPS = 48
};

static const char* const LOTUS_PERF_NAMES[PERF_COUNT] = {
    "BLOCK", "STRUM v", "STRUM ^", "STRUM ^v", "STRUM ~",
    "HARP ^", "HARP v", "HARP ^v", "ARP ^", "ARP v", "ARP ^v", "PULSE"
};

static const char* const LOTUS_RH_NAMES[RH_COUNT] = {
    "24-CHORD", "MELODY", "SCALE"
};

static const char* const LOTUS_ALT_NAMES[ALT_COUNT] = {
    "OFF", "BASS", "LEAD", "B+L"
};

static const char* const LOTUS_BASS_NAMES[BASS_MODE_COUNT] = {
    "SLASH", "ROOT", "SUB", "PEDAL", "SOLO"
};

static const u32 LOTUS_STRUM_GAPS[RATE_COUNT] = { 2, 4, 6, 10, 16, 24, 36 };
static const u32 LOTUS_HARP_GAPS[RATE_COUNT]  = { 2, 3, 5, 8, 12, 18, 24 };
static const u32 LOTUS_ARP_GAPS[RATE_COUNT]   = { 6, 12, 16, 24, 32, 48, 96 };
static const char* const LOTUS_GAP_LABELS[RATE_COUNT] = {
    "XS", "S", "M", "M+", "L", "XL", "WIDE"
};
static const char* const LOTUS_RATE_LABELS[RATE_COUNT] = {
    "1/64", "1/32", "1/16T", "1/16", "1/8T", "1/8", "1/4"
};

struct LotusParams {
    int key;        // 0..11 (F..B via chromatic root C=0..B=11)
    int key_minor;  // 0=MAJ, 1=MIN
    int set_idx;    // 0..11
    int voicing;    // 0..5 classic voicings (CLOSE, INV 1, INV 2, DROP 2, WIDE, HIGH)
    int chord_notes;// 0=SET default, 3..8 notes in chord voicing
    int smart_lead; // 0=FIXED, 1=AUTO voice-lead
    int perform;    // 0..11
    int rate_idx;   // 0..6
    int slop;       // 0..100 (edited in FEEL tab only)
    int alt_engine; // 0=OFF, 1=BASS, 2=LEAD (mutually exclusive extra sound engine)
    int bass_mode;  // 0..4 (SLASH, ROOT, SUB, PEDAL, SOLO)
    int bass_slot;  // 0=SAME (live synth), 1..8=Synth Patch 1..8 (extra when != live_sound, else live synth)
    int lead_slot;  // 0=SAME (live synth), 1..8=Synth Patch 1..8 for right-hand sound
    int rh_mode;    // 0..2 (24-CHORD, MELODY, SCALE)
    int latch;      // 0..1
    int active_tab; // 0..3
};

struct LotusVisualState {
    int seq_on;
    int seq_covered;
    int key;
    int key_minor;
    int set_idx;
    int voicing;
    int chord_notes;
    int smart_lead;
    int perform;
    int rate_idx;
    int slop;
    int alt_engine;
    int bass_mode;
    int bass_slot;
    int lead_slot;
    int live_sound; // 0..7 active synth patch on OP-1F
    int extra_ready;
    int extra_drops;
    int rh_mode;
    int latch;
    int master_octave;
    int active_tab;
    int active_menu; // MENU_NONE / MENU_LEAD / MENU_BASS
    int focus_kind;
    int shift_held;

    int has_chord;
    int last_chord_idx; // 0..23
    int last_bank;      // 0=A, 1=B
    int active_pitches[LOTUS_MAX_CHORD_VOICES];
    int active_count;
    int preview_pitches[LOTUS_MAX_CHORD_VOICES];
    int preview_count;
    int prev_pitches[LOTUS_MAX_CHORD_VOICES];
    int prev_count;
    int spark_age[LOTUS_MAX_CHORD_VOICES]; // 0 = just fired, fades up to 16
    int bass_pitch;
    int bass_active;
    int active_voice_count;
    u32 held_key_mask; // bits 0..23 for OP-1 Field keys F..E x2
    u32 tempo_x100;
    int clock_source;
    int last_melody_pitch;
    int last_melody_key;
    char chord_name[24];
    char roman[10];
    int chord_role;
};

enum {
    OP_NOTE_ON = 1,
    OP_NOTE_OFF = 2,
    OP_EXTRA_ON = 3,
    OP_EXTRA_OFF = 4,
    OP_EXTRA_STOP = 5
};

struct LotusOp {
    u8 kind;
    u8 slot; // 0..7 for extra sound
    u8 note;
    u8 vel;
};

struct LotusOpBuffer {
    LotusOp ops[LOTUS_MAX_OPS];
    int count;

    void clear() { count = 0; }
    void push(u8 kind, u8 slot, u8 note, u8 vel) {
        if (count >= LOTUS_MAX_OPS) return;
        ops[count].kind = kind;
        ops[count].slot = slot;
        ops[count].note = note;
        ops[count].vel = vel;
        ++count;
    }
};

struct ScheduledEvent {
    u8 used;
    u8 is_off;
    u8 pitch;
    u8 vel;
    u32 due_tick;
};

struct HeldSlot {
    u8 state; // 0=free, 1=chord, 2=melody, 3=retrig
    u8 melody_pitch;
    u8 melody_is_extra;
    u8 melody_extra_slot;
    u8 chord_idx;
};

class LotusEngine {
public:
    LotusParams params;
    int seq_on;
    int seq_covered;
    int live_sound; // 0..7 active synth patch on OP-1F
    int extra_ready;
    int extra_drops;
    int master_octave; // Follows OP-1F master synth keyboard octave (-3..+3)
    u32 tempo_x100;
    int clock_source;

private:
    u8 synth_active_[128];
    int voice_fifo_[LOTUS_MAX_SYNTH_VOICES];
    int voice_fifo_count_;

    int bass_sounding_;
    int bass_pitch_;
    int bass_is_extra_;
    int bass_extra_slot_; // 0..7
    int saved_alt_engine_;

    int active_chord_pitches_[LOTUS_MAX_CHORD_VOICES];
    int active_chord_count_;
    int prev_chord_pitches_[LOTUS_MAX_CHORD_VOICES];
    int prev_chord_count_;
    int spark_age_[LOTUS_MAX_CHORD_VOICES];

    int has_chord_;
    int last_chord_idx_;
    int last_bank_;
    int last_melody_pitch_;
    int last_melody_key_;
    int strum_dir_flip_;
    int arp_step_;
    int arp_dir_;
    int saved_slop_;
    u32 last_vel_;
    u32 cur_tick_;
    u32 next_arp_tick_;
    u32 rng_;

    ScheduledEvent queue_[LOTUS_QUEUE_CAP];
    HeldSlot held_[2][LOTUS_HELD_SLOTS];
    u32 held_key_mask_;

public:
    void init_defaults() {
        params.key = 0;         // C
        params.key_minor = 0;   // MAJ
        params.set_idx = 0;     // PSYCH POP
        params.voicing = VOI_CLOSE; // Root position classic voicing
        params.chord_notes = LOTUS_CHORD_NOTES_SET; // 0=SET default (chord-set natural count), 3..8 override
        params.smart_lead = 0;  // FIXED voicing (toggle AUTO for voice-leading)
        params.perform = PERF_STRUM_DN;
        params.rate_idx = 2;    // M / 1/16T
        params.slop = 25;       // 25% (FEEL tab)
        params.alt_engine = ALT_BASS; // Mutually exclusive extra engine: OFF / BASS / LEAD
        params.bass_mode = BASS_SLASH;
        params.bass_slot = 8;   // 0=OFF, 1..8=Synth Patch 1..8
        params.lead_slot = 2;   // 0=OFF (live synth), 1..8=Synth Patch 1..8
        params.rh_mode = RH_BANK_B;
        params.latch = 0;
        params.active_tab = TAB_MAIN;

        seq_on = 0;
        seq_covered = 0;
        live_sound = 0;
        extra_ready = 0;
        extra_drops = 0;
        master_octave = 0;
        tempo_x100 = 12000;
        clock_source = 0;
        rng_ = 0x13579bdfu;
        saved_alt_engine_ = ALT_BASS;
        reset_runtime_only();
    }

    void reset_runtime_only() {
        for (int i = 0; i < 128; ++i) synth_active_[i] = 0;
        voice_fifo_count_ = 0;
        for (int i = 0; i < LOTUS_MAX_SYNTH_VOICES; ++i) voice_fifo_[i] = 0;
        bass_sounding_ = 0;
        bass_pitch_ = 0;
        bass_is_extra_ = 0;
        bass_extra_slot_ = 0;
        active_chord_count_ = 0;
        prev_chord_count_ = 0;
        for (int i = 0; i < LOTUS_MAX_CHORD_VOICES; ++i) {
            active_chord_pitches_[i] = 0;
            prev_chord_pitches_[i] = 0;
            spark_age_[i] = 16;
        }
        has_chord_ = 0;
        last_chord_idx_ = 7; // Key C (Home)
        last_bank_ = 0;
        last_melody_pitch_ = -1;
        last_melody_key_ = -1;
        strum_dir_flip_ = 0;
        arp_step_ = 0;
        arp_dir_ = 1;
        saved_slop_ = 55;
        last_vel_ = 100;
        cur_tick_ = 0;
        next_arp_tick_ = 0;
        held_key_mask_ = 0;
        for (int i = 0; i < LOTUS_QUEUE_CAP; ++i) queue_[i].used = 0;
        for (int s = 0; s < 2; ++s) {
            for (int k = 0; k < LOTUS_HELD_SLOTS; ++k) {
                held_[s][k].state = 0;
                held_[s][k].melody_pitch = 0;
                held_[s][k].melody_is_extra = 0;
                held_[s][k].melody_extra_slot = 0;
                held_[s][k].chord_idx = 0;
            }
        }
    }

    void sanitize_params() {
        params.key = mod12(params.key);
        params.key_minor = params.key_minor ? 1 : 0;
        params.set_idx = mod12(params.set_idx);
        params.voicing = clamp_i(params.voicing, 0, VOI_COUNT - 1);
        if (params.chord_notes <= 0) params.chord_notes = LOTUS_CHORD_NOTES_SET;
        else params.chord_notes = clamp_i(params.chord_notes, LOTUS_CHORD_NOTES_MIN, LOTUS_CHORD_NOTES_MAX);
        params.smart_lead = params.smart_lead ? 1 : 0;
        params.perform = clamp_i(params.perform, 0, PERF_COUNT - 1);
        params.rate_idx = clamp_i(params.rate_idx, 0, RATE_COUNT - 1);
        params.slop = clamp_i(params.slop, 0, 100);
        params.alt_engine = clamp_i(params.alt_engine, 0, ALT_COUNT - 1);
        if (params.alt_engine != ALT_OFF) saved_alt_engine_ = params.alt_engine;
        params.bass_mode = clamp_i(params.bass_mode, 0, BASS_MODE_COUNT - 1);
        params.bass_slot = clamp_i(params.bass_slot, 0, 8);
        params.lead_slot = clamp_i(params.lead_slot, 0, 8);
        params.rh_mode = clamp_i(params.rh_mode, 0, RH_COUNT - 1);
        params.latch = params.latch ? 1 : 0;
        params.active_tab = clamp_i(params.active_tab, 0, TAB_COUNT - 1);
    }

    int lead_slot_for_engine() const {
        return (params.alt_engine == ALT_BOTH) ? params.bass_slot : params.lead_slot;
    }

    int bass_enabled() const {
        return (params.alt_engine == ALT_BASS || params.alt_engine == ALT_BOTH) ? 1 : 0;
    }

    int bass_uses_extra() const {
        return (bass_enabled() && params.bass_slot > 0 && extra_ready && (params.bass_slot - 1) != live_sound) ? 1 : 0;
    }

    int lead_uses_extra() const {
        int ls = lead_slot_for_engine();
        return ((params.alt_engine == ALT_LEAD || params.alt_engine == ALT_BOTH) && ls > 0 && extra_ready && (ls - 1) != live_sound) ? 1 : 0;
    }

    int max_live_chord_voices() const {
        if (bass_enabled() && params.bass_mode == BASS_SOLO) return 0;
        int cap = LOTUS_MAX_SYNTH_VOICES;
        if (bass_enabled() && !bass_uses_extra()) --cap;
        return cap < 1 ? 1 : cap;
    }

    // Legacy compatibility helper for callers expecting max_chord_voices()
    int max_chord_voices() const {
        if (bass_enabled() && params.bass_mode == BASS_SOLO) return 0;
        if (params.chord_notes <= 0) return LOTUS_CHORD_NOTES_SET;
        return clamp_i(params.chord_notes, LOTUS_CHORD_NOTES_MIN, LOTUS_CHORD_NOTES_MAX);
    }

    void step_chord_notes(int delta) {
        if (delta == 0) return;
        static const int STEPS[7] = { 0, 3, 4, 5, 6, 7, 8 };
        int idx = 0;
        if (params.chord_notes > 0) {
            idx = clamp_i(params.chord_notes, LOTUS_CHORD_NOTES_MIN, LOTUS_CHORD_NOTES_MAX) - 2;
        }
        idx = clamp_i(idx + delta, 0, 6);
        params.chord_notes = STEPS[idx];
    }

    void step_key_24(int delta) {
        int idx = (params.key << 1) | (params.key_minor ? 1 : 0);
        idx += delta;
        while (idx < 0) idx += 24;
        while (idx >= 24) idx -= 24;
        params.key = idx >> 1;
        params.key_minor = idx & 1;
    }

    void step_voicing(int delta) {
        if (delta == 0) return;
        params.voicing = clamp_i(params.voicing + delta, 0, VOI_COUNT - 1);
    }

    void step_alt_engine(int delta, int wrap) {
        if (delta == 0) return;
        int next = params.alt_engine + delta;
        if (wrap) {
            while (next < 0) next += ALT_COUNT;
            while (next >= ALT_COUNT) next -= ALT_COUNT;
        } else {
            next = clamp_i(next, 0, ALT_COUNT - 1);
        }
        params.alt_engine = next;
        if (next != ALT_OFF) saved_alt_engine_ = next;
    }

    void step_bass_slot(int delta) {
        if (delta == 0) return;
        int next = clamp_i(params.bass_slot, 0, 8) + delta;
        while (next < 0) next += 9;
        while (next >= 9) next -= 9;
        params.bass_slot = next;
    }

    void step_lead_slot(int delta) {
        if (delta == 0) return;
        int next = clamp_i(params.lead_slot, 0, 8) + delta;
        while (next < 0) next += 9;
        while (next >= 9) next -= 9;
        params.lead_slot = next;
    }

    void step_active_alt_slot(int delta) {
        if (delta == 0) return;
        if (params.alt_engine == ALT_OFF) {
            params.alt_engine = (saved_alt_engine_ != ALT_OFF) ? saved_alt_engine_ : ALT_BASS;
        }
        if (params.alt_engine == ALT_BASS || params.alt_engine == ALT_BOTH) {
            step_bass_slot(delta);
        } else if (params.alt_engine == ALT_LEAD) {
            step_lead_slot(delta);
        }
    }

    void step_rh_mode(int delta) {
        if (delta == 0) return;
        int rh = params.rh_mode + delta;
        while (rh < 0) rh += RH_COUNT;
        while (rh >= RH_COUNT) rh -= RH_COUNT;
        params.rh_mode = rh;
    }

    void step_bass_mode(int delta) {
        if (delta == 0) return;
        int s = clamp_i(params.bass_mode, 0, BASS_MODE_COUNT - 1) + delta;
        while (s < 0) s += BASS_MODE_COUNT;
        while (s >= BASS_MODE_COUNT) s -= BASS_MODE_COUNT;
        params.bass_mode = s;
    }

    void shift_octave_history(int semitones) {
        if (semitones == 0) return;
        for (int i = 0; i < prev_chord_count_; ++i) {
            prev_chord_pitches_[i] = clamp_i(prev_chord_pitches_[i] + semitones, 24, 108);
        }
        for (int i = 0; i < active_chord_count_; ++i) {
            active_chord_pitches_[i] = clamp_i(active_chord_pitches_[i] + semitones, 24, 108);
        }
    }

    void on_master_octave_step(int steps, LotusOpBuffer& out) {
        if (steps == 0) return;
        int next = clamp_i(master_octave + steps, LOTUS_OCT_MIN, LOTUS_OCT_MAX);
        int delta = next - master_octave;
        if (delta == 0) return;
        master_octave = next;
        shift_octave_history(delta * 12);
        revoice_active_chord(out);
    }

    void revoice_active_chord(LotusOpBuffer& out) {
        if (!has_chord_) return;
        if (count_held_chords() > 0 || params.latch) {
            trigger_chord(last_chord_idx_, (int)last_vel_, params.voicing, out);
        }
    }

    int count_active_synth_notes() const {
        int c = 0;
        for (int i = 0; i < 128; ++i) {
            if (synth_active_[i]) ++c;
        }
        return c;
    }

    int count_held_chords() const {
        int c = 0;
        for (int s = 0; s < 2; ++s) {
            for (int k = 0; k < LOTUS_HELD_SLOTS; ++k) {
                if (held_[s][k].state == 1) ++c;
            }
        }
        return c;
    }

    void on_run(int running, LotusOpBuffer& out) {
        seq_on = running ? 1 : 0;
        stop_all_notes(out);
        if (!running) {
            has_chord_ = 0;
        }
    }

    // Stop all sounding synth + bass notes cleanly (called on run_stop or release).
    void stop_all_notes(LotusOpBuffer& out) {
        for (int i = 0; i < LOTUS_QUEUE_CAP; ++i) queue_[i].used = 0;
        for (int i = 0; i < 128; ++i) {
            if (synth_active_[i]) {
                synth_active_[i] = 0;
                out.push(OP_NOTE_OFF, 0, (u8)i, 0);
            }
        }
        voice_fifo_count_ = 0;
        stop_bass(out);
        for (int s = 0; s < 2; ++s) {
            for (int k = 0; k < LOTUS_HELD_SLOTS; ++k) {
                HeldSlot& hs = held_[s][k];
                if (hs.state == 2 && hs.melody_is_extra) {
                    u8 mp = hs.melody_pitch;
                    u8 ms = hs.melody_extra_slot;
                    hs.state = 0;
                    if (!any_melody_holds(1, ms, mp)) {
                        out.push(OP_EXTRA_OFF, ms, mp, 0);
                    }
                } else {
                    hs.state = 0;
                }
            }
        }
        held_key_mask_ = 0;
        last_melody_pitch_ = -1;
        last_melody_key_ = -1;
    }

    void stop_chords_and_bass_only(LotusOpBuffer& out) {
        for (int i = 0; i < LOTUS_QUEUE_CAP; ++i) queue_[i].used = 0;
        for (int i = 0; i < voice_fifo_count_; ++i) {
            int p = voice_fifo_[i];
            if (p >= 0 && p < 128 && synth_active_[p]) {
                synth_active_[p] = 0;
                out.push(OP_NOTE_OFF, 0, (u8)p, 0);
            }
        }
        voice_fifo_count_ = 0;
        stop_bass(out);
    }

    void on_latch_toggled(int new_latch, LotusOpBuffer& out) {
        params.latch = new_latch ? 1 : 0;
        if (!params.latch && count_held_chords() == 0) {
            stop_chords_and_bass_only(out);
        }
    }

    void on_alt_engine_changed(LotusOpBuffer& out) {
        if (!bass_enabled() && bass_sounding_) {
            stop_bass(out);
        }
        int cleared_extra = 0;
        int lead_ok = (params.alt_engine == ALT_LEAD || params.alt_engine == ALT_BOTH);
        int lead_ex_slot = clamp_i(lead_slot_for_engine() - 1, 0, 7);
        for (int s = 0; s < 2; ++s) {
            for (int k = 0; k < LOTUS_HELD_SLOTS; ++k) {
                HeldSlot& hs = held_[s][k];
                if (hs.state == 2 && hs.melody_is_extra) {
                    if (!lead_ok || hs.melody_extra_slot != (u8)lead_ex_slot) {
                        out.push(OP_EXTRA_OFF, hs.melody_extra_slot, hs.melody_pitch, 0);
                        hs.melody_is_extra = 0;
                        hs.state = 0;
                        cleared_extra = 1;
                    }
                }
            }
        }
        if (params.alt_engine != ALT_BASS && params.alt_engine != ALT_BOTH && bass_sounding_ && bass_is_extra_) {
            stop_bass(out);
            cleared_extra = 1;
        }
        if (params.alt_engine == ALT_OFF || cleared_extra) {
            out.push(OP_EXTRA_STOP, 0, 0, 0);
        }
    }

    void toggle_tight_sloppy() {
        if (params.slop > 0) {
            saved_slop_ = params.slop;
            params.slop = 0;
        } else {
            params.slop = (saved_slop_ > 0) ? saved_slop_ : 55;
        }
    }

    u32 current_strum_gap() const {
        return LOTUS_STRUM_GAPS[clamp_i(params.rate_idx, 0, RATE_COUNT - 1)];
    }

    u32 current_harp_gap() const {
        return LOTUS_HARP_GAPS[clamp_i(params.rate_idx, 0, RATE_COUNT - 1)];
    }

    u32 current_arp_gap() const {
        return LOTUS_ARP_GAPS[clamp_i(params.rate_idx, 0, RATE_COUNT - 1)];
    }

    // Handle a key event (`from_midi`: 0=OP1F keys, 1=MIDI; `key_idx`: OP1F 0..23 or MIDI note - 53).
    // Returns 1 if consumed by lotus, 0 to pass through to stock synth.
    int on_key(int is_down, int from_midi, int key_idx, int note_in, int velocity, LotusOpBuffer& out) {
        int slot_idx = key_idx + LOTUS_HELD_OFFSET;
        if (slot_idx < 0 || slot_idx >= LOTUS_HELD_SLOTS) return 0;
        int src = from_midi ? 1 : 0;

        if (!is_down) {
            HeldSlot& hs = held_[src][slot_idx];
            u8 st = hs.state;
            u8 mel_p = hs.melody_pitch;
            u8 mel_ex = hs.melody_is_extra;
            u8 mel_slot = hs.melody_extra_slot;
            hs.state = 0;
            if (!from_midi && key_idx >= 0 && key_idx < 24) {
                held_key_mask_ &= ~(1u << key_idx);
            }
            if (st == 0) return 0;

            if (st == 2) {
                // Melody note release on the exact patch it started on
                if (mel_ex) {
                    if (!any_melody_holds(1, mel_slot, mel_p) &&
                        !bass_holds(1, mel_slot, mel_p)) {
                        out.push(OP_EXTRA_OFF, mel_slot, mel_p, 0);
                    }
                } else {
                    if (!any_melody_holds(0, 0, mel_p) &&
                        !bass_holds(0, 0, mel_p) &&
                        mel_p < 128 && synth_active_[mel_p]) {
                        synth_active_[mel_p] = 0;
                        out.push(OP_NOTE_OFF, 0, mel_p, 0);
                    }
                }
                return 1;
            }
            if (st == 1) {
                if (!params.latch && count_held_chords() == 0) {
                    stop_chords_and_bass_only(out);
                }
                return 1;
            }
            return 1;
        }

        // Key-down
        if (velocity <= 0) velocity = 1;
        if (velocity > 127) velocity = 127;

        // Clean any previous un-released slot on same key
        if (held_[src][slot_idx].state == 2) {
            u8 old_m = held_[src][slot_idx].melody_pitch;
            u8 old_ex = held_[src][slot_idx].melody_is_extra;
            u8 old_slot = held_[src][slot_idx].melody_extra_slot;
            held_[src][slot_idx].state = 0;
            if (old_ex) {
                if (!any_melody_holds(1, old_slot, old_m) &&
                    !bass_holds(1, old_slot, old_m)) {
                    out.push(OP_EXTRA_OFF, old_slot, old_m, 0);
                }
            } else if (!any_melody_holds(0, 0, old_m) &&
                       !bass_holds(0, 0, old_m) &&
                       old_m < 128 && synth_active_[old_m]) {
                synth_active_[old_m] = 0;
                out.push(OP_NOTE_OFF, 0, old_m, 0);
            }
        }

        if (!from_midi && key_idx >= 0 && key_idx < 24) {
            held_key_mask_ |= (1u << key_idx);
            int detected_oct = clamp_i(div12_floor(note_in - (53 + key_idx)), LOTUS_OCT_MIN, LOTUS_OCT_MAX);
            if (detected_oct != master_octave) {
                int delta = detected_oct - master_octave;
                master_octave = detected_oct;
                shift_octave_history(delta * 12);
            }
        }

        // Map key_idx to keyboard half:
        // Keys 0..11 => Bank A. Keys 12..23 => Bank B / Melody / Scale depending on rh_mode.
        int norm_key = key_idx;
        if (norm_key < 0 || norm_key >= 24) {
            // Out-of-range external MIDI note: fold mod 12 into Bank A (or Bank B if above E5)
            int m12 = mod12(note_in - 53);
            norm_key = (note_in >= 65) ? (12 + m12) : m12;
        }

        if (norm_key >= 12 && (params.rh_mode == RH_MELODY || params.rh_mode == RH_SCALE)) {
            int rh = norm_key - 12;
            int mel = 60;
            if (params.rh_mode == RH_SCALE) {
                mel = compute_scale_note(params.set_idx, params.key, params.key_minor, rh, master_octave);
            } else {
                LotusResolvedChord rc;
                resolve_chord(LOTUS_SETS[params.set_idx], has_chord_ ? last_chord_idx_ : 7, params.key_minor, rc);
                mel = compute_melody_note(rc, params.key, params.key_minor, rh, master_octave);
            }
            int use_extra = lead_uses_extra();
            u8 slot = (u8)clamp_i(lead_slot_for_engine() - 1, 0, 7);

            if (use_extra && (bass_holds(1, slot, (u8)mel) || any_melody_holds(1, slot, (u8)mel))) {
                out.push(OP_EXTRA_OFF, slot, (u8)mel, 0);
            }

            held_[src][slot_idx].state = 2;
            held_[src][slot_idx].melody_pitch = (u8)mel;
            held_[src][slot_idx].melody_is_extra = (u8)use_extra;
            held_[src][slot_idx].melody_extra_slot = slot;
            last_melody_pitch_ = mel;
            last_melody_key_ = rh;

            if (use_extra) {
                out.push(OP_EXTRA_ON, slot, (u8)mel, (u8)velocity);
            } else {
                if (synth_active_[mel]) {
                    synth_active_[mel] = 0;
                    out.push(OP_NOTE_OFF, 0, (u8)mel, 0);
                }
                if (count_active_synth_notes() >= LOTUS_MAX_SYNTH_VOICES && voice_fifo_count_ > 0) {
                    retire_oldest_chord_voice(out);
                }
                synth_active_[mel] = 1;
                out.push(OP_NOTE_ON, 0, (u8)mel, (u8)velocity);
            }
            return 1;
        }

        int chord_idx = (norm_key >= 12 && params.rh_mode == RH_BANK_B) ? norm_key : mod12(norm_key);
        held_[src][slot_idx].state = 1;
        held_[src][slot_idx].chord_idx = (u8)chord_idx;
        trigger_chord(chord_idx, velocity, params.voicing, out);
        return 1;
    }

    void on_tick(u32 tick_count, u32 tempo, int clk_src, LotusOpBuffer& out) {
        cur_tick_ = tick_count;
        tempo_x100 = tempo;
        clock_source = clk_src;

        for (int i = 0; i < LOTUS_MAX_CHORD_VOICES; ++i) {
            if (spark_age_[i] < 16) ++spark_age_[i];
        }

        // Drain scheduled strum/harp/slop note events due on or before cur_tick_.
        for (int i = 0; i < LOTUS_QUEUE_CAP; ++i) {
            ScheduledEvent& ev = queue_[i];
            if (!ev.used) continue;
            if ((int)(cur_tick_ - ev.due_tick) < 0) continue;
            ev.used = 0;
            if (ev.is_off) {
                emit_chord_note_off(ev.pitch, out);
            } else {
                emit_chord_note_on(ev.pitch, ev.vel, out);
            }
        }

        // Periodic ARP / PULSE retriggering while a chord is active & held (or latched)
        if ((params.perform == PERF_ARP_UP || params.perform == PERF_ARP_DN ||
             params.perform == PERF_ARP_UD || params.perform == PERF_PULSE) &&
            has_chord_ && active_chord_count_ > 0 &&
            (count_held_chords() > 0 || params.latch)) {
            if ((int)(cur_tick_ - next_arp_tick_) >= 0) {
                u32 step_ticks = current_arp_gap();
                next_arp_tick_ = cur_tick_ + step_ticks;
                u32 gate = step_ticks > 2 ? (step_ticks - (step_ticks >> 2)) : 1;
                if (params.perform == PERF_ARP_UP || params.perform == PERF_ARP_DN || params.perform == PERF_ARP_UD) {
                    if (arp_step_ < 0 || arp_step_ >= active_chord_count_) arp_step_ = 0;
                    int p = active_chord_pitches_[arp_step_];
                    int v = humanize_velocity((int)last_vel_);
                    u32 max_jit = step_ticks > 2u ? (step_ticks >> 1) : 0u;
                    u32 jit = humanize_tick_offset_cap(max_jit);
                    u32 max_gate = (step_ticks > jit + 1u) ? (step_ticks - jit - 1u) : 1u;
                    u32 n_gate = gate < max_gate ? gate : max_gate;
                    if (jit == 0) emit_chord_note_on(p, v, out);
                    else schedule_event(cur_tick_ + jit, p, v, 0);
                    schedule_event(cur_tick_ + jit + n_gate, p, 0, 1);
                    if (active_chord_count_ > 1) {
                        if (params.perform == PERF_ARP_UP) {
                            if (++arp_step_ >= active_chord_count_) arp_step_ = 0;
                        } else if (params.perform == PERF_ARP_DN) {
                            if (--arp_step_ < 0) arp_step_ = active_chord_count_ - 1;
                        } else {
                            arp_step_ += arp_dir_;
                            if (arp_step_ >= active_chord_count_ - 1) {
                                arp_step_ = active_chord_count_ - 1;
                                arp_dir_ = -1;
                            } else if (arp_step_ <= 0) {
                                arp_step_ = 0;
                                arp_dir_ = 1;
                            }
                        }
                    }
                } else {
                    // PULSE: rhythmic chord re-articulation with clock-locked micro-timing slop
                    stop_chords_only_keep_bass(out);
                    int cap = max_live_chord_voices();
                    int n_pulse = active_chord_count_ < cap ? active_chord_count_ : cap;
                    if (n_pulse > 0) {
                        u32 max_jit = step_ticks > 3u ? (step_ticks >> 2) : 0u;
                        u32 offs[LOTUS_MAX_CHORD_VOICES];
                        u32 min_off = 0xffffffffu;
                        for (int i = 0; i < n_pulse; ++i) {
                            offs[i] = humanize_tick_offset_cap(max_jit);
                            if (offs[i] < min_off) min_off = offs[i];
                        }
                        for (int i = 0; i < n_pulse; ++i) {
                            u32 delay = offs[i] - min_off;
                            u32 max_gate = (step_ticks > delay + 1u) ? (step_ticks - delay - 1u) : 1u;
                            u32 n_gate = gate < max_gate ? gate : max_gate;
                            int p = active_chord_pitches_[i];
                            int v = humanize_velocity((int)last_vel_);
                            if (delay == 0) emit_chord_note_on(p, v, out);
                            else schedule_event(cur_tick_ + delay, p, v, 0);
                            schedule_event(cur_tick_ + delay + n_gate, p, 0, 1);
                        }
                    }
                }
            }
        }
    }

    void snapshot_visual(LotusVisualState& vis) const {
        vis.seq_on = seq_on;
        vis.seq_covered = seq_covered;
        vis.key = params.key;
        vis.key_minor = params.key_minor;
        vis.set_idx = params.set_idx;
        vis.voicing = params.voicing;
        vis.chord_notes = params.chord_notes;
        vis.smart_lead = params.smart_lead;
        vis.perform = params.perform;
        vis.rate_idx = params.rate_idx;
        vis.slop = params.slop;
        vis.alt_engine = params.alt_engine;
        vis.bass_mode = params.bass_mode;
        vis.bass_slot = params.bass_slot;
        vis.lead_slot = params.lead_slot;
        vis.live_sound = live_sound;
        vis.extra_ready = extra_ready;
        vis.extra_drops = extra_drops;
        vis.rh_mode = params.rh_mode;
        vis.latch = params.latch;
        vis.master_octave = master_octave;
        vis.active_tab = params.active_tab;
        vis.active_menu = MENU_NONE;
        vis.focus_kind = FOCUS_NONE;
        vis.shift_held = 0;

        vis.has_chord = has_chord_;
        vis.last_chord_idx = last_chord_idx_;
        vis.last_bank = last_bank_;
        vis.active_count = active_chord_count_;
        vis.prev_count = prev_chord_count_;
        for (int i = 0; i < LOTUS_MAX_CHORD_VOICES; ++i) {
            vis.active_pitches[i] = active_chord_pitches_[i];
            vis.preview_pitches[i] = 0;
            vis.prev_pitches[i] = prev_chord_pitches_[i];
            vis.spark_age[i] = spark_age_[i];
        }
        vis.bass_pitch = bass_pitch_;
        vis.bass_active = bass_sounding_;
        vis.active_voice_count = count_active_synth_notes();
        vis.held_key_mask = held_key_mask_;
        vis.tempo_x100 = tempo_x100;
        vis.clock_source = clock_source;
        vis.last_melody_pitch = last_melody_pitch_;
        vis.last_melody_key = last_melody_key_;

        LotusResolvedChord rc;
        resolve_chord(LOTUS_SETS[params.set_idx], clamp_i(last_chord_idx_, 0, LOTUS_SET_CHORDS - 1), params.key_minor, rc);
        format_chord_name(rc, params.key, vis.chord_name, sizeof(vis.chord_name));
        int pos = 0;
        pos = str_append(vis.roman, pos, sizeof(vis.roman), rc.roman);
        vis.chord_role = rc.role;

        if (has_chord_ && active_chord_count_ > 0) {
            vis.preview_count = active_chord_count_;
            for (int i = 0; i < active_chord_count_; ++i) {
                vis.preview_pitches[i] = active_chord_pitches_[i];
            }
        } else {
            int pnotes[LOTUS_MAX_CHORD_VOICES];
            int pc = build_voicing(rc, params.key, params.voicing, 0, master_octave,
                                   clamp_i(params.chord_notes, LOTUS_CHORD_NOTES_MIN, LOTUS_CHORD_NOTES_MAX),
                                   0, 0, pnotes);
            vis.preview_count = pc;
            for (int i = 0; i < pc; ++i) vis.preview_pitches[i] = pnotes[i];
        }
    }

private:
    u32 next_rng() {
        u32 x = rng_;
        x ^= x << 13;
        x ^= x >> 17;
        x ^= x << 5;
        rng_ = x;
        return x;
    }

    int humanize_velocity(int base_vel) {
        if (params.slop <= 0) return clamp_i(base_vel, 1, 127);
        u32 r = next_rng();
        int mag = (params.slop >> 2) + 1; // up to ~25 velocity swing at 100% slop
        int signed_offset = (int)(r & 31u) - 16;
        // Scale by slop/100 approximated via (signed_offset * mag) >> 4
        int delta = (signed_offset * mag) >> 4;
        return clamp_i(base_vel + delta, 16, 127);
    }

    u32 slop_max_ticks() const {
        if (params.slop <= 0) return 0u;
        // Map 5% -> 1 tick, 25% -> 6 ticks (~31 ms), 50% -> 12, 100% -> 24 (~125 ms at 120 BPM)
        u32 m = ((u32)params.slop * 31u + 64u) >> 7;
        return m > 0u ? m : 1u;
    }

    u32 humanize_tick_offset_cap(u32 cap_ticks) {
        if (params.slop <= 0 || cap_ticks == 0u) return 0u;
        u32 max_t = slop_max_ticks();
        if (max_t > cap_ticks) max_t = cap_ticks;
        u32 r = next_rng() & 255u;
        return (r * (max_t + 1u)) >> 8;
    }

    u32 humanize_tick_offset() {
        return humanize_tick_offset_cap(24u);
    }

    u32 jittered_step_gap(u32 base_gap) {
        if (params.slop <= 0) return base_gap;
        u32 span = slop_max_ticks();
        u32 half = span >> 1;
        u32 r = next_rng() & 255u;
        u32 sample = (r * (span + 1u)) >> 8;
        int g = (int)base_gap + (int)sample - (int)half;
        return (u32)(g < 1 ? 1 : g);
    }

    int any_melody_holds(u8 is_extra, u8 extra_slot, u8 pitch) const {
        for (int s = 0; s < 2; ++s) {
            for (int k = 0; k < LOTUS_HELD_SLOTS; ++k) {
                const HeldSlot& hs = held_[s][k];
                if (hs.state == 2 && hs.melody_pitch == pitch && hs.melody_is_extra == is_extra &&
                    (!is_extra || hs.melody_extra_slot == extra_slot)) {
                    return 1;
                }
            }
        }
        return 0;
    }

    int bass_holds(u8 is_extra, u8 extra_slot, u8 pitch) const {
        if (!bass_sounding_) return 0;
        if (bass_pitch_ != (int)pitch || bass_is_extra_ != (int)is_extra) return 0;
        if (is_extra && bass_extra_slot_ != (int)extra_slot) return 0;
        return 1;
    }

    void stop_chords_only_keep_bass(LotusOpBuffer& out) {
        for (int i = 0; i < LOTUS_QUEUE_CAP; ++i) queue_[i].used = 0;
        for (int i = 0; i < voice_fifo_count_; ++i) {
            int p = voice_fifo_[i];
            if (p >= 0 && p < 128 && synth_active_[p] &&
                !bass_holds(0, 0, (u8)p) && !any_melody_holds(0, 0, (u8)p)) {
                synth_active_[p] = 0;
                out.push(OP_NOTE_OFF, 0, (u8)p, 0);
            }
        }
        voice_fifo_count_ = 0;
    }

    void stop_bass(LotusOpBuffer& out) {
        if (!bass_sounding_) return;
        if (bass_is_extra_) {
            if (!any_melody_holds(1, (u8)bass_extra_slot_, (u8)bass_pitch_)) {
                out.push(OP_EXTRA_OFF, (u8)bass_extra_slot_, (u8)bass_pitch_, 0);
            }
        } else if (!any_melody_holds(0, 0, (u8)bass_pitch_) &&
                   bass_pitch_ >= 0 && bass_pitch_ < 128 && synth_active_[bass_pitch_]) {
            synth_active_[bass_pitch_] = 0;
            out.push(OP_NOTE_OFF, 0, (u8)bass_pitch_, 0);
        }
        bass_sounding_ = 0;
    }

    void retire_oldest_chord_voice(LotusOpBuffer& out) {
        if (voice_fifo_count_ <= 0) return;
        int oldest = voice_fifo_[0];
        for (int i = 1; i < voice_fifo_count_; ++i) voice_fifo_[i - 1] = voice_fifo_[i];
        --voice_fifo_count_;
        if (oldest >= 0 && oldest < 128 && synth_active_[oldest] &&
            !bass_holds(0, 0, (u8)oldest) && !any_melody_holds(0, 0, (u8)oldest)) {
            synth_active_[oldest] = 0;
            out.push(OP_NOTE_OFF, 0, (u8)oldest, 0);
        }
    }

    void emit_chord_note_on(int pitch, int vel, LotusOpBuffer& out) {
        if (pitch < 0 || pitch > 127) return;
        vel = clamp_i(vel, 1, 127);
        if (synth_active_[pitch]) {
            synth_active_[pitch] = 0;
            out.push(OP_NOTE_OFF, 0, (u8)pitch, 0);
            for (int i = 0; i < voice_fifo_count_; ++i) {
                if (voice_fifo_[i] == pitch) {
                    for (int j = i + 1; j < voice_fifo_count_; ++j) voice_fifo_[j - 1] = voice_fifo_[j];
                    --voice_fifo_count_;
                    break;
                }
            }
        }
        int total_cap = LOTUS_MAX_SYNTH_VOICES;
        while (count_active_synth_notes() >= total_cap && voice_fifo_count_ > 0) {
            retire_oldest_chord_voice(out);
        }
        if (count_active_synth_notes() >= total_cap) return;

        synth_active_[pitch] = 1;
        if (voice_fifo_count_ < LOTUS_MAX_SYNTH_VOICES) {
            voice_fifo_[voice_fifo_count_++] = pitch;
        }
        out.push(OP_NOTE_ON, 0, (u8)pitch, (u8)vel);

        for (int i = 0; i < active_chord_count_; ++i) {
            if (active_chord_pitches_[i] == pitch) {
                spark_age_[i] = 0;
            }
        }
    }

    void emit_chord_note_off(int pitch, LotusOpBuffer& out) {
        if (pitch < 0 || pitch > 127) return;
        if (synth_active_[pitch]) {
            synth_active_[pitch] = 0;
            out.push(OP_NOTE_OFF, 0, (u8)pitch, 0);
        }
        for (int i = 0; i < voice_fifo_count_; ++i) {
            if (voice_fifo_[i] == pitch) {
                for (int j = i + 1; j < voice_fifo_count_; ++j) voice_fifo_[j - 1] = voice_fifo_[j];
                --voice_fifo_count_;
                break;
            }
        }
    }

    void schedule_event(u32 due_tick, int pitch, int vel, int is_off) {
        for (int i = 0; i < LOTUS_QUEUE_CAP; ++i) {
            if (!queue_[i].used) {
                queue_[i].used = 1;
                queue_[i].is_off = (u8)is_off;
                queue_[i].pitch = (u8)pitch;
                queue_[i].vel = (u8)vel;
                queue_[i].due_tick = due_tick;
                return;
            }
        }
    }

    void trigger_chord(int chord_idx, int velocity, int voicing_pos, LotusOpBuffer& out) {
        chord_idx = clamp_i(chord_idx, 0, LOTUS_SET_CHORDS - 1);
        LotusResolvedChord c;
        resolve_chord(LOTUS_SETS[params.set_idx], chord_idx, params.key_minor, c);

        // Save previous chord pitches for visual voice-leading trails & smart_lead
        if (has_chord_ && active_chord_count_ > 0) {
            prev_chord_count_ = active_chord_count_;
            for (int i = 0; i < prev_chord_count_; ++i) prev_chord_pitches_[i] = active_chord_pitches_[i];
        }

        stop_chords_and_bass_only(out);

        last_chord_idx_ = chord_idx;
        last_bank_ = (chord_idx >= 12) ? 1 : 0;
        has_chord_ = 1;
        last_vel_ = (u32)velocity;
        arp_step_ = 0;
        arp_dir_ = 1;

        // 1. Trigger Bass Engine when Alt Engine == BASS and bass_slot is 1..8
        if (bass_enabled()) {
            int bass_p = compute_bass_pitch(c, params.key, params.bass_mode, master_octave);
            int bvel = clamp_i(velocity + 8, 1, 127);
            if (bass_uses_extra()) {
                bass_is_extra_ = 1;
                bass_extra_slot_ = clamp_i(params.bass_slot - 1, 0, 7);
                bass_pitch_ = bass_p;
                bass_sounding_ = 1;
                if (any_melody_holds(1, (u8)bass_extra_slot_, (u8)bass_pitch_)) {
                    out.push(OP_EXTRA_OFF, (u8)bass_extra_slot_, (u8)bass_pitch_, 0);
                }
                out.push(OP_EXTRA_ON, (u8)bass_extra_slot_, (u8)bass_pitch_, (u8)bvel);
            } else {
                bass_is_extra_ = 0;
                bass_pitch_ = bass_p;
                bass_sounding_ = 1;
                if (synth_active_[bass_pitch_]) {
                    synth_active_[bass_pitch_] = 0;
                    out.push(OP_NOTE_OFF, 0, (u8)bass_pitch_, 0);
                }
                synth_active_[bass_pitch_] = 1;
                out.push(OP_NOTE_ON, 0, (u8)bass_pitch_, (u8)bvel);
            }
        }

        // 2. Build Chord Voicing (0=SET chord-set natural notes, or 3..8 explicit override)
        int new_pitches[LOTUS_MAX_CHORD_VOICES];
        int count = 0;
        if (!(bass_enabled() && params.bass_mode == BASS_SOLO)) {
            count = build_voicing(
                c, params.key, voicing_pos, params.smart_lead, master_octave, params.chord_notes,
                prev_chord_pitches_, prev_chord_count_, new_pitches
            );
        }
        active_chord_count_ = count;
        for (int i = 0; i < count; ++i) {
            active_chord_pitches_[i] = new_pitches[i];
            spark_age_[i] = 16;
        }

        if (count <= 0) return;

        u32 arp_ticks = current_arp_gap();
        u32 strum_gap = current_strum_gap();
        u32 harp_gap = current_harp_gap();

        // 4. Articulate chord according to Perform Mode
        if (params.perform == PERF_BLOCK || params.perform == PERF_PULSE) {
            int live_cap = max_live_chord_voices();
            int n_hit = count < live_cap ? count : live_cap;
            if (n_hit > 0) {
                u32 offs[LOTUS_MAX_CHORD_VOICES];
                u32 min_off = 0xffffffffu;
                for (int i = 0; i < n_hit; ++i) {
                    offs[i] = humanize_tick_offset();
                    if (offs[i] < min_off) min_off = offs[i];
                }
                for (int i = 0; i < n_hit; ++i) {
                    u32 off_t = offs[i] - min_off;
                    int v = humanize_velocity(velocity);
                    if (off_t == 0) emit_chord_note_on(new_pitches[i], v, out);
                    else schedule_event(cur_tick_ + off_t, new_pitches[i], v, 0);
                }
            }
            if (params.perform == PERF_PULSE) {
                next_arp_tick_ = cur_tick_ + arp_ticks;
            }
        } else if (params.perform == PERF_STRUM_DN || params.perform == PERF_STRUM_UP || params.perform == PERF_STRUM_ALT) {
            int up = (params.perform == PERF_STRUM_UP);
            if (params.perform == PERF_STRUM_ALT) {
                up = (strum_dir_flip_ & 1);
                ++strum_dir_flip_;
            }
            u32 acc_delay = 0u;
            for (int i = 0; i < count; ++i) {
                int idx = up ? (count - 1 - i) : i;
                if (i > 0) acc_delay += jittered_step_gap(strum_gap);
                int v = humanize_velocity(velocity);
                if (acc_delay == 0) emit_chord_note_on(new_pitches[idx], v, out);
                else schedule_event(cur_tick_ + acc_delay, new_pitches[idx], v, 0);
            }
        } else if (params.perform == PERF_STRUM_UD) {
            int full_seq[12];
            int full_len = 0;
            for (int i = 0; i < count && full_len < 12; ++i) full_seq[full_len++] = new_pitches[i];
            for (int i = count - 2; i >= 0 && full_len < 12; --i) full_seq[full_len++] = new_pitches[i];
            u32 acc_delay = 0u;
            for (int i = 0; i < full_len; ++i) {
                if (i > 0) acc_delay += jittered_step_gap(strum_gap);
                int v = humanize_velocity(velocity - (i >= count ? (i - count + 1) * 3 : 0));
                if (acc_delay == 0) emit_chord_note_on(full_seq[i], v, out);
                else schedule_event(cur_tick_ + acc_delay, full_seq[i], v, 0);
            }
        } else if (params.perform == PERF_HARP_UP || params.perform == PERF_HARP_DN || params.perform == PERF_HARP_UD) {
            // 2-octave cascading harp sweep (up, down, or Orchid-style up+down glissando)
            int seq_notes[12];
            int seq_len = 0;
            for (int i = 0; i < count && seq_len < 12; ++i) seq_notes[seq_len++] = new_pitches[i];
            for (int i = 0; i < count && seq_len < 12; ++i) {
                int oct_up = new_pitches[i] + 12;
                if (oct_up <= 104) seq_notes[seq_len++] = oct_up;
            }
            int full_seq[24];
            int full_len = 0;
            if (params.perform == PERF_HARP_DN) {
                for (int i = seq_len - 1; i >= 0 && full_len < 24; --i) full_seq[full_len++] = seq_notes[i];
            } else {
                for (int i = 0; i < seq_len && full_len < 24; ++i) full_seq[full_len++] = seq_notes[i];
                if (params.perform == PERF_HARP_UD) {
                    for (int i = seq_len - 2; i >= 0 && full_len < 24; --i) full_seq[full_len++] = seq_notes[i];
                }
            }
            u32 acc_delay = 0u;
            for (int i = 0; i < full_len; ++i) {
                if (i > 0) acc_delay += jittered_step_gap(harp_gap);
                int v = humanize_velocity(velocity - i);
                if (acc_delay == 0) emit_chord_note_on(full_seq[i], v, out);
                else schedule_event(cur_tick_ + acc_delay, full_seq[i], v, 0);
            }
        } else if (params.perform == PERF_ARP_UP || params.perform == PERF_ARP_DN || params.perform == PERF_ARP_UD) {
            int first_idx = (params.perform == PERF_ARP_DN && count > 1) ? (count - 1) : 0;
            emit_chord_note_on(new_pitches[first_idx], humanize_velocity(velocity), out);
            u32 gate = arp_ticks > 2 ? (arp_ticks - (arp_ticks >> 2)) : 1;
            schedule_event(cur_tick_ + gate, new_pitches[first_idx], 0, 1);
            if (count > 1) {
                if (params.perform == PERF_ARP_UP) {
                    arp_step_ = 1;
                } else if (params.perform == PERF_ARP_DN) {
                    arp_step_ = count - 2;
                } else {
                    arp_step_ = 1;
                    arp_dir_ = 1;
                }
            } else {
                arp_step_ = 0;
            }
            next_arp_tick_ = cur_tick_ + arp_ticks;
        }
    }
};

#endif
