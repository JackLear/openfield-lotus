#!/usr/bin/env python3
"""Render hardware-exact PNG screenshots of LOTUS's 480x224 OP-1 Field UI
plus a 300x240 transparent-background 5:4 thumbnail for the OpenField catalog.

Uses only the Python standard library + host C++ compiler (zero third-party deps).
"""

import math
import os
import re
import struct
import subprocess
import sys
import zlib

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BUILD_DIR = os.path.join(ROOT, "build")
IMG_DIR = os.path.join(ROOT, "docs", "img")
PAINT_CPP = os.path.join(ROOT, "open-field", "module", "build_r6b_paint.cpp")


def write_png(path, width, height, data, color_type=2):
    """Write an 8-bit PNG (color_type=2 RGB, color_type=6 RGBA)."""
    channels = 3 if color_type == 2 else 4
    stride = width * channels
    raw = bytearray()
    for y in range(height):
        raw.append(0)  # filter type 0 (None)
        raw.extend(data[y * stride : (y + 1) * stride])

    def chunk(ctype, payload):
        crc = zlib.crc32(ctype + payload) & 0xFFFFFFFF
        return struct.pack(">I", len(payload)) + ctype + payload + struct.pack(">I", crc)

    ihdr = struct.pack(">IIBBBBB", width, height, 8, color_type, 0, 0, 0)
    idat = zlib.compress(bytes(raw), level=9)
    png = b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", ihdr) + chunk(b"IDAT", idat) + chunk(b"IEND", b"")
    with open(path, "wb") as f:
        f.write(png)


def extract_op1f_font():
    """Extract the exact 95-glyph 5x7 FONT table from OpenField's build_r6b_paint.cpp."""
    with open(PAINT_CPP, "r", encoding="utf-8") as f:
        src = f.read()
    m = re.search(
        r"static const u8 FONT\[GLYPHS\]\[GLYPH_TALL\]\s*=\s*\{(.*?)\n\};",
        src,
        re.S,
    )
    if not m:
        raise RuntimeError(f"Could not find FONT table in {PAINT_CPP}")
    body = m.group(1)
    # Count initializer rows to ensure all 95 glyphs are present.
    rows = re.findall(r"\{\s*(?:0x[0-9a-fA-F]{2}\s*,?\s*){7}\}", body)
    if len(rows) != 95:
        raise RuntimeError(f"Expected 95 font glyphs, found {len(rows)}")
    out_path = os.path.join(BUILD_DIR, "op1f_font.h")
    with open(out_path, "w", encoding="utf-8") as f:
        f.write("#ifndef OP1F_FONT_H\n#define OP1F_FONT_H\n")
        f.write("enum { OP1F_GLYPH_WIDE = 5, OP1F_GLYPH_TALL = 7, OP1F_ADVANCE = 6, OP1F_FIRST_GLYPH = 0x20, OP1F_LAST_GLYPH = 0x7e, OP1F_GLYPHS = 95 };\n")
        f.write("static const unsigned char OP1F_FONT[OP1F_GLYPHS][OP1F_GLYPH_TALL] = {\n")
        for i, row in enumerate(rows):
            f.write(f"    {row}{',' if i + 1 < len(rows) else ''}\n")
        f.write("};\n#endif\n")
    return out_path


