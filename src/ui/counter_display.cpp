#include "ui/counter_display.hpp"

#include <string>

namespace ui {

CounterDisplay::CounterDisplay(std::int32_t value) : value_(value) {}

void CounterDisplay::paint(const PaintContext& ctx, const D2D1_RECT_F& bounds) const {
    const D2D1_ROUNDED_RECT card = D2D1::RoundedRect(bounds, kCornerRadius, kCornerRadius);

    ctx.rt->FillRoundedRectangle(card, ctx.set_color(colors::kCardBg));
    ctx.rt->DrawRoundedRectangle(card, ctx.set_color(colors::kCardBorder), 1.0f);

    const std::wstring text = std::to_wstring(value_);
    ctx.rt->DrawTextW(
        text.c_str(),
        static_cast<UINT32>(text.size()),
        ctx.counter_font,
        bounds,
        ctx.set_color(colors::kCounterAccent)
    );
}

} // namespace ui
