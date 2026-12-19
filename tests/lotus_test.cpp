#include <cassert>
#include <cstdio>
#include <cstring>
#include <vector>

#include "lotus_ui.h"

struct MockSynthHarness {
    int synth_on[128] = {};
    int extra_on[8][128] = {};
    struct Event {
        u8 kind;
        u8 slot;
        u8 note;
        u8 vel;
        u32 tick;
    };
    std::vector<Event> log;

    void apply(const LotusOpBuffer& ops, u32 tick) {
        for (int i = 0; i < ops.count; ++i) {
            const LotusOp& op = ops.ops[i];
            log.push_back({op.kind, op.slot, op.note, op.vel, tick});
            if (op.kind == OP_NOTE_ON) {
                assert(synth_on[op.note] == 0 && "Duplicate note_on without note_off!");
                assert(op.vel >= 1 && op.vel <= 127);
                synth_on[op.note] = 1;
                assert(active_synth_count() <= 6 && "Exceeded OP-1 Field 6-voice limit!");
            } else if (op.kind == OP_NOTE_OFF) {
                assert(synth_on[op.note] == 1 && "note_off for non-active note!");
                synth_on[op.note] = 0;
            } else if (op.kind == OP_EXTRA_ON) {
                assert(op.slot < 8);
                assert(extra_on[op.slot][op.note] == 0 && "Duplicate extra note_on!");
                extra_on[op.slot][op.note] = 1;
            } else if (op.kind == OP_EXTRA_OFF) {
                assert(op.slot < 8);
                assert(extra_on[op.slot][op.note] == 1 && "Extra note_off for non-active note!");
                extra_on[op.slot][op.note] = 0;
            } else if (op.kind == OP_EXTRA_STOP) {
                for (int s = 0; s < 8; ++s)
                    for (int n = 0; n < 128; ++n)
                        extra_on[s][n] = 0;
            }
        }
    }

    int active_synth_count() const {
        int c = 0;
        for (int i = 0; i < 128; ++i) c += synth_on[i];
        return c;
    }

    int active_extra_count() const {
        int c = 0;
        for (int s = 0; s < 8; ++s)
            for (int i = 0; i < 128; ++i)
                c += extra_on[s][i];
        return c;
    }
};

static void test_math_helpers() {
    for (int x = -120; x <= 240; ++x) {
        int m = mod12(x);
        int q = div12_floor(x);
        assert(m >= 0 && m < 12);
        assert(q * 12 + m == x);
    }
}

static void test_all_sets_and_voicings() {
    int prev[8] = {60, 64, 67, 71, 74, 0, 0, 0};
    int out[8] = {};
    char name[24] = {};

    for (int s = 0; s < LOTUS_SET_COUNT; ++s) {
        for (int want_min = 0; want_min <= 1; ++want_min) {
            for (int c = 0; c < LOTUS_SET_CHORDS; ++c) {
                LotusResolvedChord rc;
                resolve_chord(LOTUS_SETS[s], c, want_min, rc);
                assert(rc.count >= 1 && rc.count <= 5);
                for (int i = 1; i < rc.count; ++i) {
                    assert(rc.intervals[i] - rc.intervals[i - 1] > 1 && "Unexpected minor-2nd clash in resolved chord!");
                }
                for (int k = 0; k < 12; ++k) {
                    format_chord_name(rc, k, name, sizeof(name));
                    assert(std::strlen(name) > 0 && std::strlen(name) < sizeof(name));
                    for (int v = LOTUS_VOICING_MIN; v <= LOTUS_VOICING_MAX; ++v) {
                        int n5 = build_voicing(rc, k, v, (v == 0), 0, 5, prev, 4, out);
                        assert(n5 >= 1 && n5 <= 5);
                        for (int i = 0; i < n5; ++i) {
                            assert(out[i] >= 24 && out[i] <= 108);
                            if (i > 0) assert(out[i] > out[i - 1]);
                        }
                        int n8 = build_voicing(rc, k, v, 0, 0, 8, prev, 0, out);
                        assert(n8 >= 1 && n8 <= 8);
                    }
                }
            }
        }
    }

    // Verify 0 (SET natural chord count) + 3..8 chord note expansion and Orchid voicing dial mechanics:
    LotusResolvedChord folk_maj_home, folk_min_home;
    resolve_chord(LOTUS_SETS[7], 7, 0, folk_maj_home);
    resolve_chord(LOTUS_SETS[7], 7, 1, folk_min_home);
    assert(has_iv(folk_maj_home.intervals, folk_maj_home.count, 4));
    assert(has_iv(folk_min_home.intervals, folk_min_home.count, 3));

    int set_folk_p[8] = {};
    int sfn = build_voicing(folk_maj_home, 7, 0, 0, 0, LOTUS_CHORD_NOTES_SET, 0, 0, set_folk_p);
    assert(sfn == folk_maj_home.count); // C triad in Folk natural count = 3
    LotusResolvedChord neo_home;
    resolve_chord(LOTUS_SETS[4], 7, 0, neo_home);
    int set_neo_p[8] = {};
    int snn = build_voicing(neo_home, 7, 0, 0, 0, LOTUS_CHORD_NOTES_SET, 0, 0, set_neo_p);
    assert(snn == neo_home.count); // Neo-Soul Cmaj9 natural count = 5

    for (int cn = LOTUS_CHORD_NOTES_MIN; cn <= LOTUS_CHORD_NOTES_MAX; ++cn) {
        int exp_p[8] = {};
        int en = build_voicing(folk_maj_home, 7, 0, 0, 0, cn, 0, 0, exp_p);
        assert(en == cn);
        for (int i = 1; i < en; ++i) assert(exp_p[i] > exp_p[i - 1]);
    }

    int root_p[8] = {}, up1_p[8] = {}, dn1_p[8] = {};
    int rn = build_voicing(folk_maj_home, 7, 0, 0, 0, 3, 0, 0, root_p);  // C3 major triad: 48, 52, 55
    int un = build_voicing(folk_maj_home, 7, 1, 0, 0, 3, 0, 0, up1_p);   // 1st inv: 52, 55, 60
    int dn = build_voicing(folk_maj_home, 7, -1, 0, 0, 3, 0, 0, dn1_p);  // Drop top down 8va: 43, 48, 52
    assert(rn == 3 && un == 3 && dn == 3);
    assert(up1_p[0] == root_p[1] && up1_p[2] == root_p[0] + 12);
    assert(dn1_p[0] == root_p[2] - 12 && dn1_p[2] == root_p[1]);
}

