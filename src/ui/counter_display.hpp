#pragma once

#include "ui/theme.hpp"

#include <cstdint>

namespace ui {

/// Reusable stateless card component that displays a numeric counter value.
class CounterDisplay {
public:
    explicit CounterDisplay(std::int32_t value);

    static constexpr float kMinWidth = 160.0f;
    static constexpr float kHeight = 72.0f;
    static constexpr float kCornerRadius = 12.0f;

    void paint(const PaintContext& ctx, const D2D1_RECT_F& bounds) const;

private:
    std::int32_t value_;
};

} // namespace ui
