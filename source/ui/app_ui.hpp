#pragma once

#include "../audio/audio.hpp"
#include "../core/search.hpp"
#include "../core/state.hpp"
#include "../core/timer.hpp"
#include "../input/input.hpp"
#include "../storage/storage.hpp"
#include "font.hpp"
#include "primitives.hpp"
#include "theme.hpp"

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

namespace habit3ds {

enum class UiModal : uint8_t {
    None           = 0,
    AddMenu        = 1,
    Settings       = 2,
    AgendaEditor   = 3,
    Rollover       = 4,
    BlockPicker    = 5,
    BlockActions   = 6,
    NoteMeta       = 7,
    HabitEditor    = 8,
    FocusTimer     = 9,
    GlobalSearch   = 10,
    BackupRestore  = 11,
    VocabEditor    = 12,
    VocabReview    = 13,
    HabitTemplates = 14
};

enum class TodayRowKind : uint8_t {
    Rollover  = 0,
    Habit     = 1,
    Task      = 2,
    DailyNote = 3
};

struct TodayRow {
    TodayRowKind kind = TodayRowKind::Habit;
    uint32_t     id   = 0;
};

struct HabitDraft {
    uint32_t     edit_id       = 0;
    std::string  name;
    HabitKind    kind          = HabitKind::Boolean;
    ScheduleKind schedule      = ScheduleKind::Daily;
    TimeSlot     time_slot     = TimeSlot::Anytime;
    HabitStamp   stamp         = HabitStamp::Flower;
    uint8_t      weekday_mask  = kDaysAll;
    uint8_t      weekly_quota  = 3;
    uint8_t      accent_index  = 8;
    int32_t      target_x10    = 600;
    int32_t      step_x10      = 150;
    std::string  unit          = "dk";
    bool         archive_armed = false;
};

struct AgendaDraft {
    uint32_t    edit_id      = 0;
    std::string title;
    Date        date{};
    bool        has_time     = false;
    TimeOfDay   start_time{9, 0};
    uint16_t    duration_min = 60;
    Priority    priority     = Priority::Normal;
    Recurrence  recurrence   = Recurrence::None;
    std::string category;
};

struct NoteMetaDraft {
    bool        is_new       = false;
    NoteRef     ref{};
    std::string title;
    std::string folder;
    std::string tags_csv;
    bool        pinned       = false;
    bool        delete_armed = false;
};

struct VocabDraft {
    uint32_t      edit_id      = 0;
    std::string   word;
    std::string   meaning;
    std::string   example;
    VocabCategory category     = VocabCategory::Daily;
    Date          added_date{};
    bool          favorite     = false;
    bool          delete_armed = false;
};

struct VocabReviewSession {
    std::vector<uint32_t> queue;
    size_t   index        = 0;
    uint32_t done_count   = 0;
    uint32_t good_count   = 0;
    bool     revealed     = false;
    bool     show_hint    = false;
    bool     finished     = false;
};

struct UiContext {
    AppState    state{};
    InputState  input{};
    std::string storage_root = storage::kDefaultRoot;

    bool        should_exit   = false;
    bool        ptmu_ready    = false;
    uint32_t    frame_tick    = 0;
    uint8_t     battery_level = 5;
    bool        charging      = false;
    int         clock_hour    = 12;
    int         clock_min     = 0;

    UiModal       modal           = UiModal::None;
    int           modal_cursor    = 0;
    int           modal_scroll    = 0;
    int           rollover_scroll = 0;
    HabitDraft    habit_draft{};
    AgendaDraft   agenda_draft{};
    NoteMetaDraft note_meta{};
    VocabDraft    vocab_draft{};
    VocabReviewSession vocab_review{};
    uint32_t      action_block_id = 0;

    std::string              search_query;
    std::vector<SearchHit>   search_hits;
    std::vector<BackupEntry> backups;
    bool                     restore_armed = false;

    FocusTimer    focus_timer{};
    int64_t       last_timer_epoch = 0;

