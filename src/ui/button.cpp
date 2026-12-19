#include "ui/button.hpp"

#include <utility>

namespace ui {

namespace {

struct VariantColors {
    std::uint32_t bg;
    std::uint32_t hover_bg;
    std::uint32_t active_bg;
    std::uint32_t text;
    bool is_large;
};

VariantColors palette_for(ButtonVariant variant) {
    switch (variant) {
    case ButtonVariant::Success:
        return {
            colors::kSuccessBg,
            colors::kSuccessHover,
            colors::kSuccessActive,
            colors::kButtonDarkText,
            true,
        };
    case ButtonVariant::Danger:
        return {
            colors::kDangerBg,
            colors::kDangerHover,
            colors::kDangerActive,
            colors::kButtonDarkText,
            true,
        };
    case ButtonVariant::Neutral:
    default:
        return {
            colors::kNeutralBg,
            colors::kNeutralHover,
            colors::kNeutralActive,
            colors::kTextPrimary,
            false,
        };
    }
}

} // namespace

Button::Button(std::wstring id, std::wstring label)
    : id_(std::move(id)), label_(std::move(label)) {}

Button& Button::variant(ButtonVariant v) {
    variant_ = v;
    return *this;
}

Button& Button::fixed_width(float width) {
    fixed_width_ = width;
    return *this;
}

Button& Button::on_click(std::function<void()> handler) {
    on_click_ = std::move(handler);
    return *this;
}

float Button::preferred_width() const {
    return fixed_width_.value_or(kDefaultWidth);
}

bool Button::hit_test(float x, float y) const {
    return x >= bounds_.left && x <= bounds_.right &&
           y >= bounds_.top && y <= bounds_.bottom;
}

void Button::trigger_click() const {
    if (on_click_) {
        on_click_();
    }
}

void Button::paint(const PaintContext& ctx, const ButtonState& state) const {
    const auto palette = palette_for(variant_);

    std::uint32_t fill = palette.bg;
    if (state.pressed && state.hovered) {
        fill = palette.active_bg;
    } else if (state.hovered) {
        fill = palette.hover_bg;
    }

    const D2D1_ROUNDED_RECT rect = D2D1::RoundedRect(bounds_, kCornerRadius, kCornerRadius);
    ctx.rt->FillRoundedRectangle(rect, ctx.set_color(fill));

    IDWriteTextFormat* font = palette.is_large ? ctx.button_large_font : ctx.button_small_font;
    ctx.rt->DrawTextW(
        label_.c_str(),
        static_cast<UINT32>(label_.size()),
        font,
        bounds_,
        ctx.set_color(palette.text)
    );
}

} // namespace ui