static void test_voice_leading_reduces_jump() {
    // Classic progression in C: I (7) -> IV (0) -> V (2) -> vi (4) -> bVI (3) -> bVII (5) -> I (7)
    const int prog[7] = {7, 0, 2, 4, 3, 5, 7};
    auto measure = [&](int smart, int voicing) {
        int prev[6] = {};
        int prev_n = 0;
        int dist = 0;
        for (int step = 0; step < 7; ++step) {
            int cur[6] = {};
            LotusResolvedChord rc;
            resolve_chord(LOTUS_SETS[0], prog[step], 0, rc);
            int cur_n = build_voicing(rc, 0, voicing, smart, 0, 5, prev, prev_n, cur);
            if (prev_n > 0) {
                int m = cur_n < prev_n ? cur_n : prev_n;
                for (int i = 0; i < m; ++i) dist += abs_i(cur[i] - prev[i]);
            }
            for (int i = 0; i < cur_n; ++i) prev[i] = cur[i];
            prev_n = cur_n;
        }
        return dist;
    };
    int lead_dist = measure(1, 0);
    int raw_dist = measure(0, 0);
    assert(lead_dist <= raw_dist);
}

static void test_strum_harp_arp_and_no_stuck_notes() {
    LotusEngine eng;
    eng.init_defaults();
    eng.extra_ready = 1; // Base 59 Extra Sound active
    eng.params.bass_slot = 8;
    eng.params.bass_mode = BASS_SLASH;
    eng.params.slop = 0;

    MockSynthHarness hw;
    LotusOpBuffer ops;

    ops.clear();
    eng.on_run(1, ops);
    hw.apply(ops, 0);

    // 1. Test STRUM_DN ordering
    eng.params.perform = PERF_STRUM_DN;
    eng.params.rate_idx = 2; // stride 6 ticks
    ops.clear();
    assert(eng.on_key(1, 0, 7, 60, 100, ops) == 1); // Home chord Cmaj7
    hw.apply(ops, 0);
    assert(hw.active_extra_count() == 1); // Bass on Extra Slot 8
    for (u32 t = 1; t <= 40; ++t) {
        ops.clear();
        eng.on_tick(t, 12000, 0, ops);
        hw.apply(ops, t);
    }
    assert(hw.active_synth_count() >= 4);

    // Release key -> zero stuck notes
    ops.clear();
    assert(eng.on_key(0, 0, 7, 60, 0, ops) == 1);
    hw.apply(ops, 41);
    assert(hw.active_synth_count() == 0);
    assert(hw.active_extra_count() == 0);

    // 2. Test HARP_UP stays <= 6 active voices even across 2 octaves
    eng.params.perform = PERF_HARP_UP;
    ops.clear();
    eng.on_key(1, 0, 3, 56, 110, ops); // Abmaj9 (5 notes -> 10 harp notes)
    hw.apply(ops, 50);
    for (u32 t = 51; t <= 110; ++t) {
        ops.clear();
        eng.on_tick(t, 12000, 0, ops);
        hw.apply(ops, t);
        assert(hw.active_synth_count() <= 6);
    }
    ops.clear();
    eng.on_key(0, 0, 3, 56, 0, ops);
    hw.apply(ops, 111);
    assert(hw.active_synth_count() == 0);
    assert(hw.active_extra_count() == 0);

    // 3. Test Shared Bass (no Extra Sounds) caps total voices at <= 6
    eng.extra_ready = 0;
    eng.params.perform = PERF_BLOCK;
    eng.params.slop = 100;
    ops.clear();
    eng.on_key(1, 0, 0, 53, 95, ops);
    hw.apply(ops, 120);
    for (u32 t = 121; t <= 140; ++t) {
        ops.clear();
        eng.on_tick(t, 12000, 0, ops);
        hw.apply(ops, t);
        assert(hw.active_synth_count() <= 6);
    }

    // 4. Test LATCH + RH MELODY_LOCK + overlapping keys + stop cleanup
    eng.params.latch = 1;
    eng.params.rh_mode = RH_MELODY;
    ops.clear();
    eng.on_key(0, 0, 0, 53, 0, ops); // release chord key while latch ON -> stays sounding
    hw.apply(ops, 141);
    assert(hw.active_synth_count() > 0);

    // Play melody notes on right octave while chord is latched
    ops.clear();
    eng.on_key(1, 0, 12, 65, 100, ops);
    eng.on_key(1, 0, 14, 67, 100, ops);
    hw.apply(ops, 142);
    assert(hw.active_synth_count() <= 6);

    // 5. Test RH_SCALE across all 12 sets x 24 keys + white-key ascending scale intervals
    for (int s = 0; s < LOTUS_SET_COUNT; ++s) {
        for (int km = 0; km <= 1; ++km) {
            for (int k = 0; k < 12; ++k) {
                static const int W_KEYS[7] = { 0, 2, 4, 6, 7, 9, 11 };
                int prev_w = -1;
                for (int wi = 0; wi < 7; ++wi) {
                    int n = compute_scale_note(s, k, km, W_KEYS[wi], 0);
                    assert(n >= 36 && n <= 108);
                    assert(n > prev_w);
                    prev_w = n;
                }
                for (int rh = 0; rh < 12; ++rh) {
                    int n = compute_scale_note(s, k, km, rh, 0);
                    assert(n >= 36 && n <= 108);
                }
            }
        }
    }
    // Verify genre-appropriate scales: Psych Pop C Maj = Lydian (#4=F#), Andalusian C Min = Phrygian (b2=Db), Blues C Min = mBlues (b5=Gb)
    assert(mod12(compute_scale_note(0, 0, 0, 6, 0)) == 6);  // 4th white key (rh=6) in C Lydian = F#
    assert(mod12(compute_scale_note(11, 0, 1, 2, 0)) == 1); // 2nd white key (rh=2) in C Phrygian = Db
    assert(mod12(compute_scale_note(3, 0, 1, 7, 0)) == 6);  // 5th white key (rh=7) in C Min Blues = Gb
    assert(compute_scale_note(0, 0, 0, 1, 0) == compute_scale_note(0, 0, 0, 0, 0) + 12); // black key F# = upper tonic

    // Test RH_SCALE via engine Extra Sound routing & clean release
    eng.params.rh_mode = RH_SCALE;
    eng.params.set_idx = 0; // Psych Pop (C Lydian)
    eng.params.key = 0;
    eng.params.key_minor = 0;
    eng.extra_ready = 1;
    eng.params.lead_slot = 4;
    ops.clear();
    eng.on_key(1, 0, 12, 65, 100, ops); // RH F4 -> C4 (60) on Extra Slot 3 (P4)
    eng.on_key(1, 0, 18, 71, 100, ops); // RH B4 -> F#4 (66) on Extra Slot 3 (P4)
    hw.apply(ops, 142);
    assert(hw.extra_on[3][60] == 1 && hw.extra_on[3][66] == 1);
    ops.clear();
    eng.on_key(0, 0, 12, 65, 0, ops);
    eng.on_key(0, 0, 18, 71, 0, ops);
    hw.apply(ops, 142);
    assert(hw.extra_on[3][60] == 0 && hw.extra_on[3][66] == 0);

    // Disable sequencer -> everything must stop cleanly
    ops.clear();
    eng.on_run(0, ops);
    hw.apply(ops, 143);
    assert(hw.active_synth_count() == 0);
    assert(hw.active_extra_count() == 0);
}