RENDER_CPP = r"""
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

#include "lotus_ui.h"
#include "op1f_font.h"

struct RgbCanvas {
    unsigned char px[LOTUS_SCREEN_W * LOTUS_SCREEN_H * 3];

    void clear(unsigned colour) {
        for (int y = 0; y < LOTUS_SCREEN_H; ++y)
            for (int x = 0; x < LOTUS_SCREEN_W; ++x)
                put(x, y, colour);
    }

    void put(int x, int y, unsigned colour) {
        if (x < 0 || x >= LOTUS_SCREEN_W || y < 0 || y >= LOTUS_SCREEN_H) return;
        unsigned r5 = (colour >> 11) & 0x1Fu;
        unsigned g6 = (colour >> 5) & 0x3Fu;
        unsigned b5 = colour & 0x1Fu;
        unsigned char r = (unsigned char)((r5 * 255u + 15u) / 31u);
        unsigned char g = (unsigned char)((g6 * 255u + 31u) / 63u);
        unsigned char b = (unsigned char)((b5 * 255u + 15u) / 31u);
        int idx = (y * LOTUS_SCREEN_W + x) * 3;
        px[idx + 0] = r;
        px[idx + 1] = g;
        px[idx + 2] = b;
    }
};

static void cb_box(void* ctx, int x, int y, int w, int h, unsigned colour) {
    auto* c = static_cast<RgbCanvas*>(ctx);
    for (int yy = y; yy < y + h; ++yy) {
        for (int xx = x; xx < x + w; ++xx) {
            c->put(xx, yy, colour);
        }
    }
}

static void cb_line(void* ctx, int x0, int y0, int x1, int y1, int width, unsigned colour) {
    auto* c = static_cast<RgbCanvas*>(ctx);
    if (width < 1) width = 1;
    int r0 = -(width / 2);
    int r1 = r0 + width - 1;
    int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
    int dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
    int err = dx + dy;
    for (;;) {
        for (int oy = r0; oy <= r1; ++oy) {
            for (int ox = r0; ox <= r1; ++ox) {
                c->put(x0 + ox, y0 + oy, colour);
            }
        }
        if (x0 == x1 && y0 == y1) break;
        int e2 = 2 * err;
        if (e2 >= dy) { err += dy; x0 += sx; }
        if (e2 <= dx) { err += dx; y0 += sy; }
    }
}

static int cb_text(void* ctx, int x, int y, const char* text, unsigned colour, int scale) {
    if (!text || scale < 1 || scale > 8) return 0;
    int n = (int)std::strlen(text);
    if (n == 0) return 0;
    for (int i = 0; i < n; ++i) {
        unsigned ch = (unsigned char)text[i];
        if (ch < (unsigned)OP1F_FIRST_GLYPH || ch > (unsigned)OP1F_LAST_GLYPH) ch = '?';
        const unsigned char* rows = OP1F_FONT[ch - OP1F_FIRST_GLYPH];
        int gx = x + i * OP1F_ADVANCE * scale;
        for (int r = 0; r < OP1F_GLYPH_TALL; ++r) {
            for (int b = 0; b < OP1F_GLYPH_WIDE; ++b) {
                if (rows[r] & (0x10u >> b)) {
                    cb_box(ctx, gx + b * scale, y + r * scale, scale, scale, colour);
                }
            }
        }
    }
    return (n * OP1F_ADVANCE - 1) * scale;
}

static void save_frame(const std::string& out_dir, const char* name, const LotusVisualState& vis) {
    RgbCanvas canvas;
    canvas.clear(COL_BG);
    LotusPainter painter{&canvas, cb_box, cb_line, cb_text};
    render_lotus_ui(painter, vis);
    std::string path = out_dir + "/" + name + ".rgb";
    FILE* f = std::fopen(path.c_str(), "wb");
    if (!f) {
        std::fprintf(stderr, "Failed to open %s\n", path.c_str());
        std::exit(1);
    }
    std::fwrite(canvas.px, 1, sizeof(canvas.px), f);
    std::fclose(f);
}

int main(int argc, char** argv) {
    if (argc < 2) return 1;
    std::string out_dir = argv[1];

    LotusOpBuffer ops;
    LotusVisualState vis;

    // 1. MAIN (NEO-SOUL, C MAJ, Cmaj9 5-petal blossom + live bass bar + STRUM v)
    {
        LotusEngine eng;
        eng.init_defaults();
        eng.extra_ready = 1;
        eng.params.set_idx = 4; // NEO-SOUL
        eng.params.key = 0;     // C MAJ
        eng.params.key_minor = 0;
        eng.params.perform = PERF_STRUM_DN;
        eng.params.chord_notes = LOTUS_CHORD_NOTES_SET;
        eng.params.bass_mode = BASS_SLASH;
        eng.params.bass_slot = 8;
        eng.params.slop = 0;
        ops.clear();
        eng.on_run(1, ops);
        eng.on_key(1, 0, 7, 60, 108, ops);
        for (u32 t = 1; t <= 24; ++t) { ops.clear(); eng.on_tick(t, 12000, 0, ops); }
        eng.snapshot_visual(vis);
        vis.active_tab = TAB_MAIN;
        vis.focus_kind = FOCUS_NONE;
        vis.spark_age[2] = 2;
        vis.spark_age[4] = 1;
        save_frame(out_dir, "main", vis);
    }

    // 2. VOICING overlay (4-octave mini keyboard, INV 1 on Cmaj9)
    {
        LotusEngine eng;
        eng.init_defaults();
        eng.extra_ready = 1;
        eng.params.set_idx = 4; // NEO-SOUL
        eng.params.key = 0;     // C MAJ
        eng.params.voicing = VOI_INV1;
        eng.params.smart_lead = 0;
        eng.params.chord_notes = LOTUS_CHORD_NOTES_SET;
        eng.params.alt_engine = ALT_BASS;
        eng.params.bass_mode = BASS_SLASH;
        eng.params.bass_slot = 8;
        eng.params.perform = PERF_BLOCK;
        eng.params.slop = 0;
        ops.clear();
        eng.on_run(1, ops);
        eng.on_key(1, 0, 7, 60, 108, ops);
        eng.snapshot_visual(vis);
        vis.active_tab = TAB_MAIN;
        vis.focus_kind = FOCUS_VOICING;
        save_frame(out_dir, "voicing", vis);
    }

    // 3. SET overlay (NEO-SOUL 05/12 with 4 signature chords + RH SCALE)
    {
        LotusEngine eng;
        eng.init_defaults();
        eng.extra_ready = 1;
        eng.params.set_idx = 4; // NEO-SOUL
        eng.params.key = 0;     // C MAJ
        eng.params.rh_mode = RH_SCALE;
        eng.snapshot_visual(vis);
        vis.active_tab = TAB_MAIN;
        vis.focus_kind = FOCUS_SET;
        save_frame(out_dir, "set", vis);
    }

    // 4. MAP tab (PSYCH POP, C MAJ, Cmaj7 held on 'C')
    {
        LotusEngine eng;
        eng.init_defaults();
        eng.extra_ready = 1;
        eng.params.set_idx = 0; // PSYCH POP
        eng.params.key = 0;     // C MAJ
        eng.params.perform = PERF_STRUM_DN;
        eng.params.slop = 0;
        ops.clear();
        eng.on_run(1, ops);
        eng.on_key(1, 0, 7, 60, 108, ops);
        eng.snapshot_visual(vis);
        vis.active_tab = TAB_MAP;
        vis.focus_kind = FOCUS_NONE;
        save_frame(out_dir, "map", vis);
    }

    // 5. FEEL tab (HARP ^v, WIDE gap, 25% slop, Latch ON, 120 BPM)
    {
        LotusEngine eng;
        eng.init_defaults();
        eng.extra_ready = 1;
        eng.params.perform = PERF_HARP_UD;
        eng.params.rate_idx = 6; // WIDE
        eng.params.slop = 25;
        eng.params.latch = 1;
        eng.tempo_x100 = 12000;
        eng.clock_source = 0;
        eng.snapshot_visual(vis);
        vis.active_tab = TAB_FEEL;
        vis.focus_kind = FOCUS_NONE;
        save_frame(out_dir, "feel", vis);
    }

    // 6. INST tab (SET chord notes, ALT B+L shared P8, SLASH, RH MAJOR, INV 1 AUTO)
    {
        LotusEngine eng;
        eng.init_defaults();
        eng.extra_ready = 1;
        eng.params.set_idx = 4; // NEO-SOUL
        eng.params.key = 0;
        eng.params.chord_notes = LOTUS_CHORD_NOTES_SET;
        eng.params.alt_engine = ALT_BOTH;
        eng.params.bass_mode = BASS_SLASH;
        eng.params.bass_slot = 8;
        eng.params.lead_slot = 2;
        eng.params.rh_mode = RH_SCALE;
        eng.params.voicing = VOI_INV1;
        eng.params.smart_lead = 1;
        eng.snapshot_visual(vis);
        vis.active_tab = TAB_INST;
        vis.focus_kind = FOCUS_NONE;
        save_frame(out_dir, "inst", vis);
    }

    // 7. ALT ENGINE menu overlay (Enc 4 click on MAIN showing minimal centered BASS / PATCH 8)
    {
        LotusEngine eng;
        eng.init_defaults();
        eng.extra_ready = 1;
        eng.params.alt_engine = ALT_BASS;
        eng.params.bass_mode = BASS_SLASH;
        eng.params.bass_slot = 8;
        eng.snapshot_visual(vis);
        vis.active_tab = TAB_MAIN;
        vis.active_menu = MENU_ALT;
        save_frame(out_dir, "alt", vis);
    }

    // 8. KEY overlay (Enc 1 Blue turn on MAIN showing Eb MAJ + 12-pip bar + MAJ/MIN pills)
    {
        LotusEngine eng;
        eng.init_defaults();
        eng.extra_ready = 1;
        eng.params.key = 3; // Eb
        eng.params.key_minor = 0;
        eng.params.latch = 1;
        eng.snapshot_visual(vis);
        vis.active_tab = TAB_MAIN;
        vis.focus_kind = FOCUS_KEY;
        save_frame(out_dir, "key", vis);
    }

    // 9. PERFORM overlay (Enc 4 Red turn on MAIN showing HARP ^v + WIDE gap arc)
    {
        LotusEngine eng;
        eng.init_defaults();
        eng.extra_ready = 1;
        eng.params.perform = PERF_HARP_UD;
        eng.params.rate_idx = 6; // WIDE
        eng.snapshot_visual(vis);
        vis.active_tab = TAB_MAIN;
        vis.focus_kind = FOCUS_PERFORM;
        save_frame(out_dir, "perform", vis);
    }

    return 0;
}
"""


