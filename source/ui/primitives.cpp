#include "primitives.hpp"

#include <algorithm>

#ifdef __3DS__
#include <citro2d.h>
#endif

namespace habit3ds {
namespace ui {

namespace { int g_stereo_dx = 0; }
void set_stereo_offset(int dx) noexcept { g_stereo_dx = dx; }

void fill_rect(int x, int y, int w, int h, Color c) {
#ifdef __3DS__
    if (w <= 0 || h <= 0) return;
    C2D_DrawRectSolid(static_cast<float>(x + g_stereo_dx), static_cast<float>(y), 0.5f,
                      static_cast<float>(w), static_cast<float>(h), c.abgr);
#else
    (void)x; (void)y; (void)w; (void)h; (void)c;
#endif
}

void outline_rect(int x, int y, int w, int h, Color border, Color fill) {
    if (w <= 0 || h <= 0) return;
    fill_rect(x, y, w, h, border);
    if (w > 2 && h > 2) {
        fill_rect(x + 1, y + 1, w - 2, h - 2, fill);
    }
}

void draw_card(int x, int y, int w, int h, Color border, Color fill, Color outer_bg) {
    if (w <= 4 || h <= 4) {
        outline_rect(x, y, w, h, border, fill);
        return;
    }
    outline_rect(x, y, w, h, border, fill);
    fill_rect(x,         y,         1, 1, outer_bg);
    fill_rect(x + w - 1, y,         1, 1, outer_bg);
    fill_rect(x,         y + h - 1, 1, 1, outer_bg);
    fill_rect(x + w - 1, y + h - 1, 1, 1, outer_bg);
    fill_rect(x + 1,     y + 1,     1, 1, border);
    fill_rect(x + w - 2, y + 1,     1, 1, border);
    fill_rect(x + 1,     y + h - 2, 1, 1, border);
    fill_rect(x + w - 2, y + h - 2, 1, 1, border);
}

// Tactile Japanese stationery card with subtle 1px warm paper shadow
void draw_paper_card(int x, int y, int w, int h, Color border, Color fill, const ThemeTokens& t) {
    if (t.mode != ThemeMode::HighContrast && w > 6 && h > 6) {
        fill_rect(x + 2, y + h,     w - 3, 1, t.card_shadow);
        fill_rect(x + w, y + 2,     1,     h - 3, t.card_shadow);
    }
    draw_card(x, y, w, h, border, fill, t.bg);
}

// Authentic Hobonichi dot-grid notebook paper background + optional left binding stitch
void draw_paper_bg(int w, int h, const ThemeTokens& t, bool dot_grid, bool notebook_spine) {
    fill_rect(0, 0, w, h, t.bg);
    if (dot_grid && t.mode != ThemeMode::HighContrast) {
        for (int y = 32; y < h - 8; y += 20) {
            for (int x = 14; x < w - 8; x += 20) {
                fill_rect(x, y, 1, 1, t.paper_dot);
            }
        }
    }
    if (notebook_spine && t.mode != ThemeMode::HighContrast) {
        // Delicate notebook left margin crease & thread stitch marks
        fill_rect(0, 24, 5, h - 24, t.surface_alt);
        vline(5, 24, h - 24, t.border);
        for (int sy = 36; sy < h - 12; sy += 24) {
            fill_rect(2, sy, 2, 7, t.border_strong);
        }
    }
}

void draw_washi_strip(int x, int y, int w, int h, Color pigment, const ThemeTokens& t) {
    Color soft = blend_color(t.surface, pigment, 155);
    fill_rect(x, y, w, h, soft);
    if (w >= 8 && h >= 3) {
        // Subtle torn-paper / washi-tape vertical sheen ticks
        Color hi = blend_color(soft, t.surface, 85);
        fill_rect(x + 2, y, 1, h, hi);
        fill_rect(x + w - 3, y, 1, h, hi);
    }
}

void hline(int x, int y, int w, Color c) { fill_rect(x, y, w, 1, c); }
void vline(int x, int y, int h, Color c) { fill_rect(x, y, 1, h, c); }

void fill_circle(int cx, int cy, int r, Color c) {
#ifdef __3DS__
    if (r <= 0) return;
    C2D_DrawCircleSolid(static_cast<float>(cx + g_stereo_dx), static_cast<float>(cy), 0.5f,
                        static_cast<float>(r), c.abgr);
#else
    (void)cx; (void)cy; (void)r; (void)c;
#endif
}

void draw_checkbox(int x, int y, int size, bool checked, bool skipped, Color accent, const ThemeTokens& t) {
    if (checked) {
        draw_card(x, y, size, size, accent, accent, t.surface);
        Color mark = theme::ink_on_accent(t.mode);
        int cx = x + size / 2;
        int cy = y + size / 2;
        fill_rect(cx - 4, cy,     2, 2, mark);
        fill_rect(cx - 2, cy + 2, 2, 2, mark);
        fill_rect(cx,     cy,     2, 2, mark);
        fill_rect(cx + 2, cy - 2, 2, 2, mark);
        fill_rect(cx + 3, cy - 4, 2, 2, mark);
    } else if (skipped) {
        draw_card(x, y, size, size, t.skip_marker, t.surface_alt, t.surface);
        fill_rect(x + 4, y + size / 2 - 1, size - 8, 2, t.skip_marker);
    } else {
        draw_card(x, y, size, size, t.border_strong, t.surface, t.surface);
    }
}

// Handcrafted Japanese Stationery Hanko Seal Stamp (Flower / Star / Heart / Leaf / Check)
void draw_hanko_stamp(int x, int y, int size, HabitStamp stamp, bool done, bool skipped, Color accent, const ThemeTokens& t) {
    int r  = size / 2;
    int cx = x + r;
    int cy = y + r;

    if (skipped) {
        fill_circle(cx, cy, r, t.skip_marker);
        fill_circle(cx, cy, r - 1, t.surface_alt);
        fill_rect(cx - 4, cy - 1, 8, 2, t.skip_marker);
        return;
    }

    if (!done) {
        // Soft un-stamped circular hanko ring waiting for ink
        fill_circle(cx, cy, r, t.border_strong);
        fill_circle(cx, cy, r - 1, t.surface);
        // Very faint ghost center dot
        fill_rect(cx - 1, cy - 1, 2, 2, t.border);
        return;
    }

    // Completed Hanko ink seal!
    Color ink = theme::ink_on_accent(t.mode);
    fill_circle(cx, cy, r, accent);
    // Subtle inner seal hairline for authentic hanko charm
    fill_circle(cx, cy, r - 1, blend_color(accent, ink, 38));
    fill_circle(cx, cy, r - 2, accent);

    switch (stamp) {
        case HabitStamp::Flower:
            // Cute 5-petal sakura blossom stamp
            fill_rect(cx - 1, cy - 4, 2, 2, ink); // top petal
            fill_rect(cx - 4, cy - 2, 2, 2, ink); // left-upper
            fill_rect(cx + 2, cy - 2, 2, 2, ink); // right-upper
            fill_rect(cx - 3, cy + 1, 2, 2, ink); // left-lower
            fill_rect(cx + 1, cy + 1, 2, 2, ink); // right-lower
            fill_rect(cx - 1, cy - 1, 2, 2, blend_color(ink, accent, 80)); // warm center
            break;

        case HabitStamp::Star:
            // Crisp pixel star stamp
            fill_rect(cx,     cy - 4, 1, 9, ink);
            fill_rect(cx - 4, cy - 1, 9, 2, ink);
            fill_rect(cx - 2, cy - 2, 5, 4, ink);
            fill_rect(cx - 3, cy + 2, 2, 2, ink);
            fill_rect(cx + 2, cy + 2, 2, 2, ink);
            break;

        case HabitStamp::Heart:
            // Cozy pixel heart stamp
            fill_rect(cx - 4, cy - 3, 3, 2, ink);
            fill_rect(cx + 1, cy - 3, 3, 2, ink);
            fill_rect(cx - 4, cy - 1, 8, 2, ink);
            fill_rect(cx - 3, cy + 1, 6, 2, ink);
            fill_rect(cx - 1, cy + 3, 2, 1, ink);
            break;

        case HabitStamp::Leaf:
            // Fresh botanical sprout/leaf stamp
            fill_rect(cx - 3, cy + 3, 2, 1, ink);
            fill_rect(cx - 2, cy + 1, 3, 2, ink);
            fill_rect(cx - 1, cy - 1, 4, 3, ink);
            fill_rect(cx,     cy - 3, 4, 3, ink);
            fill_rect(cx + 2, cy - 4, 2, 2, ink);
            // Tiny central vein
            fill_rect(cx - 1, cy + 1, 2, 1, accent);
            fill_rect(cx + 1, cy - 1, 1, 1, accent);
            break;

        case HabitStamp::Check:
        default:
            fill_rect(cx - 4, cy,     2, 2, ink);
            fill_rect(cx - 2, cy + 2, 2, 2, ink);
            fill_rect(cx,     cy,     2, 2, ink);
            fill_rect(cx + 2, cy - 2, 2, 2, ink);
            fill_rect(cx + 3, cy - 4, 2, 2, ink);
            break;
    }
}

void draw_task_circle(int x, int y, int size, bool done, bool high_prio, const ThemeTokens& t) {
    int r = size / 2;
    int cx = x + r;
    int cy = y + r;
    Color rim = done ? t.accent : (high_prio ? t.high_priority : t.border_strong);
    fill_circle(cx, cy, r, rim);
    if (done) {
        fill_circle(cx, cy, r - 3, theme::ink_on_accent(t.mode));
        fill_circle(cx, cy, r - 5, t.accent);
    } else {
        fill_circle(cx, cy, r - 1, t.surface);
    }
}

void draw_progress_bar(int x, int y, int w, int h, float ratio, Color fill, Color track) {
    fill_rect(x, y, w, h, track);
    float clamped = std::clamp(ratio, 0.0f, 1.0f);
    int fw = static_cast<int>(static_cast<float>(w) * clamped + 0.5f);
    if (fw > 0) fill_rect(x, y, fw, h, fill);
}

void draw_heatmap_cell(int x, int y, int w, int h, uint8_t level, const HeatmapRamp& ramp, const ThemeTokens& t, bool selected) {
    Color fill = (level <= 4) ? ramp[level] : t.surface_alt;
    if (selected) outline_rect(x, y, w, h, t.text_primary, fill);
    else fill_rect(x, y, w, h, fill);
    if (level == 5) fill_rect(x + 3, y + h / 2, w - 6, 1, t.skip_marker);
}

void draw_battery(int x, int y, uint8_t level_0_to_5, bool charging, const ThemeTokens& t) {
    outline_rect(x, y, 16, 8, t.text_muted, t.bg);
    fill_rect(x + 16, y + 2, 2, 4, t.text_muted);
    uint8_t lvl = level_0_to_5 > 5 ? 5 : level_0_to_5;
    int fw = (12 * static_cast<int>(lvl)) / 5;
    Color clr = charging ? t.accent : (lvl <= 1 ? t.danger : t.text_secondary);
    if (fw > 0) fill_rect(x + 2, y + 2, fw, 4, clr);
}

void draw_plant(int x, int y, uint8_t stage, const ThemeTokens& t) {
    bool mono = (t.mode == ThemeMode::RetroMono);
    bool hc   = (t.mode == ThemeMode::HighContrast);
    bool dark = !theme::is_light_theme(t.mode);

    Color pot_main  = mono ? Color::hex(0x435138) : (hc ? Color::hex(0x888888) : (dark ? Color::hex(0xC67B62) : Color::hex(0xCE7F63)));
    Color pot_rim   = mono ? Color::hex(0x1E261B) : (hc ? Color::hex(0xCCCCCC) : (dark ? Color::hex(0xDB947B) : Color::hex(0xB8674C)));
    Color pot_band  = mono ? Color::hex(0xD7DFC6) : (hc ? Color::hex(0xFFFFFF) : Color::hex(0xF6EAD9));
    Color soil_clr  = mono ? Color::hex(0x1E261B) : (hc ? Color::hex(0x555555) : Color::hex(0x6D4F3E));
    Color leaf_dark = mono ? Color::hex(0x1E261B) : (hc ? Color::hex(0xD4D4D4) : (dark ? Color::hex(0x66B07B) : Color::hex(0x4F8F60)));
    Color leaf_lite = mono ? Color::hex(0x435138) : (hc ? Color::hex(0xFFFFFF) : (dark ? Color::hex(0x8ED19E) : Color::hex(0x7BBB89)));
    Color petal_clr = mono ? Color::hex(0x1E261B) : (hc ? Color::hex(0xFFFFFF) : t.accent);
    Color center_c  = mono ? Color::hex(0xD7DFC6) : (hc ? Color::hex(0xFFD60A) : Color::hex(0xF3CB6E));

    // Cozy handmade ceramic terracotta pot with cream decorative stripe
    fill_rect(x + 6,  y + 23, 20, 4, pot_rim);
    fill_rect(x + 8,  y + 27, 16, 6, pot_main);
    fill_rect(x + 9,  y + 29, 14, 2, pot_band);
    fill_rect(x + 10, y + 33, 12, 4, pot_main);
    fill_rect(x + 10, y + 27, 2,  2, blend_color(pot_main, Color::hex(0xFFFFFF), 70));
    fill_rect(x + 8,  y + 22, 16, 2, soil_clr);

    if (stage == 0) {
        fill_rect(x + 14, y + 19, 4, 3, leaf_dark);
        fill_rect(x + 15, y + 18, 2, 1, leaf_lite);
        return;
    }
    if (stage == 1) {
        fill_rect(x + 15, y + 14, 2, 8, leaf_dark);
        fill_rect(x + 11, y + 13, 4, 3, leaf_lite);
        fill_rect(x + 17, y + 12, 4, 3, leaf_lite);
        return;
    }
    if (stage == 2) {
        fill_rect(x + 15, y + 10, 2, 12, leaf_dark);
        fill_rect(x + 9,  y + 15, 6, 3, leaf_dark);
        fill_rect(x + 10, y + 14, 4, 2, leaf_lite);
        fill_rect(x + 17, y + 13, 6, 3, leaf_dark);
        fill_rect(x + 18, y + 12, 4, 2, leaf_lite);
        fill_rect(x + 13, y + 8,  6, 3, leaf_lite);
        return;
    }

    fill_rect(x + 15, y + 9,  2, 13, leaf_dark);
    fill_rect(x + 8,  y + 16, 7, 3, leaf_dark);
    fill_rect(x + 9,  y + 15, 5, 2, leaf_lite);
    fill_rect(x + 17, y + 15, 7, 3, leaf_dark);
    fill_rect(x + 18, y + 14, 5, 2, leaf_lite);
    fill_rect(x + 11, y + 11, 4, 2, leaf_lite);
    fill_rect(x + 17, y + 11, 4, 2, leaf_lite);

    if (stage == 3) {
        fill_rect(x + 13, y + 4, 6, 6, petal_clr);
        fill_rect(x + 14, y + 3, 4, 2, blend_color(petal_clr, Color::hex(0xFFFFFF), 80));
        return;
    }

    fill_circle(x + 16, y + 3,  3, petal_clr);
    fill_circle(x + 12, y + 6,  3, petal_clr);
    fill_circle(x + 20, y + 6,  3, petal_clr);
    fill_circle(x + 13, y + 10, 3, petal_clr);
    fill_circle(x + 19, y + 10, 3, petal_clr);
    fill_circle(x + 16, y + 7,  2, center_c);
    fill_rect(x + 5,  y + 3, 2, 2, center_c);
    fill_rect(x + 25, y + 4, 2, 2, center_c);
}

void draw_mood_face(int cx, int cy, MoodLevel mood, bool active, const ThemeTokens& t) {
    Color mc = theme::mood_color(t.mode, mood);
    Color face_bg = active ? mc : t.surface;
    Color ink     = active ? theme::ink_on_accent(t.mode) : mc;

    fill_circle(cx, cy, 6, active ? mc : t.border_strong);
    fill_circle(cx, cy, 5, face_bg);
    fill_rect(cx - 3, cy - 2, 2, 2, ink);
    fill_rect(cx + 1, cy - 2, 2, 2, ink);

    switch (mood) {
        case MoodLevel::Awful:
            fill_rect(cx - 2, cy + 2, 4, 1, ink);
            fill_rect(cx - 3, cy + 3, 1, 1, ink);
            fill_rect(cx + 2, cy + 3, 1, 1, ink);
            break;
        case MoodLevel::Low:
            fill_rect(cx - 2, cy + 2, 2, 1, ink);
            fill_rect(cx,     cy + 3, 2, 1, ink);
            break;
        case MoodLevel::Calm:
            fill_rect(cx - 2, cy + 2, 4, 1, ink);
            break;
        case MoodLevel::Good:
            fill_rect(cx - 2, cy + 2, 4, 1, ink);
            fill_rect(cx - 3, cy + 1, 1, 1, ink);
            fill_rect(cx + 2, cy + 1, 1, 1, ink);
            break;
        case MoodLevel::Great:
            fill_rect(cx - 2, cy + 2, 4, 2, ink);
            fill_rect(cx - 3, cy + 1, 1, 1, ink);
            fill_rect(cx + 2, cy + 1, 1, 1, ink);
            break;
        case MoodLevel::None:
        default:
            break;
    }
}

void draw_star(int x, int y, bool filled, Color color, const ThemeTokens& t) {
    Color c = filled ? color : t.border_strong;
    fill_rect(x + 4, y + 0, 1, 9, c);
    fill_rect(x + 0, y + 3, 9, 2, c);
    fill_rect(x + 2, y + 2, 5, 4, c);
    fill_rect(x + 1, y + 6, 3, 2, c);
    fill_rect(x + 5, y + 6, 3, 2, c);
    if (!filled) fill_rect(x + 3, y + 3, 3, 2, t.surface);
}

void draw_mastery_dots(int x, int y, uint8_t box_0_to_5, Color accent, const ThemeTokens& t) {
    for (int i = 0; i < 5; ++i) {
        bool lit = (i < static_cast<int>(box_0_to_5));
        fill_rect(x + i * 6, y, 4, 4, lit ? accent : t.heat_empty);
    }
}

} // namespace ui
} // namespace habit3ds
