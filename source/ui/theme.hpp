#pragma once

#include "../core/models.hpp"

#include <array>
#include <cstdint>

namespace habit3ds {

// Packed ABGR8888 (matches citro2d C2D_Color32(r, g, b, a) memory layout directly)
struct Color {
    uint32_t abgr = 0xFF000000u;

    constexpr Color() noexcept = default;
    constexpr explicit Color(uint32_t raw_abgr) noexcept : abgr(raw_abgr) {}

    static constexpr Color rgba(uint8_t r, uint8_t g, uint8_t b, uint8_t a = 0xFF) noexcept {
        return Color(
            static_cast<uint32_t>(r) |
            (static_cast<uint32_t>(g) << 8) |
            (static_cast<uint32_t>(b) << 16) |
            (static_cast<uint32_t>(a) << 24)
        );
    }

    static constexpr Color hex(uint32_t rgb, uint8_t a = 0xFF) noexcept {
        return rgba(
            static_cast<uint8_t>((rgb >> 16) & 0xFFu),
            static_cast<uint8_t>((rgb >> 8) & 0xFFu),
            static_cast<uint8_t>(rgb & 0xFFu),
            a
        );
    }

    constexpr uint8_t r() const noexcept { return static_cast<uint8_t>(abgr & 0xFFu); }
    constexpr uint8_t g() const noexcept { return static_cast<uint8_t>((abgr >> 8) & 0xFFu); }
    constexpr uint8_t b() const noexcept { return static_cast<uint8_t>((abgr >> 16) & 0xFFu); }
    constexpr uint8_t a() const noexcept { return static_cast<uint8_t>((abgr >> 24) & 0xFFu); }

    constexpr Color with_alpha(uint8_t new_a) const noexcept {
        return rgba(r(), g(), b(), new_a);
    }

    constexpr bool operator==(Color o) const noexcept { return abgr == o.abgr; }
    constexpr bool operator!=(Color o) const noexcept { return abgr != o.abgr; }
};

constexpr Color blend_color(Color base, Color target, uint8_t weight_0_to_255) noexcept {
    uint32_t w = weight_0_to_255;
    uint32_t inv = 255u - w;
    uint8_t nr = static_cast<uint8_t>((base.r() * inv + target.r() * w + 127u) / 255u);
    uint8_t ng = static_cast<uint8_t>((base.g() * inv + target.g() * w + 127u) / 255u);
    uint8_t nb = static_cast<uint8_t>((base.b() * inv + target.b() * w + 127u) / 255u);
    return Color::rgba(nr, ng, nb, 0xFF);
}

using HeatmapRamp = std::array<Color, 5>;

enum class AccentId : uint8_t {
    Sage       = 0,
    Terracotta = 1,
    SlateBlue  = 2,
    Mustard    = 3,
    Ocean      = 4,
    Plum       = 5,
    Graphite   = 6,
    Copper     = 7,
    Rose       = 8,
    MatchaLeaf = 9
};

inline constexpr uint8_t kAccentCount = 10;

struct AccentSpec {
    AccentId    id;
    const char* key;
    Color       light_fg; // Warm Japanese ink pigment for paper themes
    Color       dark_fg;  // Soft luminous pastel pigment for cozy night theme
};

inline constexpr std::array<AccentSpec, kAccentCount> kAccents = {{
    { AccentId::Sage,       "sage",       Color::hex(0x4A7C59), Color::hex(0x7EC093) },
    { AccentId::Terracotta, "terracotta", Color::hex(0xBF5B45), Color::hex(0xE58E79) },
    { AccentId::SlateBlue,  "slateblue",  Color::hex(0x4B6B9E), Color::hex(0x88AAE0) },
    { AccentId::Mustard,    "mustard",    Color::hex(0xB88428), Color::hex(0xE2B862) },
    { AccentId::Ocean,      "ocean",      Color::hex(0x367580), Color::hex(0x6EB8C4) },
    { AccentId::Plum,       "plum",       Color::hex(0x82557E), Color::hex(0xBA8BB6) },
    { AccentId::Graphite,   "graphite",   Color::hex(0x5B5550), Color::hex(0xABA49D) },
    { AccentId::Copper,     "copper",     Color::hex(0xA86034), Color::hex(0xD99266) },
    { AccentId::Rose,       "rose",       Color::hex(0xBD5F73), Color::hex(0xEA93A6) },
    { AccentId::MatchaLeaf, "matcha",     Color::hex(0x63844E), Color::hex(0x9BC284) }
}};

struct ThemeTokens {
    ThemeMode mode;

