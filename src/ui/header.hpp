#pragma once

#include "ui/theme.hpp"

#include <string>

namespace ui {

/// Reusable stateless header component displaying a title and subtitle.
class Header {
public:
    Header(std::wstring title, std::wstring subtitle);

    static constexpr float kTitleHeight = 38.0f;
    static constexpr float kGap = 8.0f;
    static constexpr float kSubtitleHeight = 20.0f;
    static constexpr float kTotalHeight = kTitleHeight + kGap + kSubtitleHeight;

    void paint(const PaintContext& ctx, const D2D1_RECT_F& bounds) const;

private:
    std::wstring title_;
    std::wstring subtitle_;
};

} // namespace ui
