#pragma once

#include "theme.hpp"

#include <cstdint>

namespace habit3ds {

struct Rect {
    int x = 0;
    int y = 0;
    int w = 0;
    int h = 0;

    constexpr bool contains(int px, int py) const noexcept {
        return px >= x && px < (x + w) && py >= y && py < (y + h);
    }
};

namespace ui {

void set_stereo_offset(int dx) noexcept;
void fill_rect(int x, int y, int w, int h, Color c);
void outline_rect(int x, int y, int w, int h, Color border, Color fill);
void draw_card(int x, int y, int w, int h, Color border, Color fill, Color outer_bg);
void draw_paper_card(int x, int y, int w, int h, Color border, Color fill, const ThemeTokens& t);
void draw_paper_bg(int w, int h, const ThemeTokens& t, bool dot_grid, bool notebook_spine);
void draw_washi_strip(int x, int y, int w, int h, Color pigment, const ThemeTokens& t);
void hline(int x, int y, int w, Color c);
void vline(int x, int y, int h, Color c);
void fill_circle(int cx, int cy, int r, Color c);

// Crisp minimalist checkbox & Japanese Hanko stationery stamp
void draw_checkbox(int x, int y, int size, bool checked, bool skipped, Color accent, const ThemeTokens& t);
void draw_hanko_stamp(int x, int y, int size, HabitStamp stamp, bool done, bool skipped, Color accent, const ThemeTokens& t);
void draw_task_circle(int x, int y, int size, bool done, bool high_prio, const ThemeTokens& t);

void draw_progress_bar(int x, int y, int w, int h, float ratio, Color fill, Color track);
void draw_heatmap_cell(int x, int y, int w, int h, uint8_t level, const HeatmapRamp& ramp, const ThemeTokens& t, bool selected);
void draw_battery(int x, int y, uint8_t level_0_to_5, bool charging, const ThemeTokens& t);

void draw_plant(int x, int y, uint8_t stage, const ThemeTokens& t);
void draw_mood_face(int cx, int cy, MoodLevel mood, bool active, const ThemeTokens& t);
void draw_star(int x, int y, bool filled, Color color, const ThemeTokens& t);
void draw_mastery_dots(int x, int y, uint8_t box_0_to_5, Color accent, const ThemeTokens& t);

} // namespace ui
} // namespace habit3ds
