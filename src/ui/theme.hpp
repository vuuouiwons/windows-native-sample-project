#pragma once

#include <d2d1.h>
#include <dwrite.h>
#include <wrl/client.h>

#include <cstdint>

namespace ui {

/// Catppuccin Mocha palette matching the GPUI sample project.
namespace colors {
inline constexpr std::uint32_t kBackground      = 0x1e1e2e;
inline constexpr std::uint32_t kTextPrimary     = 0xcdd6f4;
inline constexpr std::uint32_t kTextWhite       = 0xffffff;
inline constexpr std::uint32_t kTextMuted       = 0xa6adc8;
inline constexpr std::uint32_t kCardBg          = 0x313244;
inline constexpr std::uint32_t kCardBorder      = 0x45475a;
inline constexpr std::uint32_t kCounterAccent   = 0x89b4fa;

inline constexpr std::uint32_t kSuccessBg       = 0xa6e3a1;
inline constexpr std::uint32_t kSuccessHover    = 0x94e2d5;
inline constexpr std::uint32_t kSuccessActive   = 0x40a02b;

inline constexpr std::uint32_t kDangerBg        = 0xf38ba8;
inline constexpr std::uint32_t kDangerHover     = 0xeba0ac;
inline constexpr std::uint32_t kDangerActive    = 0xd20f39;

inline constexpr std::uint32_t kNeutralBg       = 0x45475a;
inline constexpr std::uint32_t kNeutralHover    = 0x585b70;
inline constexpr std::uint32_t kNeutralActive   = 0x313244;

inline constexpr std::uint32_t kButtonDarkText  = 0x11111b;
} // namespace colors

inline D2D1_COLOR_F color_from_rgb(std::uint32_t rgb, float alpha = 1.0f) {
    const float r = static_cast<float>((rgb >> 16) & 0xFF) / 255.0f;
    const float g = static_cast<float>((rgb >> 8) & 0xFF) / 255.0f;
    const float b = static_cast<float>(rgb & 0xFF) / 255.0f;
    return D2D1::ColorF(r, g, b, alpha);
}

/// Shared Direct2D / DirectWrite typography and brush resources passed to UI components.
struct PaintContext {
    ID2D1RenderTarget* rt = nullptr;
    ID2D1SolidColorBrush* brush = nullptr;
    IDWriteTextFormat* title_font = nullptr;
    IDWriteTextFormat* subtitle_font = nullptr;
    IDWriteTextFormat* counter_font = nullptr;
    IDWriteTextFormat* button_large_font = nullptr;
    IDWriteTextFormat* button_small_font = nullptr;

    ID2D1SolidColorBrush* set_color(std::uint32_t rgb) const {
        brush->SetColor(color_from_rgb(rgb));
        return brush;
    }
};

} // namespace ui