def upscale_and_save_screen(rgb_path, png_path, scale=2, border_px=1):
    w_in, h_in = 480, 224
    with open(rgb_path, "rb") as f:
        src = f.read()
    assert len(src) == w_in * h_in * 3

    w_out = w_in * scale + border_px * 2
    h_out = h_in * scale + border_px * 2
    border_rgb = (0x28, 0x2B, 0x31)
    out = bytearray(w_out * h_out * 3)

    # Fill border background
    for i in range(0, len(out), 3):
        out[i] = border_rgb[0]
        out[i + 1] = border_rgb[1]
        out[i + 2] = border_rgb[2]

    for y in range(h_in):
        src_row_base = y * w_in * 3
        for x in range(w_in):
            r = src[src_row_base + x * 3]
            g = src[src_row_base + x * 3 + 1]
            b = src[src_row_base + x * 3 + 2]
            for sy in range(scale):
                oy = border_px + y * scale + sy
                out_row_base = oy * w_out * 3
                for sx in range(scale):
                    ox = border_px + x * scale + sx
                    idx = out_row_base + ox * 3
                    out[idx] = r
                    out[idx + 1] = g
                    out[idx + 2] = b

    write_png(png_path, w_out, h_out, out, color_type=2)


def draw_aa_segment(buf, w, h, x0, y0, x1, y1, radius, rgb):
    """Draw an anti-aliased line segment onto an RGBA bytearray buffer."""
    min_x = max(0, int(math.floor(min(x0, x1) - radius - 2)))
    max_x = min(w - 1, int(math.ceil(max(x0, x1) + radius + 2)))
    min_y = max(0, int(math.floor(min(y0, y1) - radius - 2)))
    max_y = min(h - 1, int(math.ceil(max(y0, y1) + radius + 2)))
    vx, vy = x1 - x0, y1 - y0
    seg_len2 = vx * vx + vy * vy
    sr, sg, sb = rgb

    for y in range(min_y, max_y + 1):
        py = y + 0.5
        for x in range(min_x, max_x + 1):
            px = x + 0.5
            if seg_len2 <= 1e-6:
                dist = math.hypot(px - x0, py - y0)
            else:
                t = ((px - x0) * vx + (py - y0) * vy) / seg_len2
                if t < 0.0:
                    t = 0.0
                elif t > 1.0:
                    t = 1.0
                cx = x0 + t * vx
                cy = y0 + t * vy
                dist = math.hypot(px - cx, py - cy)
            cov = radius + 0.7 - dist
            if cov <= 0.0:
                continue
            sa = 1.0 if cov >= 1.0 else cov
            idx = (y * w + x) * 4
            da = buf[idx + 3] / 255.0
            oa = sa + da * (1.0 - sa)
            if oa > 0.0:
                buf[idx + 0] = int(round((sr * sa + buf[idx + 0] * da * (1.0 - sa)) / oa))
                buf[idx + 1] = int(round((sg * sa + buf[idx + 1] * da * (1.0 - sa)) / oa))
                buf[idx + 2] = int(round((sb * sa + buf[idx + 2] * da * (1.0 - sa)) / oa))
                buf[idx + 3] = int(round(oa * 255.0))


