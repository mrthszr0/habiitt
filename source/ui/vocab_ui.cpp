#include "app_ui.hpp"

#include <algorithm>
#include <cstdio>
#include <string>

#ifdef __3DS__
#include <3ds.h>
#else
#define KEY_A      (1u << 0)
#define KEY_B      (1u << 1)
#define KEY_SELECT (1u << 2)
#define KEY_START  (1u << 3)
#define KEY_DRIGHT (1u << 4)
#define KEY_DLEFT  (1u << 5)
#define KEY_DUP    (1u << 6)
#define KEY_DDOWN  (1u << 7)
#define KEY_R      (1u << 8)
#define KEY_L      (1u << 9)
#define KEY_X      (1u << 10)
#define KEY_Y      (1u << 11)
#endif

namespace habit3ds {
namespace app_ui {

namespace {
constexpr int kVRowH       = 36;
constexpr int kVRowStep    = 38;
constexpr int kVSubListY   = 54;
constexpr int kVSubVisRows = 3;
} // namespace

void open_vocab_editor(UiContext& ctx, uint32_t edit_id) {
    VocabDraft d{};
    if (edit_id != 0) {
        if (const VocabEntry* v = ctx.state.find_vocab(edit_id)) {
            d.edit_id    = v->id;
            d.word       = v->word;
            d.meaning    = v->meaning;
            d.example    = v->example;
            d.category   = v->category;
            d.added_date = v->added_date;
            d.favorite   = v->favorite;
        }
    }
    if (d.edit_id == 0) {
        d.added_date = ctx.state.selected_date;
        d.category   = VocabCategory::Daily;
    }
    ctx.vocab_draft  = std::move(d);
    ctx.modal        = UiModal::VocabEditor;
    ctx.modal_cursor = 0;
}

void prompt_quick_vocab(UiContext& ctx) {
    std::string word, meaning, example;
    if (!input::swkbd_prompt("İngilizce kelime / ifade (örn. serene)", "", word, 64)) return;
    word = markdown::trim_copy(word);
    if (word.empty()) return;
    if (!input::swkbd_prompt("Türkçe anlamı", "", meaning, 96)) return;
    meaning = markdown::trim_copy(meaning);
    if (meaning.empty()) return;
    // Optional example sentence (user can leave empty and press Tamam or Iptal)
    input::swkbd_prompt("Örnek cümle (isteğe bağlı, boş bırakabilirsin)", "", example, 180);

    uint32_t id = ctx.state.add_vocab(word, meaning, example, VocabCategory::Daily, ctx.state.selected_date, false);
    if (id != 0) {
        audio::play_confirm(ctx.state.config.sound_enabled);
        persist_if_dirty(ctx);
        ctx.state.show_toast("Kelime deftere eklendi.");
    }
}

void open_vocab_review(UiContext& ctx) {
    VocabReviewSession s{};
    auto due = ctx.state.filtered_vocab(VocabFilterMode::Due, ctx.state.today);
    if (ctx.state.vocab_filter == VocabFilterMode::Favorites) {
        auto favs = ctx.state.filtered_vocab(VocabFilterMode::Favorites, ctx.state.today);
        if (!favs.empty()) s.queue = std::move(favs);
    }
    if (s.queue.empty() && !due.empty()) {
        s.queue = std::move(due);
    }
    if (s.queue.empty()) {
        s.queue = ctx.state.filtered_vocab(VocabFilterMode::All, ctx.state.today);
    }
    if (s.queue.empty()) {
        ctx.state.show_toast("Önce kelime ekle (+ veya X).");
        return;
    }
    if (s.queue.size() > 25) s.queue.resize(25);
    ctx.vocab_review = std::move(s);
    ctx.modal = UiModal::VocabReview;
    ctx.modal_cursor = 0;
}

void update_vocab_tab(UiContext& ctx) {
    const InputState& in = ctx.input;
    AppState& st = ctx.state;
    auto ids = st.filtered_vocab(st.vocab_filter, st.selected_date);
    int cnt = static_cast<int>(ids.size());

    if ((in.repeat & KEY_DDOWN) && st.vocab_cursor + 1 < cnt) {
        ++st.vocab_cursor;
        audio::play_tick(st.config.sound_enabled);
    }
    if ((in.repeat & KEY_DUP) && st.vocab_cursor > 0) {
        --st.vocab_cursor;
        audio::play_tick(st.config.sound_enabled);
    }
    if (in.down & KEY_DLEFT) {
        int f = (static_cast<int>(st.vocab_filter) + 3) % 4;
        st.vocab_filter = static_cast<VocabFilterMode>(f);
        st.vocab_cursor = 0;
        st.vocab_scroll = 0;
        audio::play_tick(st.config.sound_enabled);
        return;
    }
    if (in.down & KEY_DRIGHT) {
        int f = (static_cast<int>(st.vocab_filter) + 1) % 4;
        st.vocab_filter = static_cast<VocabFilterMode>(f);
        st.vocab_cursor = 0;
        st.vocab_scroll = 0;
        audio::play_tick(st.config.sound_enabled);
        return;
    }
    if (in.down & KEY_A) {
        audio::play_tick(st.config.sound_enabled);
        if (cnt > 0) open_vocab_editor(ctx, ids[static_cast<size_t>(st.vocab_cursor)]);
        else prompt_quick_vocab(ctx);
        return;
    }
    if ((in.down & KEY_Y) && cnt > 0) {
        uint32_t vid = ids[static_cast<size_t>(st.vocab_cursor)];
        if (st.toggle_vocab_favorite(vid)) {
            audio::play_confirm(st.config.sound_enabled);
            persist_if_dirty(ctx);
            const VocabEntry* v = st.find_vocab(vid);
            st.show_toast((v && v->favorite) ? "Favorilere eklendi." : "Favoriden çıkarıldı.");
        }
        return;
    }

    if (in.touch_up) {
        Rect r_day{8,   30, 44, 20};
        Rect r_due{54,  30, 50, 20};
        Rect r_fav{106, 30, 46, 20};
        Rect r_all{154, 30, 40, 20};
        Rect r_rev{198, 30, 56, 20};
        Rect r_add{258, 30, 54, 20};

        if (r_day.contains(in.last_tx, in.last_ty)) { st.vocab_filter = VocabFilterMode::Today;     st.vocab_cursor = 0; st.vocab_scroll = 0; audio::play_tick(st.config.sound_enabled); return; }
        if (r_due.contains(in.last_tx, in.last_ty)) { st.vocab_filter = VocabFilterMode::Due;       st.vocab_cursor = 0; st.vocab_scroll = 0; audio::play_tick(st.config.sound_enabled); return; }
        if (r_fav.contains(in.last_tx, in.last_ty)) { st.vocab_filter = VocabFilterMode::Favorites; st.vocab_cursor = 0; st.vocab_scroll = 0; audio::play_tick(st.config.sound_enabled); return; }
        if (r_all.contains(in.last_tx, in.last_ty)) { st.vocab_filter = VocabFilterMode::All;       st.vocab_cursor = 0; st.vocab_scroll = 0; audio::play_tick(st.config.sound_enabled); return; }
        if (r_rev.contains(in.last_tx, in.last_ty)) { audio::play_tick(st.config.sound_enabled); open_vocab_review(ctx); return; }
        if (r_add.contains(in.last_tx, in.last_ty)) { audio::play_tick(st.config.sound_enabled); open_vocab_editor(ctx, 0); return; }

        if (cnt == 0) {
            Rect r_cta{48, 118, 224, 34};
            if (r_cta.contains(in.last_tx, in.last_ty)) {
                audio::play_tick(st.config.sound_enabled);
                prompt_quick_vocab(ctx);
                return;
            }
            return;
        }

        for (int vis = 0; vis < kVSubVisRows; ++vis) {
            int idx = st.vocab_scroll + vis;
            if (idx >= cnt) break;
            Rect rr{8, kVSubListY + vis * kVRowStep, 304, kVRowH};
            if (rr.contains(in.last_tx, in.last_ty)) {
                uint32_t vid = ids[static_cast<size_t>(idx)];
                if (in.last_tx < 36) {
                    st.vocab_cursor = idx;
                    st.toggle_vocab_favorite(vid);
                    audio::play_confirm(st.config.sound_enabled);
                    persist_if_dirty(ctx);
                } else if (st.vocab_cursor == idx) {
                    audio::play_tick(st.config.sound_enabled);
                    open_vocab_editor(ctx, vid);
                } else {
                    st.vocab_cursor = idx;
                    audio::play_tick(st.config.sound_enabled);
                }
                break;
            }
        }
    }
}

void render_vocab_tab(const UiContext& ctx, const ThemeTokens& t) {
    const AppState& st = ctx.state;
    auto ids = st.filtered_vocab(st.vocab_filter, st.selected_date);
    VocabSummary vs = analytics::compute_vocab_summary(st.vocab, st.today);

    bool f0 = (st.vocab_filter == VocabFilterMode::Today);
    bool f1 = (st.vocab_filter == VocabFilterMode::Due);
    bool f2 = (st.vocab_filter == VocabFilterMode::Favorites);
    bool f3 = (st.vocab_filter == VocabFilterMode::All);

    ui::draw_card(8,   30, 44, 20, f0 ? t.accent : t.border, f0 ? t.accent_subtle : t.surface, t.bg);
    ui::draw_card(54,  30, 50, 20, f1 ? t.accent : (vs.due_today > 0 ? t.high_priority : t.border), f1 ? t.accent_subtle : t.surface, t.bg);
    ui::draw_card(106, 30, 46, 20, f2 ? t.accent : t.border, f2 ? t.accent_subtle : t.surface, t.bg);
    ui::draw_card(154, 30, 40, 20, f3 ? t.accent : t.border, f3 ? t.accent_subtle : t.surface, t.bg);

    font::draw_line("Gün",    30.0f,  34.0f, 0.52f, f0, f0 ? t.accent : t.text_secondary, font::Align::Center, 40.0f);
    char due_lbl[16];
    if (vs.due_today > 0) std::snprintf(due_lbl, sizeof(due_lbl), "Tkr:%u", static_cast<unsigned>(vs.due_today));
    else std::snprintf(due_lbl, sizeof(due_lbl), "Tekrar");
    font::draw_line(due_lbl,  79.0f,  34.0f, 0.52f, f1 || vs.due_today > 0, f1 ? t.accent : (vs.due_today > 0 ? t.high_priority : t.text_secondary), font::Align::Center, 46.0f);
    font::draw_line("Favori", 129.0f, 34.0f, 0.52f, f2, f2 ? t.accent : t.text_secondary, font::Align::Center, 42.0f);
    font::draw_line("Tümü",   174.0f, 34.0f, 0.52f, f3, f3 ? t.accent : t.text_secondary, font::Align::Center, 36.0f);

    Color ink = theme::ink_on_accent(t.mode);
    ui::draw_card(198, 30, 56, 20, t.accent, t.accent, t.bg);
    font::draw_line("Kartlar", 226.0f, 34.0f, 0.54f, true, ink, font::Align::Center, 52.0f);

    ui::draw_card(258, 30, 54, 20, t.border, t.surface, t.bg);
    font::draw_line("+ Kelime", 285.0f, 34.0f, 0.52f, true, t.accent, font::Align::Center, 50.0f);

    if (ids.empty()) {
        ui::draw_paper_card(24, 68, 272, 102, t.border, t.surface, t);
        ui::draw_washi_strip(116, 65, 88, 6, t.accent, t);
        const char* msg = f0 ? "Bu gün henüz kelime eklenmedi."
                        : (f1 ? "Harika! Tekrar bekleyen kelime yok."
                        : (f2 ? "Henüz favori kelime seçilmedi."
                              : "İngilizce kelime defterin hazır!"));
        font::draw_line(msg, 160.0f, 84.0f, 0.66f, true, t.text_primary, font::Align::Center, 250.0f);
        font::draw_line("Günde 2-3 yeni kelime ekleyip kartlarla tekrar et.",
                        160.0f, 101.0f, 0.52f, false, t.text_secondary, font::Align::Center, 252.0f);

        ui::draw_paper_card(48, 120, 224, 34, t.accent, t.accent, t);
        font::draw_line("+ Hızlı Kelime Ekle (A / X)", 160.0f, 130.0f, 0.64f, true, ink, font::Align::Center, 212.0f);

        font::draw_line("L/R: Gün gez   + Kelime: Detaylı ekle",
                        160.0f, 191.0f, 0.49f, false, t.text_muted, font::Align::Center, 308.0f);
        return;
    }

    int cnt = static_cast<int>(ids.size());
    for (int vis = 0; vis < kVSubVisRows; ++vis) {
        int idx = st.vocab_scroll + vis;
        if (idx >= cnt) break;
        const VocabEntry* v = st.find_vocab(ids[static_cast<size_t>(idx)]);
        if (!v) continue;

        int y = kVSubListY + vis * kVRowStep;
        bool sel = (idx == st.vocab_cursor);
        Color cc = theme::vocab_cat_color(st.config.theme, v->category);

        ui::draw_paper_card(8, y, 304, kVRowH, sel ? t.accent : t.border, sel ? t.surface_alt : t.surface, t);
        ui::fill_rect(9, y + 4, 3, kVRowH - 8, cc);

        ui::draw_star(17, y + 13, v->favorite, t.accent, t);

        font::draw_line(v->word.c_str(), 33.0f, static_cast<float>(y + 5), 0.72f, true,
                        t.text_primary, font::Align::Left, 192.0f);
        font::draw_line(v->meaning.c_str(), 33.0f, static_cast<float>(y + 20), 0.56f, false,
                        t.text_secondary, font::Align::Left, 192.0f);

        ui::draw_mastery_dots(274, y + 8, v->mastery_box, cc, t);
        if (v->is_due_on(st.today)) {
            font::draw_line("Tekrar", 303.0f, static_cast<float>(y + 19), 0.50f, true, t.high_priority, font::Align::Right, 54.0f);
        } else {
            char dbuf[16];
            std::snprintf(dbuf, sizeof(dbuf), "%u %s", static_cast<unsigned>(v->added_date.day), month_short_tr(v->added_date.month));
            font::draw_line(dbuf, 303.0f, static_cast<float>(y + 19), 0.50f, false, t.text_muted, font::Align::Right, 54.0f);
        }
    }

    if (cnt > kVSubVisRows) {
        int track_h = kVSubVisRows * kVRowStep - 2;
        int thumb_h = std::max(14, (track_h * kVSubVisRows) / cnt);
        int thumb_y = kVSubListY + ((track_h - thumb_h) * st.vocab_scroll) / (cnt - kVSubVisRows);
        ui::fill_rect(315, thumb_y, 2, thumb_h, t.border_strong);
    }

    font::draw_line("A: Düzenle   Y: Favori   X: Hızlı Ekle   SELECT: Kartlar",
                    160.0f, 191.0f, 0.49f, false, t.text_muted, font::Align::Center, 308.0f);
}

void update_vocab_editor_modal(UiContext& ctx) {
    const InputState& in = ctx.input;
    VocabDraft& d = ctx.vocab_draft;
    if (in.down & KEY_B) { ctx.modal = UiModal::None; return; }

    constexpr int kRows = 6;
    if (in.repeat & KEY_DDOWN) { ctx.modal_cursor = (ctx.modal_cursor + 1) % (kRows + 1); audio::play_tick(ctx.state.config.sound_enabled); }
    if (in.repeat & KEY_DUP)   { ctx.modal_cursor = (ctx.modal_cursor + kRows) % (kRows + 1); audio::play_tick(ctx.state.config.sound_enabled); }

    bool press_a = (in.down & KEY_A) != 0;
    int dir = (in.down & KEY_DRIGHT) ? 1 : ((in.down & KEY_DLEFT) ? -1 : 0);

    if (in.touch_up) {
        Rect r_save{12, 204, d.edit_id ? 196 : 200, 28};
        Rect r_del{216, 204, 92, 28};
        if (r_save.contains(in.last_tx, in.last_ty)) {
            ctx.modal_cursor = kRows;
            press_a = true;
        } else if (r_del.contains(in.last_tx, in.last_ty)) {
            audio::play_tick(ctx.state.config.sound_enabled);
            if (d.edit_id == 0) { ctx.modal = UiModal::None; return; }
            if (!d.delete_armed) {
                d.delete_armed = true;
                ctx.state.show_toast("Silmek için tekrar bas.");
            } else {
                ctx.state.delete_vocab(d.edit_id);
                persist_if_dirty(ctx);
                ctx.state.show_toast("Kelime silindi.");
                ctx.modal = UiModal::None;
            }
            return;
        } else {
            for (int i = 0; i < kRows; ++i) {
                Rect rr{12, 30 + i * 28, 296, 24};
                if (rr.contains(in.last_tx, in.last_ty)) {
                    ctx.modal_cursor = i;
                    press_a = true;
                    break;
                }
            }
        }
    }

    if (press_a || dir != 0) {
        audio::play_tick(ctx.state.config.sound_enabled);
        if (ctx.modal_cursor == 0 && press_a) {
            std::string w;
            if (input::swkbd_prompt("İngilizce kelime / ifade", d.word, w, 64)) d.word = w;
        } else if (ctx.modal_cursor == 1 && press_a) {
            std::string m;
            if (input::swkbd_prompt("Türkçe anlamı", d.meaning, m, 96)) d.meaning = m;
        } else if (ctx.modal_cursor == 2 && press_a) {
            std::string ex;
            if (input::swkbd_prompt("Örnek cümle (opsiyonel)", d.example, ex, 180)) d.example = ex;
        } else if (ctx.modal_cursor == 3) {
            int c = (static_cast<int>(d.category) + ((dir != 0) ? dir : 1) + kVocabCategoryCount) % kVocabCategoryCount;
            d.category = static_cast<VocabCategory>(c);
        } else if (ctx.modal_cursor == 4) {
            d.favorite = !d.favorite;
        } else if (ctx.modal_cursor == 5) {
            d.added_date = calendar::add_days(d.added_date, (dir != 0) ? dir : 1);
        } else if (ctx.modal_cursor == kRows && press_a) {
            if (markdown::trim_copy(d.word).empty()) {
                std::string w;
                if (input::swkbd_prompt("İngilizce kelime", "", w, 64)) d.word = w;
            }
            if (markdown::trim_copy(d.meaning).empty()) {
                std::string m;
                if (input::swkbd_prompt("Türkçe anlamı", "", m, 96)) d.meaning = m;
            }
            if (markdown::trim_copy(d.word).empty() || markdown::trim_copy(d.meaning).empty()) {
                ctx.state.show_toast("Kelime ve anlam gerekli.");
                return;
            }
            if (d.edit_id != 0) {
                ctx.state.edit_vocab(d.edit_id, d.word, d.meaning, d.example, d.category, d.added_date, d.favorite);
                ctx.state.show_toast("Kelime güncellendi.");
            } else {
                ctx.state.add_vocab(d.word, d.meaning, d.example, d.category, d.added_date, d.favorite);
                ctx.state.show_toast("Kelime eklendi.");
            }
            audio::play_confirm(ctx.state.config.sound_enabled);
            persist_if_dirty(ctx);
            ctx.modal = UiModal::None;
        }
    }
}

void render_vocab_editor_modal(const UiContext& ctx, const ThemeTokens& t) {
    const VocabDraft& d = ctx.vocab_draft;
    ui::draw_paper_bg(theme::kBottomWidth, theme::kBottomHeight, t, ctx.state.config.dot_grid, false);
    font::draw_line(d.edit_id ? "Kelimeyi Düzenle" : "Yeni İngilizce Kelime",
                    160.0f, 7.0f, 0.72f, true, t.text_primary, font::Align::Center, 280.0f);

    const char* labels[6] = {"İngilizce", "Anlamı", "Örnek", "Kategori", "Favori", "Tarih"};
    const std::string vals[6] = {
        d.word.empty() ? "(Kelime gir...)" : d.word,
        d.meaning.empty() ? "(Türkçe anlam...)" : d.meaning,
        d.example.empty() ? "(Opsiyonel)" : d.example,
        vocab_category_name_tr(d.category),
        d.favorite ? "Evet" : "Hayır",
        format_date_long_tr(d.added_date)
    };

    for (int i = 0; i < 6; ++i) {
        bool sel = (ctx.modal_cursor == i);
        int y = 30 + i * 28;
        ui::draw_paper_card(12, y, 296, 24, sel ? t.accent : t.border, sel ? t.surface_alt : t.surface, t);
        font::draw_line(labels[i], 20.0f, static_cast<float>(y + 5), 0.60f, sel, t.text_secondary, font::Align::Left, 78.0f);

        bool empty_hint = ((i == 0 && d.word.empty()) || (i == 1 && d.meaning.empty()) || (i == 2 && d.example.empty()));
        Color vclr = empty_hint ? t.text_muted
                   : ((i == 3) ? theme::vocab_cat_color(ctx.state.config.theme, d.category)
                   : ((i == 4 && d.favorite) ? t.accent : t.text_primary));
        font::draw_line(vals[i].c_str(), 300.0f, static_cast<float>(y + 5), 0.60f, !empty_hint, vclr, font::Align::Right, 198.0f);
    }

    bool save_sel = (ctx.modal_cursor == 6);
    Color ink = theme::ink_on_accent(t.mode);
    ui::draw_paper_card(12, 204, d.edit_id ? 196 : 200, 28, save_sel ? t.text_primary : t.accent, t.accent, t);
    font::draw_line("Kaydet", d.edit_id ? 110.0f : 112.0f, 211.0f, 0.68f, true, ink, font::Align::Center, 180.0f);

    ui::draw_paper_card(216, 204, 92, 28, d.edit_id ? t.danger : t.border, t.surface, t);
    font::draw_line(d.edit_id ? (d.delete_armed ? "Onayla!" : "Sil") : "Vazgeç",
                    262.0f, 211.0f, 0.64f, d.edit_id != 0, d.edit_id ? t.danger : t.text_secondary, font::Align::Center, 84.0f);
}

void update_vocab_review_modal(UiContext& ctx) {
    const InputState& in = ctx.input;
    VocabReviewSession& s = ctx.vocab_review;
    if (in.down & KEY_B) { ctx.modal = UiModal::None; return; }

    if (s.finished || s.index >= s.queue.size()) {
        if ((in.down & KEY_A) || in.touch_up) ctx.modal = UiModal::None;
        return;
    }

    auto apply_grade = [&](VocabReviewGrade g) {
        uint32_t vid = s.queue[s.index];
        ctx.state.review_vocab(vid, g, ctx.state.today);
        persist_if_dirty(ctx);
        ++s.done_count;
        if (g == VocabReviewGrade::Again) {
            if (s.queue.size() < 40) s.queue.push_back(vid);
            audio::play_undo(ctx.state.config.sound_enabled);
        } else {
            if (g == VocabReviewGrade::Good) ++s.good_count;
            audio::play_confirm(ctx.state.config.sound_enabled);
        }
        ++s.index;
        s.revealed  = false;
        s.show_hint = false;
        if (s.index >= s.queue.size()) {
            s.finished = true;
            audio::play_chime(ctx.state.config.sound_enabled);
        }
    };

    if (!s.revealed) {
        if (in.down & KEY_A) { audio::play_tick(ctx.state.config.sound_enabled); s.revealed = true; return; }
        if (in.down & KEY_Y) { audio::play_tick(ctx.state.config.sound_enabled); s.show_hint = !s.show_hint; return; }
        if (in.touch_up) {
            Rect r_flip{16, 56, 288, 72};
            Rect r_hint{16, 140, 140, 38};
            Rect r_exit{164, 140, 140, 38};
            if (r_flip.contains(in.last_tx, in.last_ty)) { audio::play_tick(ctx.state.config.sound_enabled); s.revealed = true; return; }
            if (r_hint.contains(in.last_tx, in.last_ty)) { audio::play_tick(ctx.state.config.sound_enabled); s.show_hint = !s.show_hint; return; }
            if (r_exit.contains(in.last_tx, in.last_ty)) { ctx.modal = UiModal::None; return; }
        }
    } else {
        if (in.down & KEY_Y) { apply_grade(VocabReviewGrade::Again); return; }
        if (in.down & KEY_X) { apply_grade(VocabReviewGrade::Hard);  return; }
        if (in.down & KEY_A) { apply_grade(VocabReviewGrade::Good);  return; }
        if (in.touch_up) {
            Rect r_again{12,  72, 92,  66};
            Rect r_hard{114,  72, 92,  66};
            Rect r_good{216,  72, 92,  66};
            Rect r_exit{16,  156, 288, 34};
            if (r_again.contains(in.last_tx, in.last_ty)) { apply_grade(VocabReviewGrade::Again); return; }
            if (r_hard.contains(in.last_tx, in.last_ty))  { apply_grade(VocabReviewGrade::Hard);  return; }
            if (r_good.contains(in.last_tx, in.last_ty))  { apply_grade(VocabReviewGrade::Good);  return; }
            if (r_exit.contains(in.last_tx, in.last_ty))  { ctx.modal = UiModal::None; return; }
        }
    }
}

void render_vocab_review_modal(const UiContext& ctx, const ThemeTokens& t) {
    const VocabReviewSession& s = ctx.vocab_review;
    ui::draw_paper_bg(theme::kBottomWidth, theme::kBottomHeight, t, ctx.state.config.dot_grid, false);
    ui::fill_rect(0, 0, theme::kBottomWidth, 28, t.surface);
    ui::hline(0, 27, theme::kBottomWidth, t.border);

    font::draw_line("Flashcard Tekrarı", 160.0f, 7.0f, 0.70f, true, t.text_primary, font::Align::Center, 220.0f);

    if (s.finished || s.index >= s.queue.size()) {
        ui::draw_paper_card(20, 56, 280, 96, t.accent, t.surface, t);
        ui::draw_washi_strip(116, 53, 88, 6, t.accent, t);
        font::draw_line("Tekrar Tamamlandı!", 160.0f, 74.0f, 0.84f, true, t.accent, font::Align::Center, 250.0f);
        char stat[64];
        std::snprintf(stat, sizeof(stat), "%u kart çalışıldı · %u biliyorum",
                      static_cast<unsigned>(s.done_count), static_cast<unsigned>(s.good_count));
        font::draw_line(stat, 160.0f, 108.0f, 0.62f, false, t.text_secondary, font::Align::Center, 250.0f);

        Color ink = theme::ink_on_accent(t.mode);
        ui::draw_paper_card(60, 170, 200, 36, t.accent, t.accent, t);
        font::draw_line("Deftere Dön (A)", 160.0f, 181.0f, 0.70f, true, ink, font::Align::Center, 184.0f);
        return;
    }

    float prog = s.queue.empty() ? 0.0f : (static_cast<float>(s.index) / static_cast<float>(s.queue.size()));
    ui::draw_progress_bar(16, 36, 288, 5, prog, t.accent, t.heat_empty);

    Color ink = theme::ink_on_accent(t.mode);
    if (!s.revealed) {
        ui::draw_paper_card(16, 56, 288, 72, t.accent, t.accent, t);
        font::draw_line("Kartı Çevir (A)", 160.0f, 83.0f, 0.88f, true, ink, font::Align::Center, 260.0f);

        ui::draw_paper_card(16, 140, 140, 38, s.show_hint ? t.accent : t.border, s.show_hint ? t.accent_subtle : t.surface, t);
        font::draw_line("Örnek İpucu (Y)", 86.0f, 152.0f, 0.60f, true, s.show_hint ? t.accent : t.text_primary, font::Align::Center, 130.0f);

        ui::draw_paper_card(164, 140, 140, 38, t.border, t.surface, t);
        font::draw_line("Bitir (B)", 234.0f, 152.0f, 0.60f, false, t.text_secondary, font::Align::Center, 130.0f);
    } else {
        font::draw_line("Bu kelimeyi ne kadar hatırladın?", 160.0f, 50.0f, 0.60f, false, t.text_secondary, font::Align::Center, 290.0f);

        ui::draw_paper_card(12, 72, 92, 66, t.danger, t.surface, t);
        font::draw_line("Tekrar Et", 58.0f, 88.0f, 0.64f, true, t.danger, font::Align::Center, 84.0f);
        font::draw_line("(Y) · Kutu 0", 58.0f, 110.0f, 0.50f, false, t.text_muted, font::Align::Center, 84.0f);

        ui::draw_paper_card(114, 72, 92, 66, t.high_priority, t.surface, t);
        font::draw_line("Zorlandım", 160.0f, 88.0f, 0.64f, true, t.high_priority, font::Align::Center, 84.0f);
        font::draw_line("(X) · +1 gün", 160.0f, 110.0f, 0.50f, false, t.text_muted, font::Align::Center, 84.0f);

        ui::draw_paper_card(216, 72, 92, 66, t.accent, t.accent, t);
        font::draw_line("Biliyorum", 262.0f, 88.0f, 0.64f, true, ink, font::Align::Center, 84.0f);
        font::draw_line("(A) · İleri", 262.0f, 110.0f, 0.50f, false, ink, font::Align::Center, 84.0f);

        ui::draw_paper_card(16, 156, 288, 34, t.border, t.surface, t);
        font::draw_line("Oturumu Bitir (B)", 160.0f, 166.0f, 0.60f, false, t.text_secondary, font::Align::Center, 260.0f);
    }

    font::draw_line("Leitner SRS: Her doğru cevap tekrar aralığını uzatır",
                    160.0f, 214.0f, 0.48f, false, t.text_muted, font::Align::Center, 304.0f);
}

void render_vocab_top(const UiContext& ctx, const ThemeTokens& t) {
    const AppState& st = ctx.state;
    VocabSummary vs = analytics::compute_vocab_summary(st.vocab, st.today);

    ui::draw_paper_card(16, 34, 370, 162, t.border, t.surface, t);
    ui::draw_washi_strip(150, 31, 102, 6, t.accent, t);

    const VocabEntry* v = (ctx.focused_vocab_id != 0) ? st.find_vocab(ctx.focused_vocab_id) : nullptr;
    if (!v) {
        font::draw_line("İngilizce Kelime Defteri", 200.0f, 68.0f, 0.90f, true, t.text_primary, font::Align::Center, 340.0f);
        font::draw_line("Her gün öğrendiğin kelimeleri ekle, anlamlarını ve", 200.0f, 102.0f, 0.64f, false, t.text_secondary, font::Align::Center, 340.0f);
        font::draw_line("örnek cümlelerini sakla; istediğin zaman kartlarla tekrar et.", 200.0f, 120.0f, 0.64f, false, t.text_secondary, font::Align::Center, 340.0f);
        font::draw_line("Alt ekrandan Hızlı Kelime Ekle butonuna dokunabilirsin.", 200.0f, 152.0f, 0.58f, true, t.accent, font::Align::Center, 340.0f);
    } else {
        Color cc = theme::vocab_cat_color(st.config.theme, v->category);
        ui::draw_card(26, 44, 68, 16, cc, blend_color(t.surface, cc, 34), t.surface);
        font::draw_line(vocab_category_name_tr(v->category), 60.0f, 46.0f, 0.52f, true, cc, font::Align::Center, 64.0f);

        std::string add_s = "Eklenme: " + format_date_long_tr(v->added_date);
        font::draw_line(add_s.c_str(), 102.0f, 46.0f, 0.54f, false, t.text_muted, font::Align::Left, 172.0f);

        ui::draw_star(284, 47, v->favorite, t.accent, t);
        ui::draw_mastery_dots(302, 50, v->mastery_box, cc, t);
        char boxs[12];
        std::snprintf(boxs, sizeof(boxs), "%u/5", static_cast<unsigned>(v->mastery_box));
        font::draw_line(boxs, 376.0f, 46.0f, 0.52f, true, cc, font::Align::Right, 34.0f);

        font::draw_line(v->word.c_str(), 26.0f, 70.0f, 1.15f, true, t.text_primary, font::Align::Left, 348.0f);
        ui::hline(26, 98, 348, t.border);

        font::draw_line(v->meaning.c_str(), 26.0f, 106.0f, 0.84f, true, cc, font::Align::Left, 348.0f);

        if (!v->example.empty()) {
            ui::fill_rect(26, 134, 3, 46, cc);
            font::draw_wrapped(v->example.c_str(), 35.0f, 134.0f, 338.0f, 132.0f, 186.0f, 0.62f, false, t.text_secondary);
        } else {
            font::draw_line("Örnek cümle eklemek için A tuşuna bas.", 26.0f, 146.0f, 0.58f, false, t.text_muted, font::Align::Left, 336.0f);
        }
    }

    ui::draw_paper_card(16, 202, 370, 26, t.border, t.surface, t);
    char foot[96];
    std::snprintf(foot, sizeof(foot), "Toplam: %u   ·   Bugün: +%u   ·   Tekrar: %u   ·   Öğrenilen: %u",
                  static_cast<unsigned>(vs.total),
                  static_cast<unsigned>(vs.added_today),
                  static_cast<unsigned>(vs.due_today),
                  static_cast<unsigned>(vs.mastered));
    font::draw_line(foot, 200.0f, 209.0f, 0.58f, true, t.text_secondary, font::Align::Center, 358.0f);
}

void render_vocab_review_top(const UiContext& ctx, const ThemeTokens& t) {
    const VocabReviewSession& s = ctx.vocab_review;
    ui::draw_paper_card(22, 36, 358, 190, t.accent, t.surface, t);
    ui::draw_washi_strip(150, 33, 102, 6, t.accent, t);

    if (s.finished || s.index >= s.queue.size()) {
        font::draw_line("Harika Çalışma!", 200.0f, 84.0f, 1.10f, true, t.accent, font::Align::Center, 320.0f);
        char sum[64];
        std::snprintf(sum, sizeof(sum), "%u kart tamamlandı · %u doğru",
                      static_cast<unsigned>(s.done_count), static_cast<unsigned>(s.good_count));
        font::draw_line(sum, 200.0f, 124.0f, 0.72f, false, t.text_secondary, font::Align::Center, 320.0f);
        if (ctx.state.config.show_garden) ui::draw_plant(184, 158, 4, t);
        return;
    }

    const VocabEntry* v = ctx.state.find_vocab(s.queue[s.index]);
    if (!v) return;
    Color cc = theme::vocab_cat_color(ctx.state.config.theme, v->category);

    char hdr[48];
    std::snprintf(hdr, sizeof(hdr), "Kart %u / %u  ·  %s",
                  static_cast<unsigned>(s.index + 1),
                  static_cast<unsigned>(s.queue.size()),
                  vocab_category_name_tr(v->category));
    font::draw_line(hdr, 34.0f, 46.0f, 0.58f, true, t.text_muted, font::Align::Left, 240.0f);
    ui::draw_mastery_dots(332, 49, v->mastery_box, cc, t);
    ui::hline(34, 64, 334, t.border);

    if (!s.revealed) {
        font::draw_line(v->word.c_str(), 200.0f, 100.0f, 1.30f, true, t.text_primary, font::Align::Center, 334.0f);
        if (s.show_hint && !v->example.empty()) {
            font::draw_wrapped(v->example.c_str(), 40.0f, 142.0f, 320.0f, 138.0f, 204.0f, 0.62f, false, t.text_secondary);
        } else {
            font::draw_line("Anlamını tahmin et, sonra kartı çevir.", 200.0f, 158.0f, 0.60f, false, t.text_muted, font::Align::Center, 320.0f);
        }
    } else {
        font::draw_line(v->word.c_str(), 200.0f, 74.0f, 0.92f, true, t.text_secondary, font::Align::Center, 334.0f);
        font::draw_line(v->meaning.c_str(), 200.0f, 104.0f, 1.12f, true, cc, font::Align::Center, 334.0f);
        if (!v->example.empty()) {
            ui::hline(48, 138, 304, t.border);
            font::draw_wrapped(v->example.c_str(), 36.0f, 146.0f, 328.0f, 144.0f, 214.0f, 0.62f, false, t.text_secondary);
        }
    }
}

} // namespace app_ui
} // namespace habit3ds