struct MockUICanvas {
    int draws = 0;
};

static void mock_box(void* ctx, int x, int y, int w, int h, unsigned colour) {
    (void)colour;
    auto* c = static_cast<MockUICanvas*>(ctx);
    assert(w >= 0 && h >= 0);
    assert(x >= -16 && x + w <= LOTUS_SCREEN_W + 16);
    assert(y >= -16 && y + h <= LOTUS_SCREEN_H + 16);
    ++c->draws;
}

static void mock_line(void* ctx, int x0, int y0, int x1, int y1, int width, unsigned colour) {
    (void)width;
    (void)colour;
    auto* c = static_cast<MockUICanvas*>(ctx);
    assert(x0 >= 0 && x0 <= LOTUS_SCREEN_W);
    assert(x1 >= 0 && x1 <= LOTUS_SCREEN_W);
    assert(y0 >= 0 && y0 <= LOTUS_SCREEN_H);
    assert(y1 >= 0 && y1 <= LOTUS_SCREEN_H);
    ++c->draws;
}

static int mock_text(void* ctx, int x, int y, const char* str, unsigned colour, int scale) {
    (void)colour;
    auto* c = static_cast<MockUICanvas*>(ctx);
    assert(str != nullptr);
    assert(scale >= 1 && scale <= 8);
    int len = (int)std::strlen(str);
    int w = (len > 0) ? ((6 * len - 1) * scale) : 0;
    assert(x >= 0 && x + w <= LOTUS_SCREEN_W + 4);
    assert(y >= 0 && y + 7 * scale <= LOTUS_SCREEN_H + 4);
    ++c->draws;
    return len * 6 * scale;
}

