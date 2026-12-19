#include "ui/header.hpp"

#include <utility>

namespace ui {

Header::Header(std::wstring title, std::wstring subtitle)
    : title_(std::move(title)), subtitle_(std::move(subtitle)) {}

void Header::paint(const PaintContext& ctx, const D2D1_RECT_F& bounds) const {
    const D2D1_RECT_F title_rect = D2D1::RectF(
        bounds.left,
        bounds.top,
        bounds.right,
        bounds.top + kTitleHeight
    );
    ctx.rt->DrawTextW(
        title_.c_str(),
        static_cast<UINT32>(title_.size()),
        ctx.title_font,
        title_rect,
        ctx.set_color(colors::kTextWhite)
    );

    const D2D1_RECT_F subtitle_rect = D2D1::RectF(
        bounds.left,
        title_rect.bottom + kGap,
        bounds.right,
        title_rect.bottom + kGap + kSubtitleHeight
    );
    ctx.rt->DrawTextW(
        subtitle_.c_str(),
        static_cast<UINT32>(subtitle_.size()),
        ctx.subtitle_font,
        subtitle_rect,
        ctx.set_color(colors::kTextMuted)
    );
}

} // namespace ui