def draw_aa_circle(buf, w, h, cx, cy, radius, rgb):
    min_x = max(0, int(math.floor(cx - radius - 2)))
    max_x = min(w - 1, int(math.ceil(cx + radius + 2)))
    min_y = max(0, int(math.floor(cy - radius - 2)))
    max_y = min(h - 1, int(math.ceil(cy + radius + 2)))
    sr, sg, sb = rgb
    for y in range(min_y, max_y + 1):
        py = y + 0.5
        for x in range(min_x, max_x + 1):
            px = x + 0.5
            dist = math.hypot(px - cx, py - cy)
            cov = radius + 0.7 - dist
            if cov <= 0.0:
                continue
            sa = 1.0 if cov >= 1.0 else cov
            idx = (y * w + x) * 4
            da = buf[idx + 3] / 255.0
            oa = sa + da * (1.0 - sa)
            if oa > 0.0:
                buf[idx + 0] = int(round((sr * sa + buf[idx + 0] * da * (1.0 - sa)) / oa))
                buf[idx + 1] = int(round((sg * sa + buf[idx + 1] * da * (1.0 - sa)) / oa))
                buf[idx + 2] = int(round((sb * sa + buf[idx + 2] * da * (1.0 - sa)) / oa))
                buf[idx + 3] = int(round(oa * 255.0))


