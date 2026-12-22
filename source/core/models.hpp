#pragma once

#include "calendar.hpp"

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace habit3ds {

inline constexpr uint32_t kSchemaVersion = 2;

// Weekday bitmask constants (ISO: Mon=bit0 .. Sun=bit6)
inline constexpr uint8_t kDayMon = 1u << 0;
inline constexpr uint8_t kDayTue = 1u << 1;
inline constexpr uint8_t kDayWed = 1u << 2;
inline constexpr uint8_t kDayThu = 1u << 3;
inline constexpr uint8_t kDayFri = 1u << 4;
inline constexpr uint8_t kDaySat = 1u << 5;
inline constexpr uint8_t kDaySun = 1u << 6;
inline constexpr uint8_t kDaysAll = 0x7Fu;
inline constexpr uint8_t kDaysWeekdays = kDayMon | kDayTue | kDayWed | kDayThu | kDayFri;

// -----------------------------------------------------------------------------
// 1. Habit Pillar
// -----------------------------------------------------------------------------
enum class HabitKind : uint8_t {
    Boolean   = 0, // Done / Not done
    Quant     = 1, // Target + Unit + Step (e.g. 2000 ml / +250)
    Avoidance = 2  // Negative habit (e.g. No sugar; completed = avoided)
};

enum class ScheduleKind : uint8_t {
    Daily        = 0,
    SpecificDays = 1, // Uses weekday_mask
    TimesPerWeek = 2  // Uses weekly_quota (1..7)
};

enum class TimeSlot : uint8_t {
    Anytime   = 0,
    Morning   = 1,
    Afternoon = 2,
    Evening   = 3
};

// Japanese Stationery Hanko Stamp Icons (v7.0)
enum class HabitStamp : uint8_t {
    Flower = 0, // 5-petal blossom stamp
    Star   = 1, // Pixel star stamp
    Heart  = 2, // Warm heart stamp
    Leaf   = 3, // Botanical leaf stamp
    Check  = 4  // Classic crisp check stamp
};

inline constexpr uint8_t kHabitStampCount = 5;

enum class HabitEntryStatus : uint8_t {
    None      = 0,
    Completed = 1,
    Skipped   = 2, // Planned rest/skip day — preserves streak honestly
    Failed    = 3  // Explicit slip (mainly for Avoidance habits)
};

struct Habit {
    uint32_t     id             = 0;
    std::string  name;
    HabitKind    kind           = HabitKind::Boolean;
    ScheduleKind schedule       = ScheduleKind::Daily;
    TimeSlot     time_slot      = TimeSlot::Anytime;
    HabitStamp   stamp          = HabitStamp::Flower;
    uint8_t      weekday_mask   = kDaysAll;
    uint8_t      weekly_quota   = 7;
    uint8_t      accent_index   = 0;

    int32_t      target_x10     = 10;
    int32_t      step_x10       = 10;
    std::string  unit;

    Date         created_date{};
    bool         archived       = false;
    uint16_t     sort_order     = 0;

    constexpr bool is_scheduled_on(Date d) const noexcept {
        if (archived) return false;
        if (schedule == ScheduleKind::SpecificDays) {
            return (weekday_mask & calendar::weekday_mask(d)) != 0;
        }
        return true;
    }
};

struct HabitLog {
    uint32_t         habit_id  = 0;
    Date             date{};
    HabitEntryStatus status    = HabitEntryStatus::None;
    int32_t          value_x10 = 0;
};

struct HabitMetrics {
    uint32_t current_streak   = 0;
    uint32_t best_streak      = 0;
    uint8_t  consistency_pct  = 0;
    uint32_t total_completed  = 0;
    uint32_t total_skipped    = 0;
};

// -----------------------------------------------------------------------------
// 1b. Daily Mood Pillar
// -----------------------------------------------------------------------------
enum class MoodLevel : uint8_t {
    None  = 0,
    Awful = 1, // Zor
    Low   = 2, // Yorgun
    Calm  = 3, // Sakin
    Good  = 4, // İyi
    Great = 5  // Harika
};

struct MoodLog {
    Date        date{};
    MoodLevel   mood = MoodLevel::None;
    std::string note;
};

// -----------------------------------------------------------------------------
// 1c. Daily English Vocabulary & Leitner SRS Pillar
// -----------------------------------------------------------------------------
enum class VocabCategory : uint8_t {
    Daily     = 0, // Günlük
    Verb      = 1, // Fiil
    Idiom     = 2, // İfade
    Academic  = 3, // Akademik
    Adjective = 4  // Sıfat
};

inline constexpr uint8_t kVocabCategoryCount = 5;

enum class VocabReviewGrade : uint8_t {
    Again = 0,
    Hard  = 1,
    Good  = 2
};

struct VocabEntry {
    uint32_t      id               = 0;
    std::string   word;
    std::string   meaning;
    std::string   example;
    VocabCategory category         = VocabCategory::Daily;
    Date          added_date{};
    Date          next_review_date{};
    uint8_t       mastery_box      = 0;
    uint16_t      review_count     = 0;
    uint16_t      correct_count    = 0;
    bool          favorite         = false;
    bool          archived         = false;

    constexpr bool is_due_on(Date d) const noexcept {
        if (archived) return false;
        if (!calendar::is_valid_date(next_review_date)) return true;
        return next_review_date <= d;
    }

    constexpr bool is_mastered() const noexcept {
        return !archived && mastery_box >= 5;
    }
};

// -----------------------------------------------------------------------------
// 2. Agenda & Task Planner Pillar
// -----------------------------------------------------------------------------
enum class Priority : uint8_t {
    Normal = 0,
    High   = 1
};

enum class Recurrence : uint8_t {
    None    = 0,
    Daily   = 1,
    Weekly  = 2,
    Monthly = 3
};

enum class AgendaStatus : uint8_t {
    Pending   = 0,
    Completed = 1,
    Cancelled = 2
};

struct AgendaItem {
    uint32_t     id             = 0;
    std::string  title;
    Date         date{};
    std::optional<TimeOfDay> start_time;
    uint16_t     duration_min   = 0;
    Priority     priority       = Priority::Normal;
    Recurrence   recurrence     = Recurrence::None;
    AgendaStatus status         = AgendaStatus::Pending;
    std::string  category;
    uint8_t      accent_index   = 2;
    uint16_t     rollover_count = 0;

    constexpr bool is_time_blocked() const noexcept {
        return start_time.has_value();
    }
    constexpr bool is_open() const noexcept {
        return status == AgendaStatus::Pending;
    }
};

// -----------------------------------------------------------------------------
// 3. Block-Based Markdown Notes Pillar (Obsidian-compatible .md)
// -----------------------------------------------------------------------------
enum class BlockKind : uint8_t {
    Heading1  = 0,
    Heading2  = 1,
    Paragraph = 2,
    Checklist = 3,
    Bullet    = 4,
    Quote     = 5,
    Divider   = 6
};

struct NoteBlock {
    uint32_t    id      = 0;
    BlockKind   kind    = BlockKind::Paragraph;
    std::string text;
    bool        checked = false;
};

enum class NoteScope : uint8_t {
    Daily      = 0,
    Standalone = 1,
    Inbox      = 2
};

struct NoteDocument {
    std::string            slug;
    std::string            title;
    NoteScope              scope  = NoteScope::Standalone;
    std::optional<Date>    linked_date;
    std::string            folder;
    std::vector<std::string> tags;
    bool                   pinned = false;
    std::vector<NoteBlock> blocks;

    uint32_t count_checklist_total() const noexcept {
        uint32_t n = 0;
        for (const auto& b : blocks) {
            if (b.kind == BlockKind::Checklist) ++n;
        }
        return n;
    }

    uint32_t count_checklist_done() const noexcept {
        uint32_t n = 0;
        for (const auto& b : blocks) {
            if (b.kind == BlockKind::Checklist && b.checked) ++n;
        }
        return n;
    }
};

// -----------------------------------------------------------------------------
// 4. Application Configuration & Navigation Enums
// -----------------------------------------------------------------------------
enum class ThemeMode : uint8_t {
    Paper        = 0, // Hobonichi Krem
    Slate        = 1, // Gece Kütüphanesi (Cozy Dark)
    HighContrast = 2, // Yüksek Kontrast
    RetroMono    = 3, // Retro Mono LCD
    Sakura       = 4, // Sakura Mochi (Warm Rice-Blush Stationery)
    Matcha       = 5, // Matcha Çay Evi (Oat & Tea Stationery)
    Lavender     = 6, // Lavanta & Bulut (Wisteria Paper)
    Peach        = 7  // Bal & Şeftali (Apricot Linen Paper)
};

inline constexpr uint8_t kThemeModeCount = 8;

// 4 spacious stationery index tabs (Notes are an inseparable core part of Agenda!)
enum class MainTab : uint8_t {
    Today    = 0, // Bugün
    Vocab    = 1, // Kelime
    Agenda   = 2, // Ajanda (Görevler + Notlar)
    Analysis = 3  // Analiz
};

inline constexpr int kMainTabCount = 4;

enum class AgendaSection : uint8_t {
    Tasks = 0, // Görevler & Zaman Çizelgesi
    Notes = 1  // Notlar & Günlük Defter
};

enum class TopViewMode : uint8_t {
    Heatmap     = 0,
    Trend       = 1,
    Calendar    = 2,
    NotePreview = 3
};

struct AppConfig {
    uint32_t    schema_version  = kSchemaVersion;
    ThemeMode   theme           = ThemeMode::Sakura;
    uint8_t     primary_accent  = 8;       // 8 = Kiraz (Dusty Sakura Rose)
    uint8_t     day_cutoff_hour = 4;       // 0..12, default 04:00
    bool        sound_enabled   = true;
    std::string language        = "tr";
    bool        depth_3d        = false;
    std::string owner_name      = "Nisa";
    bool        show_garden     = true;
    bool        show_daily_word = true;
    bool        dot_grid        = true;    // Hobonichi dot-grid stationery paper (v7.0)
};

} // namespace habit3ds