static void test_up_down_playstyles() {
    LotusEngine eng;
    eng.init_defaults();
    eng.extra_ready = 1;
    eng.params.bass_slot = 8;
    eng.params.bass_mode = BASS_SLASH;
    eng.params.slop = 0;

    MockSynthHarness hw;
    LotusOpBuffer ops;

    ops.clear();
    eng.on_run(1, ops);
    hw.apply(ops, 0);

    // 1. STRUM ^v: ascending to peak, then descending back down without repeating apex
    eng.params.perform = PERF_STRUM_UD;
    eng.params.rate_idx = 2; // stride 6 ticks
    size_t start_log = hw.log.size();
    ops.clear();
    eng.on_key(1, 0, 7, 60, 100, ops); // Cmaj7 (4 notes -> 7 strummed notes: 0,1,2,3,2,1,0)
    hw.apply(ops, 0);
    for (u32 t = 1; t <= 60; ++t) {
        ops.clear();
        eng.on_tick(t, 12000, 0, ops);
        hw.apply(ops, t);
    }
    std::vector<u8> strum_pitches;
    for (size_t i = start_log; i < hw.log.size(); ++i) {
        if (hw.log[i].kind == OP_NOTE_ON) strum_pitches.push_back(hw.log[i].note);
    }
    assert(strum_pitches.size() == 7);
    assert(strum_pitches[0] < strum_pitches[1] && strum_pitches[1] < strum_pitches[2] && strum_pitches[2] < strum_pitches[3]);
    assert(strum_pitches[3] > strum_pitches[4] && strum_pitches[4] > strum_pitches[5] && strum_pitches[5] > strum_pitches[6]);
    assert(strum_pitches[0] == strum_pitches[6]);

    ops.clear();
    eng.on_key(0, 0, 7, 60, 0, ops);
    hw.apply(ops, 61);
    assert(hw.active_synth_count() == 0);
    assert(hw.active_extra_count() == 0);

    // 2. HARP ^v: 2-octave ascending + descending glissando, <= 6 voices at all times
    eng.params.perform = PERF_HARP_UD;
    eng.params.chord_notes = 5;
    eng.params.rate_idx = 2;
    start_log = hw.log.size();
    ops.clear();
    eng.on_key(1, 0, 3, 56, 110, ops); // Abmaj9 (5 notes -> 10 up + 9 down = 19 notes)
    hw.apply(ops, 70);
    for (u32 t = 71; t <= 160; ++t) {
        ops.clear();
        eng.on_tick(t, 12000, 0, ops);
        hw.apply(ops, t);
        assert(hw.active_synth_count() <= 6);
    }
    int harp_ons = 0;
    for (size_t i = start_log; i < hw.log.size(); ++i) {
        if (hw.log[i].kind == OP_NOTE_ON) ++harp_ons;
    }
    assert(harp_ons >= 15);
    ops.clear();
    eng.on_key(0, 0, 3, 56, 0, ops);
    hw.apply(ops, 161);
    assert(hw.active_synth_count() == 0);

    // 3. ARP ^v (ping-pong) and ARP v (descending)
    eng.params.chord_notes = 4;
    eng.params.perform = PERF_ARP_UD;
    eng.params.rate_idx = 1; // 1/32 (12 ticks)
    start_log = hw.log.size();
    ops.clear();
    eng.on_key(1, 0, 7, 60, 100, ops); // Cmaj7 (4 notes)
    hw.apply(ops, 200);
    for (u32 t = 201; t <= 280; ++t) {
        ops.clear();
        eng.on_tick(t, 12000, 0, ops);
        hw.apply(ops, t);
        assert(hw.active_synth_count() <= 6);
    }
    std::vector<u8> arp_pitches;
    for (size_t i = start_log; i < hw.log.size(); ++i) {
        if (hw.log[i].kind == OP_NOTE_ON) arp_pitches.push_back(hw.log[i].note);
    }
    assert(arp_pitches.size() >= 7);
    // Ping-pong trajectory: p0 < p1 < p2 < p3 > p2 > p1 > p0
    assert(arp_pitches[0] < arp_pitches[1] && arp_pitches[1] < arp_pitches[2] && arp_pitches[2] < arp_pitches[3]);
    assert(arp_pitches[3] > arp_pitches[4] && arp_pitches[4] > arp_pitches[5] && arp_pitches[5] > arp_pitches[6]);
    assert(arp_pitches[0] == arp_pitches[6]);

    // ARP v descending wrap
    ops.clear();
    eng.on_key(0, 0, 7, 60, 0, ops);
    hw.apply(ops, 281);
    eng.params.perform = PERF_ARP_DN;
    start_log = hw.log.size();
    ops.clear();
    eng.on_key(1, 0, 7, 60, 100, ops);
    hw.apply(ops, 290);
    for (u32 t = 291; t <= 350; ++t) {
        ops.clear();
        eng.on_tick(t, 12000, 0, ops);
        hw.apply(ops, t);
    }
    std::vector<u8> arp_dn;
    for (size_t i = start_log; i < hw.log.size(); ++i) {
        if (hw.log[i].kind == OP_NOTE_ON) arp_dn.push_back(hw.log[i].note);
    }
    assert(arp_dn.size() >= 5);
    assert(arp_dn[0] > arp_dn[1] && arp_dn[1] > arp_dn[2] && arp_dn[2] > arp_dn[3]);
    assert(arp_dn[4] == arp_dn[0]); // wrapped back to top

    ops.clear();
    eng.on_run(0, ops);
    hw.apply(ops, 351);
    assert(hw.active_synth_count() == 0);
    assert(hw.active_extra_count() == 0);
}