def render_catalog_thumbnail(png_path):
    """Render a 300x240 RGBA transparent line-art Lotus thumbnail (exact 5:4 ratio).

    Designed for light mode: dark ink (#14161A) inverts cleanly in OpenField's dark mode
    while the OP-1 Field encoder accent dots preserve their hue.
    """
    w, h = 300, 240
    buf = bytearray(w * h * 4)  # Fully transparent

    ink = (0x14, 0x16, 0x1A)
    blue = (0x3C, 0x60, 0x87)
    ochre = (0xD9, 0x9E, 0x58)
    grey = (0x76, 0x7A, 0x82)
    red = (0xE5, 0x28, 0x17)

    cx = 150.0
    base_y = 178.0

    # Horizon line & sub-bass pulse bar
    draw_aa_segment(buf, w, h, 38.0, base_y + 12.0, 262.0, base_y + 12.0, 2.2, ink)
    draw_aa_segment(buf, w, h, 108.0, base_y + 24.0, 192.0, base_y + 24.0, 3.0, red)

    # 5 geometric lotus petals mirroring draw_lotus_blossom
    petals = [
        (-102.0, 102.0, 22.0, blue),
        (-52.0,   68.0, 25.0, ochre),
        (0.0,     44.0, 28.0, ink),
        (52.0,    68.0, 25.0, grey),
        (102.0,  102.0, 22.0, red),
    ]
    # Back petals first, center petal on top
    draw_order = [0, 4, 1, 3, 2]
    for idx in draw_order:
        dx, tip_y, bulge, tip_col = petals[idx]
        tip_x = cx + dx
        mid_x = (cx + tip_x) * 0.5
        mid_y = (base_y + tip_y) * 0.5
        # Perpendicular offset for wider geometric petals
        vx, vy = tip_x - cx, tip_y - base_y
        vlen = math.hypot(vx, vy)
        nx, ny = -vy / vlen, vx / vlen
        lx, ly = mid_x - nx * bulge, mid_y - ny * bulge
        rx, ry = mid_x + nx * bulge, mid_y + ny * bulge
        stroke = 3.6 if idx == 2 else 2.8
        draw_aa_segment(buf, w, h, cx, base_y, lx, ly, stroke, ink)
        draw_aa_segment(buf, w, h, lx, ly, tip_x, tip_y, stroke, ink)
        draw_aa_segment(buf, w, h, cx, base_y, rx, ry, stroke, ink)
        draw_aa_segment(buf, w, h, rx, ry, tip_x, tip_y, stroke, ink)

    # Crisp colored tip pips matching OP-1 Field encoder accents (center gets ring + dot)
    for idx, (dx, tip_y, _, tip_col) in enumerate(petals):
        tip_x = cx + dx
        if idx == 2:
            draw_aa_circle(buf, w, h, tip_x, tip_y, 7.5, ink)
            draw_aa_circle(buf, w, h, tip_x, tip_y, 4.0, blue)
        else:
            draw_aa_circle(buf, w, h, tip_x, tip_y, 5.2, tip_col)

    # Anchor base stem pip
    draw_aa_circle(buf, w, h, cx, base_y, 5.0, ink)

    write_png(png_path, w, h, buf, color_type=6)


