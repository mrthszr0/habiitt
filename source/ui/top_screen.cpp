#include "app_ui.hpp"

#include <algorithm>
#include <cstdio>
#include <string>

namespace habit3ds {
namespace app_ui {

namespace {

void render_top_status_bar(const UiContext& ctx, const ThemeTokens& t) {
    ui::fill_rect(0, 0, theme::kTopWidth, 24, t.surface);
    // Thin top washi ribbon for warm Japanese stationery character
    ui::fill_rect(0, 0, theme::kTopWidth, 2, blend_color(t.surface, t.accent, 175));
    ui::hline(0, 23, theme::kTopWidth, t.border);

    // Cute mini sakura/stamp emblem
    ui::fill_rect(8,  7,  4, 4, t.heat_empty);
    ui::fill_rect(13, 7,  4, 4, blend_color(t.heat_empty, t.accent, 145));
    ui::fill_rect(8,  12, 4, 4, t.accent);
    ui::fill_rect(13, 12, 4, 4, t.accent);

    std::string greet = greeting_for_hour(ctx.clock_hour, ctx.state.config.owner_name);
    font::draw_line(greet.c_str(), 22.0f, 6.0f, 0.65f, true, t.text_primary, font::Align::Left, 132.0f);

    std::string dstr = format_date_long_tr(ctx.state.selected_date);
    font::draw_line(dstr.c_str(), 238.0f, 6.0f, 0.62f, false, t.text_secondary, font::Align::Center, 134.0f);

    char clk[10];
    std::snprintf(clk, sizeof(clk), "%02d:%02d", ctx.clock_hour, ctx.clock_min);
    font::draw_line(clk, 392.0f, 6.0f, 0.65f, true, t.text_secondary, font::Align::Right, 42.0f);
    ui::draw_battery(334, 9, ctx.battery_level, ctx.charging, t);
}

void render_day_timeline_box(
    const AppState& st,
    Date d,
    int x, int y, int w, int h,
    const ThemeTokens& t
) {
    ui::draw_paper_card(x, y, w, h, t.border, t.surface, t);
    auto ids = st.agenda_for_date(d);
    char hdr[40];
    std::snprintf(hdr, sizeof(hdr), "Zaman Çizelgesi (%u)", static_cast<unsigned>(ids.size()));
    font::draw_line(hdr, static_cast<float>(x + 8), static_cast<float>(y + 6), 0.60f, true, t.text_primary, font::Align::Left, static_cast<float>(w - 16));
    ui::hline(x + 8, y + 21, w - 16, t.border);

    if (ids.empty()) {
        font::draw_line("Kayıt yok.", static_cast<float>(x + 8), static_cast<float>(y + 28), 0.60f, false, t.text_muted, font::Align::Left, static_cast<float>(w - 16));
        return;
    }

    int cy = y + 26 - static_cast<int>(st.top_scroll_y);
    int max_y = y + h - 14;
    for (uint32_t id : ids) {
        const AgendaItem* a = st.find_agenda_item(id);
        if (!a) continue;
        if (cy >= y + 22 && cy <= max_y) {
            bool done = (a->status == AgendaStatus::Completed);
            bool hi   = (a->priority == Priority::High && !done);
            if (hi) ui::fill_rect(x + 8, cy + 1, 2, 11, t.high_priority);
            else    ui::fill_rect(x + 8, cy + 4, 3, 3, done ? t.text_muted : t.accent);

            int tx = x + 15;
            if (a->is_time_blocked()) {
                std::string tr = calendar::format_time_range(*a->start_time, a->duration_min);
                font::draw_line(tr.c_str(), static_cast<float>(tx), static_cast<float>(cy), 0.54f, true,
                                done ? t.text_muted : t.accent, font::Align::Left, 64.0f);
                int title_x = tx + (a->duration_min > 0 ? 64 : 34);
                font::draw_line(a->title.c_str(), static_cast<float>(title_x), static_cast<float>(cy), 0.58f, false,
                                done ? t.text_muted : t.text_primary, font::Align::Left, static_cast<float>(x + w - title_x - 6));
            } else {
                font::draw_line(a->title.c_str(), static_cast<float>(tx), static_cast<float>(cy), 0.58f, false,
                                done ? t.text_muted : t.text_primary, font::Align::Left, static_cast<float>(w - 22));
            }
        }
        cy += 15;
    }
}

void render_upcoming_box(
    const AppState& st,
    Date d,
    int x, int y, int w, int h,
    const ThemeTokens& t
) {
    ui::draw_paper_card(x, y, w, h, t.border, t.surface, t);
    auto overdue  = st.overdue_agenda_items();
    auto upcoming = st.upcoming_agenda_items(d, 14);

    font::draw_line("Yaklaşanlar", static_cast<float>(x + 8), static_cast<float>(y + 6), 0.60f, true, t.text_primary, font::Align::Left, 80.0f);
    if (!overdue.empty()) {
        char ov[24];
        std::snprintf(ov, sizeof(ov), "Dünden: %u", static_cast<unsigned>(overdue.size()));
        font::draw_line(ov, static_cast<float>(x + w - 8), static_cast<float>(y + 6), 0.56f, true, t.high_priority, font::Align::Right, 64.0f);
    }
    ui::hline(x + 8, y + 21, w - 16, t.border);

    if (upcoming.empty()) {
        font::draw_line("14 günde kayıt yok.", static_cast<float>(x + 8), static_cast<float>(y + 28), 0.58f, false, t.text_muted, font::Align::Left, static_cast<float>(w - 16));
        return;
    }

    int cy = y + 26;
    int max_y = y + h - 13;
    for (uint32_t id : upcoming) {
        if (cy > max_y) break;
        const AgendaItem* a = st.find_agenda_item(id);
        if (!a) continue;
        std::string badge = calendar::format_due_badge_tr(a->date, st.today);
        if (a->priority == Priority::High) ui::fill_rect(x + 8, cy + 2, 2, 9, t.high_priority);
        font::draw_line(a->title.c_str(), static_cast<float>(x + 13), static_cast<float>(cy), 0.56f, false,
                        t.text_primary, font::Align::Left, static_cast<float>(w - 64));
        font::draw_line(badge.c_str(), static_cast<float>(x + w - 8), static_cast<float>(cy), 0.54f, true,
                        t.text_secondary, font::Align::Right, 46.0f);
        cy += 14;
    }
}

void render_heatmap_and_summary(const UiContext& ctx, const ThemeTokens& t) {
    const AppState& st = ctx.state;
    Date sel = st.selected_date;

    const Habit* focused = (ctx.focused_habit_id != 0) ? st.find_habit(ctx.focused_habit_id) : nullptr;

    uint8_t acc_idx = focused ? focused->accent_index : st.config.primary_accent;
    HeatmapRamp ramp = theme::build_heatmap_ramp(st.config.theme, acc_idx);
    MonthHeatmap hm = analytics::compute_month_heatmap(st.habits, st.logs, sel.year, sel.month, focused ? focused->id : 0);

    // Left page: Monthly Stamp/Heatmap Calendar
    ui::draw_paper_card(14, 32, 202, 196, t.border, t.surface, t);

    char hdr[48];
    std::snprintf(hdr, sizeof(hdr), "%s %d", month_name_tr(sel.month), static_cast<int>(sel.year));
    font::draw_line(hdr, 22.0f, 40.0f, 0.72f, true, t.text_primary, font::Align::Left, 114.0f);
    font::draw_line(focused ? focused->name.c_str() : "Genel Yoğunluk",
                    208.0f, 41.0f, 0.58f, false, t.text_secondary, font::Align::Right, 84.0f);
    ui::hline(22, 58, 186, t.border);

    const int gx = 21, gy = 78, cw = 24, ch = 20, gap = 3;
    for (int c = 0; c < 7; ++c) {
        int x = gx + c * (cw + gap);
        font::draw_line(weekday_short_tr(static_cast<uint8_t>(c)),
                        static_cast<float>(x + cw / 2), 62.0f, 0.54f, true, t.text_muted, font::Align::Center, 24.0f);
    }

    for (int r = 0; r < static_cast<int>(hm.grid.active_rows); ++r) {
        for (int c = 0; c < 7; ++c) {
            size_t idx = static_cast<size_t>(r * 7 + c);
            const auto& cell = hm.grid.cells[idx];
            int x = gx + c * (cw + gap);
            int y = gy + r * (ch + gap);
            if (!cell.in_month) {
                ui::fill_rect(x, y, cw, ch, t.bg);
                continue;
            }
            bool is_sel = (cell.date == sel);
            uint8_t lvl = hm.levels[idx];
            ui::draw_heatmap_cell(x, y, cw, ch, lvl, ramp, t, is_sel);

            char dbuf[4];
            std::snprintf(dbuf, sizeof(dbuf), "%u", static_cast<unsigned>(cell.date.day));
            Color num_clr = (lvl >= 3 && lvl <= 4)
                                ? theme::ink_on_accent(t.mode)
                                : t.text_secondary;
            font::draw_line(dbuf, static_cast<float>(x + cw / 2), static_cast<float>(y + 4),
                            0.58f, is_sel, num_clr, font::Align::Center, 22.0f);
        }
    }

    for (int k = 0; k < 5; ++k) {
        ui::fill_rect(144 + k * 12, 214, 9, 8, ramp[static_cast<size_t>(k)]);
    }
    font::draw_line("Az", 138.0f, 212.0f, 0.50f, false, t.text_muted, font::Align::Right, 24.0f);

    // Right page top card: Selected Habit + Hanko Stamp OR Day Overview + Living Potted Plant
    DaySummary ds = analytics::compute_day_summary(st.habits, st.logs, st.agenda, sel, st.today);
    uint8_t plant_stage = analytics::plant_stage_for_day(ds);
    bool draw_garden = st.config.show_garden;

    ui::draw_paper_card(224, 32, 164, 86, t.border, t.surface, t);
    if (focused) {
        HabitMetrics m = analytics::compute_habit_metrics(*focused, st.logs, sel);
        Color hc = theme::accent_color(st.config.theme, focused->accent_index);
        float text_w = draw_garden ? 92.0f : 128.0f;

        ui::draw_hanko_stamp(232, 38, 16, focused->stamp, true, false, hc, t);
        font::draw_line(focused->name.c_str(), 252.0f, 39.0f, 0.66f, true, t.text_primary, font::Align::Left, text_w);

        char s_cur[32], s_best[32], s_con[32];
        std::snprintf(s_cur,  sizeof(s_cur),  "%u gün seri", static_cast<unsigned>(m.current_streak));
        std::snprintf(s_best, sizeof(s_best), "En iyi: %ug", static_cast<unsigned>(m.best_streak));
        std::snprintf(s_con,  sizeof(s_con),  "%%%u", static_cast<unsigned>(m.consistency_pct));

        font::draw_line(s_cur,  232.0f, 58.0f, 0.78f, true,  hc, font::Align::Left, draw_garden ? 112.0f : 148.0f);
        font::draw_line(s_best, 232.0f, 78.0f, 0.54f, false, t.text_secondary, font::Align::Left, 76.0f);
        font::draw_line(s_con,  draw_garden ? 344.0f : 380.0f, 78.0f, 0.58f, true, t.text_primary, font::Align::Right, 38.0f);

        if (draw_garden) ui::draw_plant(350, 42, plant_stage, t);
        ui::draw_progress_bar(232, 98, 148, 4, static_cast<float>(m.consistency_pct) / 100.0f, hc, t.heat_empty);
        if (focused->time_slot != TimeSlot::Anytime) {
            font::draw_line(time_slot_name_tr(focused->time_slot), 232.0f, 104.0f, 0.48f, true, t.text_muted, font::Align::Left, 80.0f);
        }
    } else {
        float text_w = draw_garden ? 110.0f : 148.0f;
        font::draw_line("Gün Özeti", 232.0f, 38.0f, 0.68f, true, t.text_primary, font::Align::Left, text_w);
        char sum[48];
        std::snprintf(sum, sizeof(sum), "%u/%u alışkanlık",
                      static_cast<unsigned>(ds.habits_done),
                      static_cast<unsigned>(ds.habits_total));
        font::draw_line(sum, 232.0f, 57.0f, 0.64f, true, t.accent, font::Align::Left, text_w);

        MoodLevel ml = st.get_mood(sel);
        if (ml != MoodLevel::None) {
            ui::draw_mood_face(239, 82, ml, true, t);
            font::draw_line(mood_name_tr(ml), 250.0f, 76.0f, 0.56f, true, theme::mood_color(st.config.theme, ml), font::Align::Left, 92.0f);
        } else {
            char tbuf[32];
            std::snprintf(tbuf, sizeof(tbuf), "%u görev kaldı", static_cast<unsigned>(ds.tasks_open));
            font::draw_line(tbuf, 232.0f, 76.0f, 0.56f, false, t.text_secondary, font::Align::Left, text_w);
        }

        if (draw_garden) ui::draw_plant(350, 42, plant_stage, t);

        float ratio = (ds.habits_total > 0) ? (static_cast<float>(ds.habits_done) / static_cast<float>(ds.habits_total)) : 0.0f;
        ui::draw_progress_bar(232, 98, 148, 4, ratio, t.accent, t.heat_empty);
        if (draw_garden) {
            static constexpr const char* kStageLbl[5] = {"Tohum", "Filiz", "Yaprak", "Tomurcuk", "Çiçek Açtı"};
            font::draw_line(kStageLbl[plant_stage], 380.0f, 104.0f, 0.48f, false, t.text_muted, font::Align::Right, 80.0f);
        }
    }

    // Right page bottom card: Word of the Day + Daily Note Preview
    ui::draw_paper_card(224, 124, 164, 104, t.border, t.surface, t);
    const VocabEntry* wotd = st.config.show_daily_word ? analytics::pick_word_of_day(st.vocab, sel) : nullptr;
    int note_y = 132;
    if (wotd) {
        Color vc = theme::vocab_cat_color(st.config.theme, wotd->category);
        ui::fill_rect(232, 132, 3, 28, vc);
        font::draw_line("Günün Kelimesi", 240.0f, 130.0f, 0.50f, true, t.text_muted, font::Align::Left, 100.0f);
        font::draw_line(vocab_category_name_tr(wotd->category), 380.0f, 130.0f, 0.48f, true, vc, font::Align::Right, 54.0f);
        font::draw_line(wotd->word.c_str(), 240.0f, 142.0f, 0.64f, true, t.text_primary, font::Align::Left, 140.0f);
        font::draw_line(wotd->meaning.c_str(), 240.0f, 155.0f, 0.56f, false, vc, font::Align::Left, 140.0f);
        ui::hline(232, 170, 148, t.border);
        note_y = 175;
    } else {
        char sub[64];
        std::snprintf(sub, sizeof(sub), "%u/%u alışkanlık • %u görev",
                      static_cast<unsigned>(ds.habits_done),
                      static_cast<unsigned>(ds.habits_total),
                      static_cast<unsigned>(ds.tasks_open));
        font::draw_line(sub, 232.0f, 132.0f, 0.56f, true, t.text_primary, font::Align::Left, 148.0f);
        ui::hline(232, 148, 148, t.border);
        note_y = 154;
    }

    font::draw_line("Günlük Not", 232.0f, static_cast<float>(note_y), 0.54f, true, t.text_muted, font::Align::Left, 148.0f);
    std::string slug = calendar::format_iso(sel);
    const NoteDocument* dn = st.find_note(slug, NoteScope::Daily);
    if (!dn || dn->blocks.empty()) {
        font::draw_line("Not yok. X ile hızlı ekle.", 232.0f, static_cast<float>(note_y + 16), 0.56f, false, t.text_muted, font::Align::Left, 148.0f);
    } else {
        float y = static_cast<float>(note_y + 15);
        for (size_t i = 0; i < dn->blocks.size() && y < 216.0f; ++i) {
            const auto& b = dn->blocks[i];
            std::string prefix;
            if (b.kind == BlockKind::Checklist) prefix = b.checked ? "✓ " : "· ";
            else if (b.kind == BlockKind::Bullet) prefix = "- ";
            else if (b.kind == BlockKind::Heading1 || b.kind == BlockKind::Heading2) prefix = "# ";
            std::string line = prefix + b.text;
            font::draw_line(line.c_str(), 232.0f, y, 0.56f, b.kind == BlockKind::Heading1, t.text_secondary, font::Align::Left, 148.0f);
            y += 13.0f;
        }
    }
}

void render_settings_preview_top(const UiContext& ctx, const ThemeTokens& t) {
    const AppConfig& cfg = ctx.state.config;
    HeatmapRamp ramp = theme::build_heatmap_ramp(cfg.theme, cfg.primary_accent);

    ui::draw_paper_card(16, 34, 370, 194, t.accent, t.surface, t);
    ui::draw_washi_strip(150, 31, 102, 6, t.accent, t);

    std::string greet = greeting_for_hour(ctx.clock_hour, cfg.owner_name);
    font::draw_line(greet.c_str(), 28.0f, 44.0f, 0.84f, true, t.text_primary, font::Align::Left, 240.0f);

    char sub[64];
    std::snprintf(sub, sizeof(sub), "%s  ·  %s",
                  theme_name_tr(cfg.theme), accent_name_tr(cfg.primary_accent));
    font::draw_line(sub, 28.0f, 65.0f, 0.58f, true, t.accent, font::Align::Left, 260.0f);

    if (cfg.show_garden) ui::draw_plant(340, 42, 4, t);
    ui::hline(28, 86, 346, t.border);

    // Sample habit card with Japanese Hanko flower stamp
    ui::draw_card(28, 95, 168, 54, t.border, t.bg, t.surface);
    ui::draw_hanko_stamp(36, 105, 18, HabitStamp::Flower, true, false, t.accent, t);
    font::draw_line("İngilizce Okuma", 60.0f, 104.0f, 0.62f, true, t.text_primary, font::Align::Left, 126.0f);
    font::draw_line("14 gün seri · %92", 60.0f, 120.0f, 0.50f, false, t.accent, font::Align::Left, 126.0f);
    ui::draw_progress_bar(36, 137, 150, 4, 0.85f, t.accent, t.heat_empty);

    // Sample vocab card
    ui::draw_card(204, 95, 170, 54, t.border, t.bg, t.surface);
    font::draw_line("serene", 214.0f, 103.0f, 0.70f, true, t.text_primary, font::Align::Left, 120.0f);
    ui::draw_star(354, 104, true, t.accent, t);
    font::draw_line("sakin, huzurlu", 214.0f, 121.0f, 0.56f, true, t.accent, font::Align::Left, 150.0f);
    ui::draw_mastery_dots(214, 137, 4, t.accent, t);

    // Hanko stamps showcase + color ramp
    font::draw_line("Kırtasiye Damgaları", 28.0f, 158.0f, 0.52f, true, t.text_muted, font::Align::Left, 130.0f);
    for (int s = 0; s < kHabitStampCount; ++s) {
        ui::draw_hanko_stamp(28 + s * 28, 174, 18, static_cast<HabitStamp>(s), true, false, t.accent, t);
    }

    font::draw_line("Ruh Hali & Tonlar", 204.0f, 158.0f, 0.52f, true, t.text_muted, font::Align::Left, 130.0f);
    for (int m = 1; m <= 5; ++m) {
        ui::draw_mood_face(214 + (m - 1) * 28, 181, static_cast<MoodLevel>(m), m == 5, t);
    }
    for (int k = 0; k < 5; ++k) {
        ui::fill_rect(28 + k * 24, 198, 20, 6, ramp[static_cast<size_t>(k)]);
    }

    font::draw_line("Habit3DS v7.0 · Kırtasiye Önizleme", 374.0f, 198.0f, 0.50f, false, t.text_muted, font::Align::Right, 180.0f);
}

void render_calendar_month_and_timeline(const UiContext& ctx, const ThemeTokens& t) {
    const AppState& st = ctx.state;
    Date sel = st.selected_date;
    MonthGrid g = calendar::build_month_grid(sel.year, sel.month);
    HeatmapRamp ramp = theme::build_heatmap_ramp(st.config.theme, st.config.primary_accent);
    MonthHeatmap hm = analytics::compute_month_heatmap(st.habits, st.logs, sel.year, sel.month, 0);

    ui::draw_paper_card(14, 32, 220, 196, t.border, t.surface, t);
    char hdr[48];
    std::snprintf(hdr, sizeof(hdr), "%s %d", month_name_tr(sel.month), static_cast<int>(sel.year));
    font::draw_line(hdr, 22.0f, 39.0f, 0.70f, true, t.text_primary, font::Align::Left, 128.0f);
    font::draw_line("Aylık", 226.0f, 40.0f, 0.56f, true, t.accent, font::Align::Right, 60.0f);
    ui::hline(22, 56, 204, t.border);

    const int gx = 20, gy = 74, cw = 27, ch = 22, gap = 3;
    for (int c = 0; c < 7; ++c) {
        font::draw_line(weekday_short_tr(static_cast<uint8_t>(c)),
                        static_cast<float>(gx + c * (cw + gap) + cw / 2), 60.0f, 0.52f, true, t.text_muted, font::Align::Center, 26.0f);
    }

    for (int r = 0; r < static_cast<int>(g.active_rows); ++r) {
        for (int c = 0; c < 7; ++c) {
            size_t idx = static_cast<size_t>(r * 7 + c);
            const auto& cell = g.cells[idx];
            int x = gx + c * (cw + gap);
            int y = gy + r * (ch + gap);
            if (!cell.in_month) {
                ui::fill_rect(x, y, cw, ch, t.bg);
                continue;
            }
            bool is_sel   = (cell.date == sel);
            bool is_today = (cell.date == st.today);
            Color bdr = is_sel ? t.accent : (is_today ? t.border_strong : t.border);
            Color fl  = is_sel ? t.accent_subtle : t.surface;
            ui::outline_rect(x, y, cw, ch, bdr, fl);

            char db[4];
            std::snprintf(db, sizeof(db), "%u", static_cast<unsigned>(cell.date.day));
            font::draw_line(db, static_cast<float>(x + 4), static_cast<float>(y + 2), 0.58f, is_sel || is_today,
                            is_sel ? t.accent : t.text_primary, font::Align::Left, 18.0f);

            uint8_t lvl = hm.levels[idx];
            if (lvl > 0) {
                ui::fill_rect(x + 3, y + ch - 4, 10, 2, (lvl <= 4) ? ramp[lvl] : t.skip_marker);
            }
            DayAgendaStats ast = st.day_agenda_stats(cell.date);
            uint16_t open_total = static_cast<uint16_t>(ast.open_tasks + ast.open_timed);
            if (open_total > 0) {
                Color dot_clr = (ast.high_prio_open > 0) ? t.high_priority : t.text_secondary;
                ui::fill_rect(x + cw - 6, y + ch - 5, 3, 3, dot_clr);
                if (open_total >= 2) ui::fill_rect(x + cw - 10, y + ch - 5, 3, 3, t.accent);
            }
        }
    }

    ui::fill_rect(22, 215, 10, 3, t.accent);
    font::draw_line("Alışkanlık", 36.0f, 212.0f, 0.50f, false, t.text_muted, font::Align::Left, 54.0f);
    ui::fill_rect(98, 215, 4, 4, t.high_priority);
    font::draw_line("Ajanda", 106.0f, 212.0f, 0.50f, false, t.text_muted, font::Align::Left, 50.0f);

    render_day_timeline_box(st, sel, 242, 32, 146, 108, t);
    render_upcoming_box(st, sel, 242, 148, 146, 80, t);
}

void render_calendar_week_and_timeline(const UiContext& ctx, const ThemeTokens& t) {
    const AppState& st = ctx.state;
    Date sel = st.selected_date;
    WeekStrip ws = calendar::build_week_strip(sel);
    HeatmapRamp ramp = theme::build_heatmap_ramp(st.config.theme, st.config.primary_accent);

    ui::draw_paper_card(14, 32, 374, 68, t.border, t.surface, t);
    char hdr[48];
    std::snprintf(hdr, sizeof(hdr), "Haftalık Görünüm · %u–%u %s",
                  static_cast<unsigned>(ws.days[0].day),
                  static_cast<unsigned>(ws.days[6].day),
                  month_short_tr(ws.days[6].month));
    font::draw_line(hdr, 22.0f, 37.0f, 0.62f, true, t.text_primary, font::Align::Left, 240.0f);
    font::draw_line("Haftalık", 380.0f, 38.0f, 0.56f, true, t.accent, font::Align::Right, 70.0f);

    const int sx = 20, sy = 53, col_w = 50, gap = 2;
    for (int i = 0; i < 7; ++i) {
        Date d = ws.days[static_cast<size_t>(i)];
        int x = sx + i * (col_w + gap);
        bool is_sel = (d == sel);
        bool is_tod = (d == st.today);
        ui::outline_rect(x, sy, col_w, 42, is_sel ? t.accent : (is_tod ? t.border_strong : t.border),
                         is_sel ? t.accent_subtle : t.bg);

        char top_l[16];
        std::snprintf(top_l, sizeof(top_l), "%s %u", weekday_short_tr(static_cast<uint8_t>(i)), static_cast<unsigned>(d.day));
        font::draw_line(top_l, static_cast<float>(x + col_w / 2), static_cast<float>(sy + 4),
                        0.54f, is_sel || is_tod, is_sel ? t.accent : t.text_primary, font::Align::Center, 46.0f);

        DaySummary ds = analytics::compute_day_summary(st.habits, st.logs, st.agenda, d, st.today);
        float hratio = (ds.habits_total > 0) ? (static_cast<float>(ds.habits_done) / static_cast<float>(ds.habits_total)) : 0.0f;
        ui::draw_progress_bar(x + 5, sy + 20, col_w - 10, 3, hratio, ramp[4], t.heat_empty);

        DayAgendaStats ast = st.day_agenda_stats(d);
        uint16_t open_all = static_cast<uint16_t>(ast.open_tasks + ast.open_timed);
        char task_l[16];
        if (open_all > 0) std::snprintf(task_l, sizeof(task_l), "%u görev", static_cast<unsigned>(open_all));
        else if (ast.done_count > 0) std::snprintf(task_l, sizeof(task_l), "✓ %u", static_cast<unsigned>(ast.done_count));
        else std::snprintf(task_l, sizeof(task_l), "—");
        font::draw_line(task_l, static_cast<float>(x + col_w / 2), static_cast<float>(sy + 27),
                        0.50f, ast.high_prio_open > 0,
                        ast.high_prio_open > 0 ? t.high_priority : t.text_muted, font::Align::Center, 46.0f);
    }

    render_day_timeline_box(st, sel, 14, 108, 220, 120, t);
    render_upcoming_box(st, sel, 242, 108, 146, 120, t);
}

void render_trend_view(const UiContext& ctx, const ThemeTokens& t) {
    const AppState& st = ctx.state;
    auto trend = analytics::compute_30day_trend(st.habits, st.logs, st.selected_date, ctx.focused_habit_id);

    ui::draw_paper_card(14, 32, 374, 196, t.border, t.surface, t);
    font::draw_line("30 Günlük Tutarlılık Eğilimi", 26.0f, 42.0f, 0.74f, true, t.text_primary, font::Align::Left, 240.0f);

    uint32_t sum = 0;
    for (uint8_t v : trend) sum += v;
    char avg[28];
    std::snprintf(avg, sizeof(avg), "Ort. %%%u", static_cast<unsigned>(sum / 30u));
    font::draw_line(avg, 376.0f, 42.0f, 0.70f, true, t.accent, font::Align::Right, 90.0f);

    const int cx = 26, cy = 72, cw = 350, ch = 128;
    ui::hline(cx, cy, cw, t.border);
    ui::hline(cx, cy + ch / 2, cw, t.border);
    ui::hline(cx, cy + ch, cw, t.border_strong);

    int slot = cw / 30;
    int bw = std::max(4, slot - 3);
    for (int i = 0; i < 30; ++i) {
        int bh = (ch * static_cast<int>(trend[static_cast<size_t>(i)])) / 100;
        if (trend[static_cast<size_t>(i)] > 0 && bh < 2) bh = 2;
        Color bar_clr = (i == 29) ? t.accent : blend_color(t.heat_empty, t.accent, 185);
        if (bh > 0) ui::fill_rect(cx + i * slot + 2, cy + ch - bh, bw, bh, bar_clr);
    }
    font::draw_line("-30 gün", 26.0f, 206.0f, 0.56f, false, t.text_muted, font::Align::Left, 60.0f);
    font::draw_line("Seçili gün", 376.0f, 206.0f, 0.56f, false, t.text_muted, font::Align::Right, 80.0f);
}

void render_note_reader(const UiContext& ctx, const ThemeTokens& t) {
    const AppState& st = ctx.state;
    const NoteDocument* doc = nullptr;

    bool in_notes = (st.active_tab == MainTab::Agenda && st.agenda_section == AgendaSection::Notes);
    if (in_notes) {
        if (st.notes_editing) {
            doc = st.find_note(st.active_note.slug, st.active_note.scope);
        } else if (ctx.has_preview_note) {
            doc = st.find_note(ctx.preview_note.slug, ctx.preview_note.scope);
        }
    }
    if (!doc) {
        std::string slug = calendar::format_iso(st.selected_date);
        doc = st.find_note(slug, NoteScope::Daily);
    }

    ui::draw_paper_card(14, 30, 374, 200, t.border, t.surface, t);

    if (!doc) {
        std::string slug = calendar::format_iso(st.selected_date);
        char hdr[64];
        std::snprintf(hdr, sizeof(hdr), "Günlük Not — %s", slug.c_str());
        font::draw_line(hdr, 24.0f, 38.0f, 0.72f, true, t.text_primary, font::Align::Left, 340.0f);
        ui::hline(22, 56, 358, t.border);
        font::draw_line("Not yok. A veya + Not ile hemen yazabilirsin.", 200.0f, 130.0f, 0.66f, false, t.text_muted, font::Align::Center, 340.0f);
        return;
    }

    int tx = 24;
    if (doc->pinned) {
        ui::fill_rect(22, 39, 3, 12, t.accent);
        tx = 30;
    }
    std::string disp_title = doc->title.empty() ? doc->slug : doc->title;
    font::draw_line(disp_title.c_str(), static_cast<float>(tx), 37.0f, 0.74f, true, t.text_primary, font::Align::Left, 224.0f);

    uint32_t words = markdown::count_words(*doc);
    uint32_t chk_tot = doc->count_checklist_total();
    uint32_t chk_don = doc->count_checklist_done();
    char stats[48];
    if (chk_tot > 0) {
        std::snprintf(stats, sizeof(stats), "%u/%u madde · %u kelime",
                      static_cast<unsigned>(chk_don), static_cast<unsigned>(chk_tot), static_cast<unsigned>(words));
    } else {
        std::snprintf(stats, sizeof(stats), "%u blok · %u kelime",
                      static_cast<unsigned>(doc->blocks.size()), static_cast<unsigned>(words));
    }
    font::draw_line(stats, 378.0f, 39.0f, 0.54f, true, t.text_muted, font::Align::Right, 136.0f);

    auto draw_meta_pills = [&]() {
        int px = 24;
        const int py = 54;
        if (doc->scope == NoteScope::Inbox) {
            ui::outline_rect(px, py, 74, 14, t.border, t.surface_alt);
            font::draw_line("Gelen Kutusu", static_cast<float>(px + 37), static_cast<float>(py + 2), 0.50f, true, t.accent, font::Align::Center, 70.0f);
            px += 78;
        } else if (doc->linked_date.has_value()) {
            std::string ds = calendar::format_iso(*doc->linked_date);
            ui::outline_rect(px, py, 64, 14, t.border, t.bg);
            font::draw_line(ds.c_str(), static_cast<float>(px + 32), static_cast<float>(py + 2), 0.50f, false, t.text_secondary, font::Align::Center, 60.0f);
            px += 68;
        }
        if (!doc->folder.empty() && px < 320) {
            std::string fl = doc->folder + "/";
            int fw = static_cast<int>(font::measure_width(fl.c_str(), 0.50f, true)) + 10;
            if (fw > 76) fw = 76;
            ui::outline_rect(px, py, fw, 14, t.border, t.surface_alt);
            font::draw_line(fl.c_str(), static_cast<float>(px + fw / 2), static_cast<float>(py + 2), 0.50f, true, t.text_secondary, font::Align::Center, static_cast<float>(fw - 4));
            px += fw + 4;
        }
        for (const auto& tg : doc->tags) {
            if (px > 340) break;
            std::string tlbl = "#" + tg;
            int tw = static_cast<int>(font::measure_width(tlbl.c_str(), 0.50f, true)) + 10;
            if (px + tw > 378) break;
            ui::outline_rect(px, py, tw, 14, t.accent, t.accent_subtle);
            font::draw_line(tlbl.c_str(), static_cast<float>(px + tw / 2), static_cast<float>(py + 2), 0.50f, true, t.accent, font::Align::Center, static_cast<float>(tw - 4));
            px += tw + 4;
        }
    };

    draw_meta_pills();
    ui::hline(22, 72, 358, t.border);

    if (doc->blocks.empty()) {
        font::draw_line("Boş not. X veya + Blok ile ilk bloğu ekle.", 200.0f, 138.0f, 0.66f, false, t.text_muted, font::Align::Center, 340.0f);
        return;
    }

    const float view_top = 78.0f;
    const float view_bot = 222.0f;
    float y = view_top - st.top_scroll_y;
    float content_start = y;

    for (size_t i = 0; i < doc->blocks.size(); ++i) {
        const auto& b = doc->blocks[i];
        bool is_active_blk = (in_notes && st.notes_editing && static_cast<int>(i) == st.block_cursor);

        if (b.kind == BlockKind::Divider) {
            if (y >= view_top - 4.0f && y <= view_bot) {
                if (is_active_blk) ui::fill_rect(20, static_cast<int>(y), 2, 10, t.accent);
                ui::hline(26, static_cast<int>(y + 5.0f), 346, is_active_blk ? t.accent : t.border);
            }
            y += 12.0f;
            continue;
        }

        bool bold = (b.kind == BlockKind::Heading1 || b.kind == BlockKind::Heading2);
        float sc  = (b.kind == BlockKind::Heading1) ? 0.84f : ((b.kind == BlockKind::Heading2) ? 0.74f : 0.66f);
        Color clr = (b.kind == BlockKind::Quote) ? t.text_secondary : t.text_primary;
        float lx = 26.0f;

        if (is_active_blk && y >= view_top - 10.0f && y <= view_bot) {
            ui::fill_rect(19, static_cast<int>(std::max(view_top, y)), 2, 14, t.accent);
        }

        if (b.kind == BlockKind::Quote) {
            if (y >= view_top - 4.0f && y <= view_bot - 6.0f) ui::fill_rect(26, static_cast<int>(y + 1.0f), 2, 13, t.accent);
            lx = 34.0f;
        } else if (b.kind == BlockKind::Checklist) {
            if (y >= view_top - 4.0f && y <= view_bot - 6.0f) ui::draw_checkbox(26, static_cast<int>(y + 1.0f), 11, b.checked, false, t.accent, t);
            lx = 42.0f;
            if (b.checked) clr = t.text_muted;
        } else if (b.kind == BlockKind::Bullet) {
            if (y >= view_top - 4.0f && y <= view_bot - 6.0f) ui::fill_rect(28, static_cast<int>(y + 6.0f), 3, 3, t.text_muted);
            lx = 36.0f;
        }

        float h = font::draw_wrapped(b.text.c_str(), lx, y, 372.0f - lx, view_top, view_bot, sc, bold, clr);
        y += h + (b.kind == BlockKind::Heading1 ? 6.0f : 4.0f);
    }

    ui::fill_rect(15, 31, 372, 41, t.surface);
    if (doc->pinned) ui::fill_rect(22, 39, 3, 12, t.accent);
    font::draw_line(disp_title.c_str(), static_cast<float>(tx), 37.0f, 0.74f, true, t.text_primary, font::Align::Left, 224.0f);
    font::draw_line(stats, 378.0f, 39.0f, 0.54f, true, t.text_muted, font::Align::Right, 136.0f);
    draw_meta_pills();
    ui::hline(22, 72, 358, t.border);
    ui::fill_rect(14, 229, 374, 11, t.bg);
    ui::hline(14, 229, 374, t.border);

    float total_h = y - content_start;
    float view_h  = view_bot - view_top;
    if (total_h > view_h + 2.0f) {
        float max_scroll = total_h - view_h;
        float ratio = std::clamp(st.top_scroll_y / max_scroll, 0.0f, 1.0f);
        int thumb_h = std::max(16, static_cast<int>(view_h * (view_h / total_h)));
        int thumb_y = static_cast<int>(view_top) + static_cast<int>((view_h - static_cast<float>(thumb_h)) * ratio);
        ui::fill_rect(383, thumb_y, 2, thumb_h, t.border_strong);
    }
}

void render_16week_grid_view(const UiContext& ctx, const ThemeTokens& t) {
    const AppState& st = ctx.state;
    const Habit* focused = (ctx.focused_habit_id != 0) ? st.find_habit(ctx.focused_habit_id) : nullptr;
    uint8_t acc_idx = focused ? focused->accent_index : st.config.primary_accent;
    HeatmapRamp ramp = theme::build_heatmap_ramp(st.config.theme, acc_idx);
    ContributionGrid16w g = analytics::compute_16week_grid(st.habits, st.logs, st.selected_date, focused ? focused->id : 0);

    ui::draw_paper_card(14, 32, 374, 196, t.border, t.surface, t);
    std::string title = focused ? (focused->name + " · 16 Hafta") : "16 Haftalık Katkı Izgarası";
    font::draw_line(title.c_str(), 24.0f, 39.0f, 0.72f, true, t.text_primary, font::Align::Left, 230.0f);

    if (focused) {
        HabitMetrics m = analytics::compute_habit_metrics(*focused, st.logs, st.selected_date);
        char mstr[48];
        std::snprintf(mstr, sizeof(mstr), "%ug seri · %%%u tutarlılık",
                      static_cast<unsigned>(m.current_streak), static_cast<unsigned>(m.consistency_pct));
        font::draw_line(mstr, 378.0f, 40.0f, 0.60f, true, ramp[4], font::Align::Right, 144.0f);
    } else {
        char astr[32];
        std::snprintf(astr, sizeof(astr), "%u / 112 aktif gün", static_cast<unsigned>(g.active_days));
        font::draw_line(astr, 378.0f, 40.0f, 0.60f, true, ramp[4], font::Align::Right, 136.0f);
    }
    ui::hline(22, 56, 358, t.border);

    const int gx = 44, gy = 66, cw = 18, ch = 16, gap = 3;
    for (int row = 0; row < 7; ++row) {
        if (row == 0 || row == 2 || row == 4 || row == 6) {
            font::draw_line(weekday_short_tr(static_cast<uint8_t>(row)),
                            38.0f, static_cast<float>(gy + row * (ch + gap) + 3),
                            0.52f, true, t.text_muted, font::Align::Right, 26.0f);
        }
    }

    for (int col = 0; col < 16; ++col) {
        for (int row = 0; row < 7; ++row) {
            size_t idx = static_cast<size_t>(col * 7 + row);
            uint8_t lvl = g.levels[idx];
            int x = gx + col * (cw + gap);
            int y = gy + row * (ch + gap);
            if (lvl == 255u) {
                ui::outline_rect(x, y, cw, ch, t.border, t.bg);
                continue;
            }
            bool is_end = (calendar::add_days(g.start_monday, col * 7 + row) == st.selected_date);
            ui::draw_heatmap_cell(x, y, cw, ch, lvl, ramp, t, is_end);
        }
    }

    char rng[48];
    std::snprintf(rng, sizeof(rng), "%u %s – %u %s",
                  static_cast<unsigned>(g.start_monday.day), month_short_tr(g.start_monday.month),
                  static_cast<unsigned>(g.as_of.day), month_short_tr(g.as_of.month));
    font::draw_line(rng, 24.0f, 206.0f, 0.56f, false, t.text_muted, font::Align::Left, 150.0f);

    font::draw_line("Az", 292.0f, 206.0f, 0.52f, false, t.text_muted, font::Align::Right, 24.0f);
    for (int k = 0; k < 5; ++k) {
        ui::fill_rect(298 + k * 14, 207, 11, 9, ramp[static_cast<size_t>(k)]);
    }
    font::draw_line("Çok", 378.0f, 206.0f, 0.52f, false, t.text_muted, font::Align::Right, 24.0f);
}

void render_weekday_and_corr_view(const UiContext& ctx, const ThemeTokens& t) {
    const AppState& st = ctx.state;
    const Habit* focused = (ctx.focused_habit_id != 0) ? st.find_habit(ctx.focused_habit_id) : nullptr;
    uint8_t acc_idx = focused ? focused->accent_index : st.config.primary_accent;
    Color bar_acc = theme::accent_color(st.config.theme, acc_idx);

    ui::draw_paper_card(14, 32, 202, 196, t.border, t.surface, t);
    font::draw_line("Haftalık Dağılım (12 Hf)", 22.0f, 40.0f, 0.66f, true, t.text_primary, font::Align::Left, 186.0f);
    ui::hline(22, 56, 186, t.border);

    WeekdayBreakdown wb = analytics::compute_weekday_breakdown(st.habits, st.logs, st.selected_date, focused ? focused->id : 0, 84);
    const int bx = 22, by = 78, bh_max = 114, col_w = 22, gap = 5;
    ui::hline(bx, by + bh_max, 7 * col_w + 6 * gap, t.border_strong);

    for (int wd = 0; wd < 7; ++wd) {
        int x = bx + wd * (col_w + gap);
        uint8_t pct = wb.pct[static_cast<size_t>(wd)];
        int bh = (bh_max * static_cast<int>(pct)) / 100;
        if (pct > 0 && bh < 3) bh = 3;
        if (bh > 0) {
            ui::fill_rect(x, by + bh_max - bh, col_w, bh, (pct >= 70) ? bar_acc : blend_color(t.heat_empty, bar_acc, 165));
        }
        char pbuf[8];
        std::snprintf(pbuf, sizeof(pbuf), "%u", static_cast<unsigned>(pct));
        font::draw_line(pbuf, static_cast<float>(x + col_w / 2), static_cast<float>(by + bh_max - bh - 12),
                        0.50f, true, t.text_secondary, font::Align::Center, 24.0f);
        font::draw_line(weekday_short_tr(static_cast<uint8_t>(wd)),
                        static_cast<float>(x + col_w / 2), static_cast<float>(by + bh_max + 5),
                        0.52f, true, t.text_muted, font::Align::Center, 24.0f);
    }

    ui::draw_paper_card(224, 32, 164, 196, t.border, t.surface, t);
    font::draw_line("Korelasyonlar (60g)", 232.0f, 40.0f, 0.64f, true, t.text_primary, font::Align::Left, 148.0f);
    if (focused) {
        font::draw_line(focused->name.c_str(), 232.0f, 55.0f, 0.56f, false, bar_acc, font::Align::Left, 148.0f);
    }
    ui::hline(232, 69, 148, t.border);

    auto corrs = analytics::compute_correlations(st.habits, st.logs, st.agenda, st.selected_date, focused ? focused->id : 0, &st.moods);
    if (corrs.empty()) {
        font::draw_line("Yeterli kayıt yok.", 232.0f, 84.0f, 0.62f, false, t.text_muted, font::Align::Left, 148.0f);
        font::draw_line("Korelasyon için en az 2", 232.0f, 104.0f, 0.54f, false, t.text_muted, font::Align::Left, 148.0f);
        font::draw_line("tamamlanan ve 2 boş gün", 232.0f, 118.0f, 0.54f, false, t.text_muted, font::Align::Left, 148.0f);
        font::draw_line("gerekir.", 232.0f, 132.0f, 0.54f, false, t.text_muted, font::Align::Left, 148.0f);
    } else {
        int cy = 78;
        for (const auto& c : corrs) {
            ui::outline_rect(232, cy, 148, 42, t.border, t.bg);
            font::draw_line(c.label.c_str(), 238.0f, static_cast<float>(cy + 5), 0.60f, true, t.text_primary, font::Align::Left, 96.0f);
            char dbuf[16];
            std::snprintf(dbuf, sizeof(dbuf), "%+d%%", static_cast<int>(c.delta_pct));
            Color dclr = (c.delta_pct > 0) ? t.accent : ((c.delta_pct < 0) ? t.high_priority : t.text_muted);
            font::draw_line(dbuf, 374.0f, static_cast<float>(cy + 5), 0.64f, true, dclr, font::Align::Right, 42.0f);

            char detail[40];
            std::snprintf(detail, sizeof(detail), "Yapınca %%%u · Yoksa %%%u",
                          static_cast<unsigned>(c.with_pct), static_cast<unsigned>(c.without_pct));
            font::draw_line(detail, 238.0f, static_cast<float>(cy + 23), 0.52f, false, t.text_secondary, font::Align::Left, 138.0f);
            cy += 48;
        }
    }
}

void render_focus_timer_top(const UiContext& ctx, const ThemeTokens& t) {
    const FocusTimer& ft = ctx.focus_timer;
    std::string clk = ft.format_display_clock();

    if (ft.dim_active) {
        Color bg_dim   = Color::hex(0x050608);
        Color ink_dim  = Color::hex(0x636772);
        Color mute_dim = Color::hex(0x34373F);
        ui::fill_rect(0, 0, theme::kTopWidth, theme::kTopHeight, bg_dim);
        font::draw_line(clk.c_str(), 200.0f, 88.0f, 2.10f, true, ink_dim, font::Align::Center, 360.0f);
        ui::draw_progress_bar(100, 142, 200, 3, ft.phase_progress(), ink_dim, mute_dim);
        const char* lbl = ft.link_label.empty() ? "Serbest Odak" : ft.link_label.c_str();
        font::draw_line(lbl, 200.0f, 158.0f, 0.64f, false, mute_dim, font::Align::Center, 320.0f);
        font::draw_line("Pil tasarrufu • Uyanmak için dokun", 200.0f, 212.0f, 0.54f, false, mute_dim, font::Align::Center, 320.0f);
        return;
    }

    render_top_status_bar(ctx, t);
    ui::draw_paper_card(22, 34, 358, 192, t.border, t.surface, t);

    const char* phase_lbl = (ft.mode == FocusMode::Stopwatch)
                                ? "KRONOMETRE"
                                : ((ft.phase == FocusPhase::Work) ? "ODAK OTURUMU" : "MOLA");
    Color phase_clr = (ft.mode == FocusMode::Pomodoro && ft.phase == FocusPhase::Break) ? t.text_secondary : t.accent;
    font::draw_line(phase_lbl, 200.0f, 46.0f, 0.66f, true, phase_clr, font::Align::Center, 300.0f);

    const char* bound = ft.link_label.empty() ? "Serbest Odak" : ft.link_label.c_str();
    font::draw_line(bound, 200.0f, 64.0f, 0.72f, false, t.text_primary, font::Align::Center, 320.0f);

    font::draw_line(clk.c_str(), 200.0f, 94.0f, 2.20f, true, t.text_primary, font::Align::Center, 340.0f);

    ui::draw_progress_bar(48, 152, 304, 6, ft.phase_progress(), phase_clr, t.heat_empty);

    char sub[64];
    std::snprintf(sub, sizeof(sub), "Biriken odak: %u dk   ·   Tamamlanan tur: %u",
                  static_cast<unsigned>(ft.focused_minutes()),
                  static_cast<unsigned>(ft.cycles_completed));
    font::draw_line(sub, 200.0f, 174.0f, 0.62f, false, t.text_secondary, font::Align::Center, 320.0f);

    const char* state_txt = ft.running ? "Çalışıyor" : (ft.finished_session ? "Tur tamamlandı." : "Duraklatıldı");
    font::draw_line(state_txt, 200.0f, 198.0f, 0.60f, true, ft.running ? t.accent : t.text_muted, font::Align::Center, 240.0f);
}

void render_search_preview_top(const UiContext& ctx, const ThemeTokens& t) {
    ui::draw_paper_card(14, 32, 374, 196, t.border, t.surface, t);
    char hdr[88];
    if (ctx.search_query.empty()) {
        std::snprintf(hdr, sizeof(hdr), "Global Arama — Alışkanlık · Kelime · Ajanda · Not");
    } else {
        std::snprintf(hdr, sizeof(hdr), "Arama: \"%.34s\" (%u sonuç)",
                      ctx.search_query.c_str(), static_cast<unsigned>(ctx.search_hits.size()));
    }
    font::draw_line(hdr, 24.0f, 40.0f, 0.68f, true, t.text_primary, font::Align::Left, 354.0f);
    ui::hline(22, 58, 358, t.border);

    if (ctx.search_hits.empty()) {
        const char* msg = ctx.search_query.empty()
                              ? "Alışkanlık, İngilizce kelime, görev ve notlarda anında ara."
                              : "Eşleşen kayıt bulunamadı.";
        font::draw_line(msg, 200.0f, 130.0f, 0.64f, false, t.text_muted, font::Align::Center, 340.0f);
        return;
    }

    int idx = std::clamp(ctx.modal_cursor, 0, static_cast<int>(ctx.search_hits.size()) - 1);
    const SearchHit& hit = ctx.search_hits[static_cast<size_t>(idx)];
    const char* kind_lbl = (hit.kind == SearchHitKind::Habit)  ? "ALIŞKANLIK"
                         : ((hit.kind == SearchHitKind::Vocab) ? "KELİME"
                         : ((hit.kind == SearchHitKind::Agenda) ? "AJANDA" : "NOT"));

    ui::outline_rect(24, 68, 82, 16, t.accent, t.accent_subtle);
    font::draw_line(kind_lbl, 65.0f, 70.0f, 0.52f, true, t.accent, font::Align::Center, 78.0f);

    font::draw_line(hit.title.c_str(), 24.0f, 92.0f, 0.84f, true, t.text_primary, font::Align::Left, 352.0f);
    font::draw_line(hit.subtitle.c_str(), 24.0f, 114.0f, 0.64f, false, t.text_secondary, font::Align::Left, 352.0f);
    ui::hline(24, 134, 354, t.border);

    if (hit.kind == SearchHitKind::Vocab) {
        if (const VocabEntry* v = ctx.state.find_vocab(hit.id)) {
            Color vc = theme::vocab_cat_color(ctx.state.config.theme, v->category);
            font::draw_line(v->meaning.c_str(), 24.0f, 144.0f, 0.76f, true, vc, font::Align::Left, 352.0f);
            if (!v->example.empty()) {
                font::draw_wrapped(v->example.c_str(), 24.0f, 166.0f, 352.0f, 164.0f, 206.0f, 0.58f, false, t.text_secondary);
            }
        }
    } else if (hit.kind == SearchHitKind::Note) {
        if (const NoteDocument* doc = ctx.state.find_note(hit.note_ref.slug, hit.note_ref.scope)) {
            float y = 142.0f;
            for (size_t i = 0; i < doc->blocks.size() && y < 210.0f; ++i) {
                if (doc->blocks[i].kind == BlockKind::Divider) continue;
                font::draw_line(doc->blocks[i].text.c_str(), 24.0f, y, 0.60f, false, t.text_secondary, font::Align::Left, 352.0f);
                y += 15.0f;
            }
        }
    } else if (hit.kind == SearchHitKind::Habit) {
        if (const Habit* h = ctx.state.find_habit(hit.id)) {
            HabitMetrics m = analytics::compute_habit_metrics(*h, ctx.state.logs, ctx.state.today);
            char line[64];
            std::snprintf(line, sizeof(line), "Aktif seri: %u gün · En iyi: %u gün · Tutarlılık: %%%u",
                          static_cast<unsigned>(m.current_streak),
                          static_cast<unsigned>(m.best_streak),
                          static_cast<unsigned>(m.consistency_pct));
            font::draw_line(line, 24.0f, 146.0f, 0.64f, true, t.accent, font::Align::Left, 352.0f);
            ui::draw_progress_bar(24, 170, 352, 5, static_cast<float>(m.consistency_pct) / 100.0f, t.accent, t.heat_empty);
        }
    } else if (hit.kind == SearchHitKind::Agenda) {
        if (const AgendaItem* a = ctx.state.find_agenda_item(hit.id)) {
            std::string due = calendar::format_due_badge_tr(a->date, ctx.state.today);
            std::string line = "Tarih: " + calendar::format_iso(a->date) + " (" + due + ")";
            if (a->start_time.has_value()) line += " · " + calendar::format_time_range(*a->start_time, a->duration_min);
            font::draw_line(line.c_str(), 24.0f, 146.0f, 0.64f, false, t.text_primary, font::Align::Left, 352.0f);
        }
    }
    font::draw_line("A: Doğrudan kayda git   X: Yeni arama   B: Kapat", 200.0f, 212.0f, 0.52f, false, t.text_muted, font::Align::Center, 350.0f);
}

} // namespace

void render_top(const UiContext& ctx, int stereo_px) {
    ThemeTokens t = theme::make_tokens(ctx.state.config.theme, ctx.state.config.primary_accent);
    ui::set_stereo_offset(0);
    font::set_stereo_offset(0);

    if (ctx.modal == UiModal::FocusTimer && ctx.focus_timer.dim_active) {
        render_focus_timer_top(ctx, t);
        return;
    }

    ui::draw_paper_bg(theme::kTopWidth, theme::kTopHeight, t, ctx.state.config.dot_grid, true);

    if (ctx.modal == UiModal::FocusTimer) {
        ui::set_stereo_offset(stereo_px);
        font::set_stereo_offset(stereo_px);
        render_focus_timer_top(ctx, t);
        ui::set_stereo_offset(0);
        font::set_stereo_offset(0);
        return;
    }

    render_top_status_bar(ctx, t);

    ui::set_stereo_offset(stereo_px);
    font::set_stereo_offset(stereo_px);

    if (ctx.modal == UiModal::GlobalSearch) {
        render_search_preview_top(ctx, t);
        ui::set_stereo_offset(0);
        font::set_stereo_offset(0);
        return;
    }

    if (ctx.modal == UiModal::Settings) {
        render_settings_preview_top(ctx, t);
        ui::set_stereo_offset(0);
        font::set_stereo_offset(0);
        return;
    }

    if (ctx.modal == UiModal::VocabReview) {
        render_vocab_review_top(ctx, t);
        ui::set_stereo_offset(0);
        font::set_stereo_offset(0);
        return;
    }

    if (ctx.state.active_tab == MainTab::Vocab) {
        render_vocab_top(ctx, t);
        ui::set_stereo_offset(0);
        font::set_stereo_offset(0);
        return;
    }

    if (ctx.state.active_tab == MainTab::Analysis) {
        switch (ctx.state.analysis_view) {
            case AnalysisSubView::Trend30d:    render_trend_view(ctx, t);             break;
            case AnalysisSubView::WeekdayCorr: render_weekday_and_corr_view(ctx, t);  break;
            case AnalysisSubView::Grid16w:
            default:                           render_16week_grid_view(ctx, t);       break;
        }
        ui::set_stereo_offset(0);
        font::set_stereo_offset(0);
        return;
    }

    TopViewMode mode = ctx.state.top_mode;
    if (ctx.state.active_tab == MainTab::Agenda) {
        if (ctx.state.agenda_section == AgendaSection::Notes) {
            mode = TopViewMode::NotePreview;
        } else if (mode == TopViewMode::Heatmap || mode == TopViewMode::NotePreview) {
            mode = TopViewMode::Calendar;
        }
    }

    switch (mode) {
        case TopViewMode::Trend:
            render_trend_view(ctx, t);
            break;
        case TopViewMode::NotePreview:
            render_note_reader(ctx, t);
            break;
        case TopViewMode::Calendar:
            if (ctx.state.agenda_view == AgendaCalendarView::Week) {
                render_calendar_week_and_timeline(ctx, t);
            } else {
                render_calendar_month_and_timeline(ctx, t);
            }
            break;
        case TopViewMode::Heatmap:
        default:
            render_heatmap_and_summary(ctx, t);
            break;
    }
    ui::set_stereo_offset(0);
    font::set_stereo_offset(0);
}

} // namespace app_ui
} // namespace habit3ds