static void test_gap_scaling_and_tight_sloppy() {
    LotusEngine eng;
    eng.init_defaults();
    eng.extra_ready = 1;
    eng.params.bass_mode = BASS_OFF;
    eng.params.slop = 25;

    // 1. Tight / Sloppy toggle preserves custom slop and toggles cleanly to 0 and back
    assert(eng.params.slop == 25);
    eng.toggle_tight_sloppy();
    assert(eng.params.slop == 0);
    eng.toggle_tight_sloppy();
    assert(eng.params.slop == 25);

    eng.params.slop = 80;
    eng.toggle_tight_sloppy();
    assert(eng.params.slop == 0);
    eng.toggle_tight_sloppy();
    assert(eng.params.slop == 80);

    // 2. Gap spacing grows monotonically from rate_idx=0 to rate_idx=6 for Strum, Harp, Arp
    eng.params.slop = 0;
    MockSynthHarness hw;
    LotusOpBuffer ops;
    ops.clear();
    eng.on_run(1, ops);
    hw.apply(ops, 0);

    auto measure_strum_span = [&](int rate_idx, u32 base_t) {
        eng.params.perform = PERF_STRUM_DN;
        eng.params.rate_idx = rate_idx;
        ops.clear();
        eng.on_tick(base_t, 12000, 0, ops);
        hw.apply(ops, base_t);
        size_t start_i = hw.log.size();
        ops.clear();
        eng.on_key(1, 0, 7, 60, 100, ops);
        hw.apply(ops, base_t);
        for (u32 t = 1; t <= 160; ++t) {
            ops.clear();
            eng.on_tick(base_t + t, 12000, 0, ops);
            hw.apply(ops, base_t + t);
        }
        u32 first_t = 0xffffffffu, last_t = 0;
        for (size_t i = start_i; i < hw.log.size(); ++i) {
            if (hw.log[i].kind == OP_NOTE_ON) {
                if (hw.log[i].tick < first_t) first_t = hw.log[i].tick;
                if (hw.log[i].tick > last_t) last_t = hw.log[i].tick;
            }
        }
        ops.clear();
        eng.on_key(0, 0, 7, 60, 0, ops);
        hw.apply(ops, base_t + 161);
        return last_t - first_t;
    };

    u32 span_xs = measure_strum_span(0, 1000);
    u32 span_m = measure_strum_span(3, 2000);
    u32 span_wide = measure_strum_span(6, 3000);
    assert(span_xs < span_m && span_m < span_wide);

    // Harp & Arp gap tables also scale monotonically
    for (int r = 1; r < RATE_COUNT; ++r) {
        assert(LOTUS_STRUM_GAPS[r] > LOTUS_STRUM_GAPS[r - 1]);
        assert(LOTUS_HARP_GAPS[r] > LOTUS_HARP_GAPS[r - 1]);
        assert(LOTUS_ARP_GAPS[r] > LOTUS_ARP_GAPS[r - 1]);
    }
    assert(hw.active_synth_count() == 0);
}

static void test_ui_all_tabs() {
    LotusEngine eng;
    eng.init_defaults();
    eng.extra_ready = 1;
    LotusOpBuffer ops;
    eng.on_run(1, ops);
    eng.on_key(1, 0, 7, 60, 100, ops);
    eng.on_tick(10, 12400, 1, ops);

    LotusVisualState vis;
    eng.snapshot_visual(vis);

    for (int tab = 0; tab < TAB_COUNT; ++tab) {
        vis.active_tab = tab;
        vis.focus_kind = FOCUS_NONE;
        MockUICanvas mc;
        LotusPainter painter{&mc, mock_box, mock_line, mock_text};
        render_lotus_ui(painter, vis);
        assert(mc.draws > 10);
    }
    // Render Main view across Orchid voicings (-6..+6) and both Major/Minor key modes
    for (int v = LOTUS_VOICING_MIN; v <= LOTUS_VOICING_MAX; ++v) {
        vis.active_tab = TAB_MAIN;
        vis.focus_kind = FOCUS_NONE;
        vis.voicing = v;
        vis.key_minor = (v & 1) ? 1 : 0;
        vis.set_idx = (v & 1) ? 8 : 0;
        vis.shift_held = (v & 1);
        MockUICanvas mc;
        LotusPainter painter{&mc, mock_box, mock_line, mock_text};
        render_lotus_ui(painter, vis);
        assert(mc.draws > 15);
    }
    // Render all 6 transient Focus Overlays across sets, keys (24), voicings (-6..+6), playstyles, bass/lead slots
    for (int fk = FOCUS_KEY; fk < FOCUS_COUNT; ++fk) {
        vis.active_tab = TAB_MAIN;
        vis.focus_kind = fk;
        if (fk == FOCUS_SET) {
            for (int s = 0; s < LOTUS_SET_COUNT; ++s) {
                vis.set_idx = s;
                for (int km = 0; km <= 1; ++km) {
                    vis.key_minor = km;
                    for (int k = 0; k < 12; ++k) {
                        vis.key = k;
                        MockUICanvas mc;
                        LotusPainter painter{&mc, mock_box, mock_line, mock_text};
                        render_lotus_ui(painter, vis);
                        assert(mc.draws > 10);
                    }
                }
            }
            vis.set_idx = 0;
            vis.key = 0;
            vis.key_minor = 0;
            continue;
        }
        if (fk == FOCUS_KEY) {
            for (int km = 0; km <= 1; ++km) {
                vis.key_minor = km;
                for (int k = 0; k < 12; ++k) {
                    vis.key = k;
                    MockUICanvas mc;
                    LotusPainter painter{&mc, mock_box, mock_line, mock_text};
                    render_lotus_ui(painter, vis);
                    assert(mc.draws > 10);
                }
            }
            vis.key = 0;
            vis.key_minor = 0;
            continue;
        }
        if (fk == FOCUS_VOICING) {
            for (int v = LOTUS_VOICING_MIN; v <= LOTUS_VOICING_MAX; ++v) {
                vis.voicing = v;
                for (int hc = 0; hc <= 1; ++hc) {
                    vis.has_chord = hc;
                    for (int ob = -2; ob <= 2; ob += 2) {
                        vis.master_octave = ob;
                        MockUICanvas mc;
                        LotusPainter painter{&mc, mock_box, mock_line, mock_text};
                        render_lotus_ui(painter, vis);
                        assert(mc.draws > 20);
                    }
                }
            }
            vis.has_chord = 1;
            vis.master_octave = 0;
            vis.voicing = 0;
            continue;
        }
        if (fk == FOCUS_BASS || fk == FOCUS_LEAD) {
            for (int sl = 0; sl <= 8; ++sl) {
                if (fk == FOCUS_BASS) vis.bass_slot = sl;
                else vis.lead_slot = sl;
                MockUICanvas mc;
                LotusPainter painter{&mc, mock_box, mock_line, mock_text};
                render_lotus_ui(painter, vis);
                assert(mc.draws > 12);
            }
            continue;
        }
        for (int r = 0; r < RATE_COUNT; ++r) {
            vis.rate_idx = r;
            vis.perform = (fk == FOCUS_PERFORM) ? (r + 3) : vis.perform;
            MockUICanvas mc;
            LotusPainter painter{&mc, mock_box, mock_line, mock_text};
            render_lotus_ui(painter, vis);
            assert(mc.draws > 8);
        }
    }
    // Verify T2 MAP across all 12 sets, both MAJ/MIN, and 12 keys
    vis.focus_kind = FOCUS_NONE;
    vis.active_tab = TAB_MAP;
    for (int s = 0; s < LOTUS_SET_COUNT; ++s) {
        vis.set_idx = s;
        for (int km = 0; km <= 1; ++km) {
            vis.key_minor = km;
            for (int k = 0; k < 12; ++k) {
                vis.key = k;
                MockUICanvas mc;
                LotusPainter painter{&mc, mock_box, mock_line, mock_text};
                render_lotus_ui(painter, vis);
                assert(mc.draws > 15);
            }
        }
    }
    vis.set_idx = 0;
    vis.key = 0;
    vis.key_minor = 0;

    for (int perf = 0; perf < PERF_COUNT; ++perf) {
        for (int r = 0; r < RATE_COUNT; ++r) {
            vis.active_tab = TAB_FEEL;
            vis.perform = perf;
            vis.rate_idx = r;
            vis.slop = (r & 1) ? 0 : 60;
            MockUICanvas mc;
            LotusPainter painter{&mc, mock_box, mock_line, mock_text};
            render_lotus_ui(painter, vis);
            assert(mc.draws > 10);
        }
    }
}

