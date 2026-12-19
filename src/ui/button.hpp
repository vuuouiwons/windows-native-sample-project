#pragma once

#include "ui/theme.hpp"

#include <functional>
#include <optional>
#include <string>

namespace ui {

/// Visual style presets for Button.
enum class ButtonVariant {
    Success,
    Danger,
    Neutral,
};

/// Visual interaction state passed when painting a Button.
struct ButtonState {
    bool hovered = false;
    bool pressed = false;
};

/// Reusable stateless button component with variant styling, hit-testing, and click callback.
class Button {
public:
    Button(std::wstring id, std::wstring label);

    static constexpr float kHeight = 44.0f;
    static constexpr float kCornerRadius = 8.0f;
    static constexpr float kDefaultWidth = 84.0f;

    Button& variant(ButtonVariant v);
    Button& fixed_width(float width);
    Button& on_click(std::function<void()> handler);

    const std::wstring& id() const { return id_; }
    float preferred_width() const;

    void set_bounds(const D2D1_RECT_F& bounds) { bounds_ = bounds; }
    const D2D1_RECT_F& bounds() const { return bounds_; }

    bool hit_test(float x, float y) const;
    void trigger_click() const;
    void paint(const PaintContext& ctx, const ButtonState& state) const;

private:
    std::wstring id_;
    std::wstring label_;
    ButtonVariant variant_ = ButtonVariant::Neutral;
    std::optional<float> fixed_width_;
    std::function<void()> on_click_;
    D2D1_RECT_F bounds_{};
};

} // namespace ui