    std::vector<TodayRow> today_rows;
    uint32_t focused_habit_id = 0;
    uint32_t focused_vocab_id = 0;
    NoteRef  preview_note{};
    bool     has_preview_note = false;
};

namespace app_ui {

inline const char* month_name_tr(uint8_t m) noexcept {
    static constexpr const char* kMonths[12] = {
        "Ocak", "Şubat", "Mart", "Nisan", "Mayıs", "Haziran",
        "Temmuz", "Ağustos", "Eylül", "Ekim", "Kasım", "Aralık"
    };
    return (m >= 1 && m <= 12) ? kMonths[m - 1] : "Ocak";
}

inline const char* month_short_tr(uint8_t m) noexcept {
    static constexpr const char* kShort[12] = {
        "Oca", "Şub", "Mar", "Nis", "May", "Haz",
        "Tem", "Ağu", "Eyl", "Eki", "Kas", "Ara"
    };
    return (m >= 1 && m <= 12) ? kShort[m - 1] : "Oca";
}

inline const char* weekday_short_tr(uint8_t wd0) noexcept {
    static constexpr const char* kDays[7] = {"Pzt", "Sal", "Çar", "Per", "Cum", "Cmt", "Paz"};
    return kDays[wd0 % 7u];
}

inline const char* weekday_letter_tr(uint8_t wd0) noexcept {
    static constexpr const char* kLets[7] = {"Pt", "Sa", "Ça", "Pe", "Cu", "Ct", "Pz"};
    return kLets[wd0 % 7u];
}

inline const char* theme_name_tr(ThemeMode m) noexcept {
    switch (m) {
        case ThemeMode::Slate:        return "Gece Kütüph.";
        case ThemeMode::HighContrast: return "Y. Kontrast";
        case ThemeMode::RetroMono:    return "Retro Mono";
        case ThemeMode::Sakura:       return "Sakura Mochi";
        case ThemeMode::Matcha:       return "Matcha Çay";
        case ThemeMode::Lavender:     return "Lavanta";
        case ThemeMode::Peach:        return "Bal Şeftali";
        case ThemeMode::Paper:
        default:                      return "Krem Defter";
    }
}

inline const char* accent_name_tr(uint8_t idx) noexcept {
    static constexpr const char* kNames[kAccentCount] = {
        "Adaçayı", "Tarçın", "Çivit", "Bal",
        "Deniz", "Mürdüm", "Mürekkep", "Bakır",
        "Kiraz", "Matcha"
    };
    return kNames[idx % kAccentCount];
}

inline const char* stamp_name_tr(HabitStamp s) noexcept {
    switch (s) {
        case HabitStamp::Star:   return "Yıldız";
        case HabitStamp::Heart:  return "Kalp";
        case HabitStamp::Leaf:   return "Yaprak";
        case HabitStamp::Check:  return "Tik";
        case HabitStamp::Flower:
        default:                 return "Çiçek";
    }
}

inline const char* habit_kind_name_tr(HabitKind k) noexcept {
    switch (k) {
        case HabitKind::Quant:     return "Nicel";
        case HabitKind::Avoidance: return "Kaçınma";
        case HabitKind::Boolean:
        default:                   return "İkili";
    }
}

inline const char* time_slot_name_tr(TimeSlot s) noexcept {
    switch (s) {
        case TimeSlot::Morning:   return "Sabah";
        case TimeSlot::Afternoon: return "Öğle";
        case TimeSlot::Evening:   return "Akşam";
        case TimeSlot::Anytime:
        default:                  return "Her Zaman";
    }
}

inline const char* slot_filter_name_tr(uint8_t f) noexcept {
    switch (f) {
        case 1: return "Sabah";
        case 2: return "Öğle";
        case 3: return "Akşam";
        default: return "Tümü";
    }
}

inline const char* mood_name_tr(MoodLevel m) noexcept {
    switch (m) {
        case MoodLevel::Awful: return "Zor";
        case MoodLevel::Low:   return "Yorgun";
        case MoodLevel::Calm:  return "Sakin";
        case MoodLevel::Good:  return "İyi";
        case MoodLevel::Great: return "Harika";
        case MoodLevel::None:
        default:               return "Seçilmedi";
    }
}

inline const char* vocab_category_name_tr(VocabCategory c) noexcept {
    switch (c) {
        case VocabCategory::Verb:      return "Fiil";
        case VocabCategory::Idiom:     return "İfade";
        case VocabCategory::Academic:  return "Akademik";
        case VocabCategory::Adjective: return "Sıfat";
        case VocabCategory::Daily:
        default:                       return "Günlük";
    }
}

inline const char* schedule_kind_name_tr(ScheduleKind s) noexcept {
    switch (s) {
        case ScheduleKind::SpecificDays: return "Seçili günler";
        case ScheduleKind::TimesPerWeek: return "Haftada X gün";
        case ScheduleKind::Daily:
        default:                         return "Her gün";
    }
}

inline const char* recurrence_name_tr(Recurrence r) noexcept {
    switch (r) {
        case Recurrence::Daily:   return "Günlük";
        case Recurrence::Weekly:  return "Haftalık";
        case Recurrence::Monthly: return "Aylık";
        case Recurrence::None:
        default:                  return "Tek seferlik";
    }
}

inline const char* block_kind_name_tr(BlockKind k) noexcept {
    switch (k) {
        case BlockKind::Heading1:  return "Başlık 1 (#)";
        case BlockKind::Heading2:  return "Başlık 2 (##)";
        case BlockKind::Checklist: return "Kontrol Listesi";
        case BlockKind::Bullet:    return "Madde (-)";
        case BlockKind::Quote:     return "Alıntı (>)";
        case BlockKind::Divider:   return "Ayırıcı (---)";
        case BlockKind::Paragraph:
        default:                   return "Paragraf";
    }
}

inline const char* block_kind_tag(BlockKind k) noexcept {
    switch (k) {
        case BlockKind::Heading1:  return "H1";
        case BlockKind::Heading2:  return "H2";
        case BlockKind::Checklist: return "[]";
        case BlockKind::Bullet:    return "•";
        case BlockKind::Quote:     return ">";
        case BlockKind::Divider:   return "—";
        case BlockKind::Paragraph:
        default:                   return "P";
    }
}

inline std::string greeting_for_hour(int hour, const std::string& name) {
    const char* sal = "Merhaba";
    if (hour >= 5 && hour < 12)       sal = "Günaydın";
    else if (hour >= 12 && hour < 18) sal = "İyi günler";
    else if (hour >= 18 && hour < 23) sal = "İyi akşamlar";
    else                              sal = "İyi geceler";
    if (name.empty()) return std::string(sal);
    return std::string(sal) + ", " + name;
}

inline std::string format_x10(int32_t val_x10) {
    char buf[24];
    if (val_x10 % 10 == 0) {
        std::snprintf(buf, sizeof(buf), "%d", static_cast<int>(val_x10 / 10));
    } else {
        std::snprintf(buf, sizeof(buf), "%d,%d", static_cast<int>(val_x10 / 10), static_cast<int>(std::abs(val_x10 % 10)));
    }
    return std::string(buf);
}

inline std::string format_date_long_tr(Date d) {
    char buf[40];
    std::snprintf(buf, sizeof(buf), "%u %s %d, %s",
                  static_cast<unsigned>(d.day),
                  month_short_tr(d.month),
                  static_cast<int>(d.year),
                  weekday_short_tr(calendar::weekday_mon0(d)));
    return std::string(buf);
}

void init(UiContext& ctx, const std::string& root_dir);
void shutdown(UiContext& ctx);
void on_suspend(UiContext& ctx);
void rebuild_today_rows(UiContext& ctx);
void update(UiContext& ctx);
void render_top(const UiContext& ctx, int stereo_px = 0);
void render_bottom(const UiContext& ctx);

void persist_if_dirty(UiContext& ctx, bool rotate_daily = false);

void open_vocab_editor(UiContext& ctx, uint32_t edit_id);
void open_vocab_review(UiContext& ctx);
void prompt_quick_vocab(UiContext& ctx);
void update_vocab_tab(UiContext& ctx);
void render_vocab_tab(const UiContext& ctx, const ThemeTokens& t);
void update_vocab_editor_modal(UiContext& ctx);
void render_vocab_editor_modal(const UiContext& ctx, const ThemeTokens& t);
void update_vocab_review_modal(UiContext& ctx);
void render_vocab_review_modal(const UiContext& ctx, const ThemeTokens& t);
void render_vocab_top(const UiContext& ctx, const ThemeTokens& t);
void render_vocab_review_top(const UiContext& ctx, const ThemeTokens& t);

} // namespace app_ui
} // namespace habit3ds