static void test_bass_lead_patches_and_live_revoice() {
    LotusEngine eng;
    eng.init_defaults();
    eng.extra_ready = 1;
    eng.live_sound = 0; // Live chord patch = P1
    eng.params.perform = PERF_BLOCK;
    eng.params.slop = 0;

    MockSynthHarness hw;
    LotusOpBuffer ops;

    // 1. Test Bass Menu Patch step (8 -> 1, including OFF=0 and live fallback on P1)
    eng.step_bass_menu_patch(1); // 8 -> OFF
    assert(eng.params.bass_mode == BASS_OFF);
    eng.step_bass_menu_patch(1); // OFF -> P1
    assert(eng.params.bass_slot == 1 && eng.params.bass_mode == BASS_SLASH && eng.bass_uses_extra() == 0);
    eng.step_bass_menu_patch(2); // P1 -> P3
    assert(eng.params.bass_slot == 3 && eng.bass_uses_extra() == 1);

    // 2. Test RH Sound routing (LIVE=0 / P1..P8) + confirm chords do NOT auto-play an extra lead note
    eng.step_rh_slot(2); // P2 -> P4
    assert(eng.params.lead_slot == 4 && eng.lead_uses_extra() == 1);
    eng.step_rh_slot(-4); // P4 -> LIVE (0)
    assert(eng.params.lead_slot == 0 && eng.lead_uses_extra() == 0);
    eng.step_rh_slot(2); // LIVE -> P2
    assert(eng.params.lead_slot == 2 && eng.lead_uses_extra() == 1);

    eng.params.chord_notes = 8; // Test 8-note chord capped cleanly at 6 live voices during BLOCK
    eng.params.rh_mode = RH_MELODY;

    ops.clear();
    eng.on_run(1, ops);
    eng.on_key(1, 0, 7, 60, 100, ops); // Chord + Bass (P3 only — zero auto-lead note)
    hw.apply(ops, 0);
    assert(hw.extra_on[2][48] == 1); // P3 Bass (C3=48, 1 octave below C4 tonic)
    assert(hw.active_synth_count() <= 6);
    assert(hw.active_extra_count() == 1); // Only Bass extra note on chord press

    // Play Right-Hand Melody note routed to RH Sound P2 (extra slot 1), then release cleanly
    ops.clear();
    eng.on_key(1, 0, 14, 67, 100, ops); // RH Melody (P2)
    hw.apply(ops, 1);
    assert(hw.active_extra_count() == 2); // Bass P3 + RH Melody P2

    ops.clear();
    eng.on_key(0, 0, 14, 67, 0, ops);
    hw.apply(ops, 5);
    assert(hw.active_extra_count() == 1); // Back to Bass P3 only

    // Turn Voicing dial (+1) while chord is held -> live revoice works with zero stuck notes
    eng.params.voicing = 1;
    ops.clear();
    eng.revoice_active_chord(ops);
    hw.apply(ops, 10);
    assert(hw.active_synth_count() >= 3 && hw.active_synth_count() <= 6);
    assert(hw.active_extra_count() == 1);

    // Release chord -> zero stuck notes
    ops.clear();
    eng.on_key(0, 0, 7, 60, 0, ops);
    hw.apply(ops, 15);
    assert(hw.active_synth_count() == 0);
    assert(hw.active_extra_count() == 0);

    // 3. Verify OP-1 Field Master Synth Keyboard Octave tracking (note_in sync + on_master_octave_step)
    eng.params.latch = 0;
    ops.clear();
    eng.on_key(1, 0, 7, 72, 100, ops); // C key (idx 7) played with master octave +1 -> note 72
    hw.apply(ops, 20);
    assert(eng.master_octave == 1);
    assert(hw.extra_on[2][60] == 1); // Bass shifted +1 oct (48 -> 60)
    ops.clear();
    eng.on_master_octave_step(-2, ops); // Hardware '-' octave twice while chord held -> master_octave = -1
    hw.apply(ops, 21);
    assert(eng.master_octave == -1);
    assert(hw.extra_on[2][36] == 1); // Bass shifted down to C2 (36)
    ops.clear();
    eng.on_key(0, 0, 7, 48, 0, ops);
    hw.apply(ops, 22);
    assert(hw.active_synth_count() == 0 && hw.active_extra_count() == 0);
}