def main():
    os.makedirs(BUILD_DIR, exist_ok=True)
    os.makedirs(IMG_DIR, exist_ok=True)

    extract_op1f_font()

    cpp_path = os.path.join(BUILD_DIR, "render_ui.cpp")
    bin_path = os.path.join(BUILD_DIR, "render_ui")
    with open(cpp_path, "w", encoding="utf-8") as f:
        f.write(RENDER_CPP)

    cxx = "clang++" if subprocess.call(["which", "clang++"], stdout=subprocess.DEVNULL) == 0 else "g++"
    subprocess.check_call([
        cxx, "-std=c++11", "-O2", "-Wall", "-Werror",
        f"-I{os.path.join(ROOT, 'src')}",
        f"-I{BUILD_DIR}",
        cpp_path, "-o", bin_path,
    ])
    subprocess.check_call([bin_path, BUILD_DIR])

    screens = ["main", "key", "set", "voicing", "perform", "alt", "map", "feel", "inst"]
    for name in screens:
        rgb_path = os.path.join(BUILD_DIR, f"{name}.rgb")
        png_path = os.path.join(IMG_DIR, f"{name}.png")
        upscale_and_save_screen(rgb_path, png_path, scale=2, border_px=1)
        size = os.path.getsize(png_path)
        print(f"wrote {os.path.relpath(png_path, ROOT)} ({size} bytes)")

    thumb_path = os.path.join(IMG_DIR, "thumb.png")
    render_catalog_thumbnail(thumb_path)
    tsize = os.path.getsize(thumb_path)
    print(f"wrote {os.path.relpath(thumb_path, ROOT)} ({tsize} bytes)")


if __name__ == "__main__":
    main()