    Color bg;
    Color surface;
    Color surface_alt;
    Color border;
    Color border_strong;

    Color text_primary;
    Color text_secondary;
    Color text_muted;

    Color accent;
    Color accent_subtle;
    Color high_priority;
    Color skip_marker;
    Color danger;

    Color heat_empty;
    Color paper_dot;    // Delicate Hobonichi dot-grid ink (v7.0)
    Color card_shadow;  // Soft 1px warm paper elevation shadow (v7.0)
};

namespace theme {

inline constexpr int kTopWidth      = 400;
inline constexpr int kTopHeight     = 240;
inline constexpr int kBottomWidth   = 320;
inline constexpr int kBottomHeight  = 240;
inline constexpr int kGridUnit      = 4;
inline constexpr int kHeaderHeight  = 28;
inline constexpr int kTabBarHeight  = 32;
inline constexpr int kMinRowHeight  = 36;

constexpr bool is_light_theme(ThemeMode mode) noexcept {
    return mode == ThemeMode::Paper     ||
           mode == ThemeMode::RetroMono ||
           mode == ThemeMode::Sakura    ||
           mode == ThemeMode::Matcha    ||
           mode == ThemeMode::Lavender  ||
           mode == ThemeMode::Peach;
}

constexpr Color ink_on_accent(ThemeMode mode) noexcept {
    if (mode == ThemeMode::RetroMono)    return Color::hex(0xD7DFC6);
    if (mode == ThemeMode::HighContrast) return Color::hex(0x000000);
    if (is_light_theme(mode))            return Color::hex(0xFFFDF9);
    return Color::hex(0x18161B);
}

constexpr const AccentSpec& accent_spec(uint8_t index) noexcept {
    return kAccents[index < kAccentCount ? index : 0u];
}

constexpr Color accent_color(ThemeMode mode, uint8_t accent_index) noexcept {
    if (mode == ThemeMode::RetroMono)    return Color::hex(0x1E261B);
    if (mode == ThemeMode::HighContrast) return Color::hex(0xFFFFFF);
    const auto& spec = accent_spec(accent_index);
    return is_light_theme(mode) ? spec.light_fg : spec.dark_fg;
}

constexpr Color mood_color(ThemeMode mode, MoodLevel lvl) noexcept {
    if (mode == ThemeMode::RetroMono)    return Color::hex(0x1E261B);
    if (mode == ThemeMode::HighContrast) return Color::hex(0xFFFFFF);
    bool light = is_light_theme(mode);
    switch (lvl) {
        case MoodLevel::Awful: return light ? Color::hex(0xB8595B) : Color::hex(0xE08486);
        case MoodLevel::Low:   return light ? Color::hex(0xC4844C) : Color::hex(0xE5AA74);
        case MoodLevel::Calm:  return light ? Color::hex(0x63859E) : Color::hex(0x8FB4CE);
        case MoodLevel::Good:  return light ? Color::hex(0x579268) : Color::hex(0x85C497);
        case MoodLevel::Great: return light ? Color::hex(0xC7647B) : Color::hex(0xED94A8);
        case MoodLevel::None:
        default:               return light ? Color::hex(0xAC9F96) : Color::hex(0x706B74);
    }
}

constexpr Color vocab_cat_color(ThemeMode mode, VocabCategory c) noexcept {
    switch (c) {
        case VocabCategory::Verb:      return accent_color(mode, static_cast<uint8_t>(AccentId::Ocean));
        case VocabCategory::Idiom:     return accent_color(mode, static_cast<uint8_t>(AccentId::Plum));
        case VocabCategory::Academic:  return accent_color(mode, static_cast<uint8_t>(AccentId::SlateBlue));
        case VocabCategory::Adjective: return accent_color(mode, static_cast<uint8_t>(AccentId::Terracotta));
        case VocabCategory::Daily:
        default:                       return accent_color(mode, static_cast<uint8_t>(AccentId::Rose));
    }
}

constexpr Color heat_empty_for(ThemeMode mode) noexcept {
    switch (mode) {
        case ThemeMode::Paper:        return Color::hex(0xE9E2D2);
        case ThemeMode::Sakura:       return Color::hex(0xF0E2DC);
        case ThemeMode::Matcha:       return Color::hex(0xDFE6D3);
        case ThemeMode::Lavender:     return Color::hex(0xE5DFEE);
        case ThemeMode::Peach:        return Color::hex(0xF0E1D0);
        case ThemeMode::RetroMono:    return Color::hex(0xC2CCA9);
        case ThemeMode::HighContrast: return Color::hex(0x1C1C1C);
        case ThemeMode::Slate:
        default:                      return Color::hex(0x28252E);
    }
}

constexpr HeatmapRamp build_heatmap_ramp(ThemeMode mode, uint8_t accent_index) noexcept {
    if (mode == ThemeMode::RetroMono) {
        return HeatmapRamp{
            Color::hex(0xC2CCA9), Color::hex(0x9BAA82), Color::hex(0x6D7E5A),
            Color::hex(0x435138), Color::hex(0x1E261B)
        };
    }
    if (mode == ThemeMode::HighContrast) {
        return HeatmapRamp{
            Color::hex(0x1C1C1C), Color::hex(0x525252), Color::hex(0x8A8A8A),
            Color::hex(0xC4C4C4), Color::hex(0xFFFFFF)
        };
    }
    Color empty = heat_empty_for(mode);
    Color peak  = accent_color(mode, accent_index);
    return HeatmapRamp{
        empty,
        blend_color(empty, peak, 68),
        blend_color(empty, peak, 132),
        blend_color(empty, peak, 196),
        peak
    };
}

constexpr ThemeTokens make_tokens(ThemeMode mode, uint8_t primary_accent = 0) noexcept {
    Color acc = accent_color(mode, primary_accent);

    if (mode == ThemeMode::Paper) {
        // Hobonichi Techo Warm Rice-Cream Paper + Sepia Espresso Ink
        Color bg      = Color::hex(0xF5EFE3);
        Color surface = Color::hex(0xFFFEFA);
        return ThemeTokens{
            ThemeMode::Paper, bg, surface, Color::hex(0xEFE7D8), Color::hex(0xE0D7C5), Color::hex(0xB9AC96),
            Color::hex(0x312822), Color::hex(0x6E6258), Color::hex(0x9C8F82),
            acc, blend_color(surface, acc, 34), Color::hex(0xBF5B45), Color::hex(0x968B7E), Color::hex(0xB8423B),
            Color::hex(0xE9E2D2), Color::hex(0xD8CEBC), Color::hex(0xE5DCCB)
        };
    }
    if (mode == ThemeMode::Sakura) {
        // Sakura Mochi — Warm Rice-Blush Washi + Cocoa Espresso Ink
        Color bg      = Color::hex(0xFBF3EE);
        Color surface = Color::hex(0xFFFDFB);
        return ThemeTokens{
            ThemeMode::Sakura, bg, surface, Color::hex(0xF5E7E1), Color::hex(0xE8D4CC), Color::hex(0xC9ACA3),
            Color::hex(0x3A2B29), Color::hex(0x755F5C), Color::hex(0xA48E8B),
            acc, blend_color(surface, acc, 36), Color::hex(0xC65A4F), Color::hex(0x9F8E8B), Color::hex(0xB8424D),
            Color::hex(0xF0E2DC), Color::hex(0xE1CEC6), Color::hex(0xEDE0DA)
        };
    }
    if (mode == ThemeMode::Matcha) {
        // Matcha Tea House — Creamy Oat Paper + Deep Pine-Tea Ink
        Color bg      = Color::hex(0xF1F3E8);
        Color surface = Color::hex(0xFCFDF8);
        return ThemeTokens{
            ThemeMode::Matcha, bg, surface, Color::hex(0xE6ECDA), Color::hex(0xD3DEC4), Color::hex(0x9EB08B),
            Color::hex(0x283225), Color::hex(0x5B6956), Color::hex(0x889681),
            acc, blend_color(surface, acc, 34), Color::hex(0xBD5E44), Color::hex(0x879480), Color::hex(0xB5423C),
            Color::hex(0xDFE6D3), Color::hex(0xCBD7BA), Color::hex(0xE0E6D5)
        };
    }
    if (mode == ThemeMode::Lavender) {
        // Misty Wisteria Paper + Warm Plum-Charcoal Ink
        Color bg      = Color::hex(0xF4F0F8);
        Color surface = Color::hex(0xFDFCFE);
        return ThemeTokens{
            ThemeMode::Lavender, bg, surface, Color::hex(0xEAE3F4), Color::hex(0xDBD2EA), Color::hex(0xAFA3C7),
            Color::hex(0x2E2638), Color::hex(0x645A73), Color::hex(0x9389A3),
            acc, blend_color(surface, acc, 36), Color::hex(0xC05A55), Color::hex(0x9087A0), Color::hex(0xB84252),
            Color::hex(0xE5DFEE), Color::hex(0xD2C8E2), Color::hex(0xE4DDEF)
        };
    }
    if (mode == ThemeMode::Peach) {
        // Warm Honey-Apricot Linen Paper + Cinnamon Espresso Ink
        Color bg      = Color::hex(0xFAF1E6);
        Color surface = Color::hex(0xFFFDF8);
        return ThemeTokens{
            ThemeMode::Peach, bg, surface, Color::hex(0xF4E5D4), Color::hex(0xE7D2BC), Color::hex(0xC7A88C),
            Color::hex(0x3A2B21), Color::hex(0x756151), Color::hex(0xA48F7E),
            acc, blend_color(surface, acc, 36), Color::hex(0xC2563E), Color::hex(0x9E8D7E), Color::hex(0xB64034),
            Color::hex(0xF0E1D0), Color::hex(0xDFC9B1), Color::hex(0xECDCC9)
        };
    }
    if (mode == ThemeMode::HighContrast) {
        return ThemeTokens{
            ThemeMode::HighContrast, Color::hex(0x000000), Color::hex(0x0A0A0A), Color::hex(0x1A1A1A),
            Color::hex(0x5C5C5C), Color::hex(0xFFFFFF), Color::hex(0xFFFFFF), Color::hex(0xD4D4D4), Color::hex(0x9E9E9E),
            Color::hex(0xFFFFFF), Color::hex(0x242424), Color::hex(0xFFD60A), Color::hex(0xA6A6A6), Color::hex(0xFF4D4F),
            Color::hex(0x1C1C1C), Color::hex(0x000000), Color::hex(0x000000)
        };
    }
    if (mode == ThemeMode::RetroMono) {
        Color bg      = Color::hex(0xCAD4B4);
        Color surface = Color::hex(0xD7DFC6);
        return ThemeTokens{
            ThemeMode::RetroMono, bg, surface, Color::hex(0xBCC7A3), Color::hex(0x8D9B74), Color::hex(0x3D4933),
            Color::hex(0x1E261B), Color::hex(0x435138), Color::hex(0x647353),
            Color::hex(0x1E261B), Color::hex(0xB5C19B), Color::hex(0x2B3424), Color::hex(0x647353), Color::hex(0x1E261B),
            Color::hex(0xC2CCA9), Color::hex(0xA8B590), Color::hex(0xB5C09D)
        };
    }

    // Cozy Night Library (Warm Walnut-Indigo + Soft Cream Ink)
    Color bg      = Color::hex(0x18161C);
    Color surface = Color::hex(0x221F27);
    return ThemeTokens{
        ThemeMode::Slate, bg, surface, Color::hex(0x2B2732), Color::hex(0x36313E), Color::hex(0x575063),
        Color::hex(0xF1EBE2), Color::hex(0xA59CA9), Color::hex(0x736B78),
        acc, blend_color(surface, acc, 46), Color::hex(0xE28872), Color::hex(0x7C7484), Color::hex(0xDE686B),
        Color::hex(0x28252E), Color::hex(0x2E2A35), Color::hex(0x110F14)
    };
}

} // namespace theme
} // namespace habit3ds