static void test_tonic_on_c_and_master_octave() {
    // 1. Every set (12 sets x MAJ/MIN) anchors the I/i tonic chord (root==0) on keyboard 'C' (key 7).
    for (int s = 0; s < LOTUS_SET_COUNT; ++s) {
        for (int km = 0; km <= 1; ++km) {
            LotusResolvedChord rc;
            resolve_chord(LOTUS_SETS[s], 7, km, rc);
            assert(rc.root == 0 && "Key 7 (C) must always resolve to the I/i tonic chord!");
        }
    }

    // 2. Surrounding chords group cohesively around tonic_root_midi(key, oct) without mod12 wrap jumps.
    const int test_keys[6] = { 0, 5, 7, 9, 10, 11 }; // C, F, G, A, Bb, B
    for (int ki = 0; ki < 6; ++ki) {
        int key = test_keys[ki];
        int p_c[8] = {}, p_f[8] = {}, p_g[8] = {}, p_d[8] = {}, p_e[8] = {};
        LotusResolvedChord rc_c, rc_f, rc_g, rc_d, rc_e;
        resolve_chord(LOTUS_SETS[2], 7, 0, rc_c);  // I on C
        resolve_chord(LOTUS_SETS[2], 0, 0, rc_f);  // IV on F (root 5 -> signed -7)
        resolve_chord(LOTUS_SETS[2], 2, 0, rc_g);  // V on G (root 7 -> signed -5)
        resolve_chord(LOTUS_SETS[2], 9, 0, rc_d);  // ii on D (root 2 -> signed +2)
        resolve_chord(LOTUS_SETS[2], 11, 0, rc_e); // iii on E (root 4 -> signed +4)

        build_voicing(rc_c, key, 0, 0, 0, 3, 0, 0, p_c);
        build_voicing(rc_f, key, 0, 0, 0, 3, 0, 0, p_f);
        build_voicing(rc_g, key, 0, 0, 0, 3, 0, 0, p_g);
        build_voicing(rc_d, key, 0, 0, 0, 3, 0, 0, p_d);
        build_voicing(rc_e, key, 0, 0, 0, 3, 0, 0, p_e);

        int tonic = tonic_root_midi(key, 0);
        assert(p_c[0] == tonic);
        assert(p_f[0] == tonic - 7);
        assert(p_g[0] == tonic - 5);
        assert(p_d[0] == tonic + 2);
        assert(p_e[0] == tonic + 4);
    }

    // 3. Engine with smart_lead=1 cleanly shifts C tonic, surrounding chords, and bass across master_octave steps.
    LotusEngine eng;
    eng.init_defaults();
    eng.extra_ready = 1;
    eng.params.set_idx = 2; // Classic Pop triads
    eng.params.key = 7;     // G Major (tonic_root_midi(7, 0) == 55 = G3)
    eng.params.key_minor = 0;
    eng.params.smart_lead = 1;
    eng.params.perform = PERF_BLOCK;
    eng.params.slop = 0;

    MockSynthHarness hw;
    LotusOpBuffer ops;
    ops.clear();
    eng.on_run(1, ops);
    hw.apply(ops, 0);

    auto active_pitches_vec = [&]() {
        std::vector<int> v;
        LotusVisualState vis;
        eng.snapshot_visual(vis);
        for (int i = 0; i < vis.active_count; ++i) v.push_back(vis.active_pitches[i]);
        return v;
    };

    // Play a progression C(I) -> F(IV) -> C(I) to populate smart_lead prev_chord_pitches_
    ops.clear();
    eng.on_key(1, 0, 7, 60, 100, ops);
    eng.on_key(0, 0, 7, 60, 0, ops);
    eng.on_key(1, 0, 0, 53, 100, ops);
    eng.on_key(0, 0, 0, 53, 0, ops);
    eng.on_key(1, 0, 7, 60, 100, ops);
    hw.apply(ops, 1);

    std::vector<int> base_p = active_pitches_vec();
    LotusVisualState vis0;
    eng.snapshot_visual(vis0);
    assert(!base_p.empty() && vis0.bass_pitch == 55 - 12);

    // Master octave +1 while C chord held: smart_lead must transpose up +12 cleanly (not snap back)
    ops.clear();
    eng.on_master_octave_step(1, ops);
    hw.apply(ops, 2);
    std::vector<int> up1_p = active_pitches_vec();
    LotusVisualState vis1;
    eng.snapshot_visual(vis1);
    assert(eng.master_octave == 1);
    assert(up1_p.size() == base_p.size());
    for (size_t i = 0; i < base_p.size(); ++i) assert(up1_p[i] == base_p[i] + 12);
    assert(vis1.bass_pitch == vis0.bass_pitch + 12);

    // Master octave -2 while C chord held (to -1): must transpose down -24 cleanly from +1
    ops.clear();
    eng.on_master_octave_step(-2, ops);
    hw.apply(ops, 3);
    std::vector<int> dn1_p = active_pitches_vec();
    LotusVisualState vism1;
    eng.snapshot_visual(vism1);
    assert(eng.master_octave == -1);
    assert(dn1_p.size() == base_p.size());
    for (size_t i = 0; i < base_p.size(); ++i) assert(dn1_p[i] == base_p[i] - 12);
    assert(vism1.bass_pitch == vis0.bass_pitch - 12);

    // Release and verify key_down at note_in shifted to +2 detects master_octave = +2 and moves chord up +24 from base
    ops.clear();
    eng.on_key(0, 0, 7, 48, 0, ops);
    eng.on_key(1, 0, 7, 84, 100, ops); // C6 (60 + 24)
    hw.apply(ops, 4);
    assert(eng.master_octave == 2);
    std::vector<int> up2_p = active_pitches_vec();
    assert(up2_p.size() == base_p.size());
    for (size_t i = 0; i < base_p.size(); ++i) assert(up2_p[i] == base_p[i] + 24);

    // 4. UI renders cleanly on T1 MAIN & FOCUS_VOICING across full -4..+4 octave range
    for (int oct = LOTUS_OCT_MIN; oct <= LOTUS_OCT_MAX; ++oct) {
        LotusVisualState uiv;
        eng.snapshot_visual(uiv);
        uiv.master_octave = oct;
        uiv.active_tab = TAB_MAIN;
        uiv.focus_kind = FOCUS_NONE;
        MockUICanvas mc1;
        LotusPainter painter1{&mc1, mock_box, mock_line, mock_text};
        render_lotus_ui(painter1, uiv);
        assert(mc1.draws > 15);
        uiv.focus_kind = FOCUS_VOICING;
        MockUICanvas mc2;
        LotusPainter painter2{&mc2, mock_box, mock_line, mock_text};
        render_lotus_ui(painter2, uiv);
        assert(mc2.draws > 20);
    }

    ops.clear();
    eng.on_run(0, ops);
    hw.apply(ops, 5);
    assert(hw.active_synth_count() == 0 && hw.active_extra_count() == 0);
}

static void test_inst_menus_ui_render() {
    LotusEngine eng;
    eng.init_defaults();
    assert(eng.params.chord_notes == LOTUS_CHORD_NOTES_SET);
    eng.step_chord_notes(1);
    assert(eng.params.chord_notes == 3);
    eng.step_chord_notes(1);
    assert(eng.params.chord_notes == 4);
    eng.step_chord_notes(-2);
    assert(eng.params.chord_notes == LOTUS_CHORD_NOTES_SET);

    eng.params.chord_notes = 7;
    eng.params.rh_mode = RH_SCALE;
    eng.params.lead_slot = 4;
    LotusVisualState vis;
    eng.snapshot_visual(vis);

    // Test T4 INST across SET (0) and 3..8 note counts
    for (int i = 0; i <= 6; ++i) {
        vis.active_tab = TAB_INST;
        vis.active_menu = MENU_NONE;
        vis.chord_notes = (i == 0) ? LOTUS_CHORD_NOTES_SET : (i + 2);
        MockUICanvas mc;
        LotusPainter painter{&mc, mock_box, mock_line, mock_text};
        render_lotus_ui(painter, vis);
        assert(mc.draws > 20);
    }

    // Test Lead Menu and Bass Menu pinned overlays on T1 MAIN
    for (int m = MENU_LEAD; m <= MENU_BASS; ++m) {
        vis.active_tab = TAB_MAIN;
        vis.active_menu = m;
        MockUICanvas mc;
        LotusPainter painter{&mc, mock_box, mock_line, mock_text};
        render_lotus_ui(painter, vis);
        assert(mc.draws > 15);
    }
}

static void test_wake_on_first_detent() {
    // T1 MAIN consumes 1 detent when target overlay is not yet open
    int s = 1;
    assert(consume_wake_step(TAB_MAIN, FOCUS_NONE, FOCUS_KEY, s) == 1 && s == 0);
    s = -1;
    assert(consume_wake_step(TAB_MAIN, FOCUS_NONE, FOCUS_VOICING, s) == 1 && s == 0);

    // Switching from another overlay consumes 1 wake detent
    s = 1;
    assert(consume_wake_step(TAB_MAIN, FOCUS_KEY, FOCUS_PERFORM, s) == 1 && s == 0);

    // Already open on same overlay -> edits immediately
    s = 1;
    assert(consume_wake_step(TAB_MAIN, FOCUS_SET, FOCUS_SET, s) == 1 && s == 1);

    // Fast spin (+3) consumes wake detent + leaves +2 edits
    s = 3;
    assert(consume_wake_step(TAB_MAIN, FOCUS_NONE, FOCUS_SET, s) == 1 && s == 2);

    // Utility tabs (MAP/FEEL/MIX) never consume a wake detent
    s = 1;
    assert(consume_wake_step(TAB_MAP, FOCUS_NONE, FOCUS_KEY, s) == 1 && s == 1);
    assert(consume_wake_step(TAB_FEEL, FOCUS_NONE, FOCUS_PERFORM, s) == 1 && s == 1);
    assert(consume_wake_step(TAB_BASS, FOCUS_NONE, FOCUS_BASS, s) == 1 && s == 1);

    // Zero step returns 0 without opening focus
    s = 0;
    assert(consume_wake_step(TAB_MAIN, FOCUS_NONE, FOCUS_KEY, s) == 0 && s == 0);
}

int main() {
    test_math_helpers();
    test_all_sets_and_voicings();
    test_voice_leading_reduces_jump();
    test_strum_harp_arp_and_no_stuck_notes();
    test_up_down_playstyles();
    test_gap_scaling_and_tight_sloppy();
    test_ui_all_tabs();
    test_bass_lead_patches_and_live_revoice();
    test_tonic_on_c_and_master_octave();
    test_inst_menus_ui_render();
    test_wake_on_first_detent();
    std::printf("ALL LOTUS C++ TESTS PASSED (12 sets x 24 chords x 24 maj/min keys x 3-8 chord notes x 13 Orchid voicings, 12 playstyles, INST, UI).\n");
    return 0;
}
