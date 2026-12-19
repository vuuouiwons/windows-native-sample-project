#include "counter/view.hpp"

#include "ui/counter_display.hpp"
#include "ui/header.hpp"

#include <dwmapi.h>
#include <windowsx.h>

#include <algorithm>
#include <utility>

namespace counter {

namespace {

constexpr wchar_t kWindowClassName[] = L"WindowsNativeCounterWindow";
constexpr wchar_t kWindowTitle[] = L"Hello World - Windows Native Counter";
constexpr int kInitialClientWidthDip = 420;
constexpr int kInitialClientHeightDip = 320;
constexpr float kSectionGap = 24.0f;
constexpr float kButtonGap = 16.0f;

HRESULT create_centered_text_format(
    IDWriteFactory* factory,
    const wchar_t* font_family,
    DWRITE_FONT_WEIGHT weight,
    float size_dip,
    IDWriteTextFormat** out_format
) {
    HRESULT hr = factory->CreateTextFormat(
        font_family,
        nullptr,
        weight,
        DWRITE_FONT_STYLE_NORMAL,
        DWRITE_FONT_STRETCH_NORMAL,
        size_dip,
        L"en-US",
        out_format
    );
    if (SUCCEEDED(hr)) {
        (*out_format)->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
        (*out_format)->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
    }
    return hr;
}

void enable_dark_titlebar(HWND hwnd) {
    constexpr DWORD kDwmwaUseImmersiveDarkMode = 20;
    constexpr DWORD kDwmwaUseImmersiveDarkModeLegacy = 19;
    const BOOL enabled = TRUE;
    if (FAILED(DwmSetWindowAttribute(hwnd, kDwmwaUseImmersiveDarkMode, &enabled, sizeof(enabled)))) {
        DwmSetWindowAttribute(hwnd, kDwmwaUseImmersiveDarkModeLegacy, &enabled, sizeof(enabled));
    }
}

} // namespace

CounterView::CounterView(CounterService service) : service_(std::move(service)) {
    buttons_.reserve(3);

    ui::Button decrement_btn(L"decrement-btn", L"-");
    decrement_btn
        .variant(ui::ButtonVariant::Danger)
        .fixed_width(56.0f)
        .on_click([this]() { on_decrement(); });
    buttons_.push_back(std::move(decrement_btn));

    ui::Button reset_btn(L"reset-btn", L"Reset");
    reset_btn
        .variant(ui::ButtonVariant::Neutral)
        .on_click([this]() { on_reset(); });
    buttons_.push_back(std::move(reset_btn));

    ui::Button increment_btn(L"increment-btn", L"+");
    increment_btn
        .variant(ui::ButtonVariant::Success)
        .fixed_width(56.0f)
        .on_click([this]() { on_increment(); });
    buttons_.push_back(std::move(increment_btn));
}

CounterView::~CounterView() {
    discard_device_resources();
}

bool CounterView::create_window(HINSTANCE instance, int show_cmd) {
    if (FAILED(ensure_device_independent_resources())) {
        return false;
    }

    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = &CounterView::window_proc;
    wc.hInstance = instance;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hIcon = LoadIconW(nullptr, IDI_APPLICATION);
    wc.hIconSm = LoadIconW(nullptr, IDI_APPLICATION);
    wc.lpszClassName = kWindowClassName;

    if (!RegisterClassExW(&wc) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) {
        return false;
    }

    const UINT dpi = GetDpiForSystem();
    const DWORD style = WS_OVERLAPPEDWINDOW;
    const DWORD ex_style = 0;

    RECT rect{
        0,
        0,
        MulDiv(kInitialClientWidthDip, static_cast<int>(dpi), 96),
        MulDiv(kInitialClientHeightDip, static_cast<int>(dpi), 96),
    };
    AdjustWindowRectExForDpi(&rect, style, FALSE, ex_style, dpi);

    const int window_width = rect.right - rect.left;
    const int window_height = rect.bottom - rect.top;

    RECT work_area{};
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &work_area, 0);
    const int pos_x = work_area.left + ((work_area.right - work_area.left) - window_width) / 2;
    const int pos_y = work_area.top + ((work_area.bottom - work_area.top) - window_height) / 2;

    hwnd_ = CreateWindowExW(
        ex_style,
        kWindowClassName,
        kWindowTitle,
        style,
        pos_x,
        pos_y,
        window_width,
        window_height,
        nullptr,
        nullptr,
        instance,
        this
    );

    if (!hwnd_) {
        return false;
    }

    enable_dark_titlebar(hwnd_);
    ShowWindow(hwnd_, show_cmd);
    UpdateWindow(hwnd_);
    return true;
}

LRESULT CALLBACK CounterView::window_proc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam) {
    CounterView* view = nullptr;

    if (msg == WM_NCCREATE) {
        auto* create_struct = reinterpret_cast<CREATESTRUCTW*>(lparam);
        view = static_cast<CounterView*>(create_struct->lpCreateParams);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(view));
        view->hwnd_ = hwnd;
    } else {
        view = reinterpret_cast<CounterView*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    }

    if (view) {
        return view->handle_message(msg, wparam, lparam);
    }

    return DefWindowProcW(hwnd, msg, wparam, lparam);
}

LRESULT CounterView::handle_message(UINT msg, WPARAM wparam, LPARAM lparam) {
    switch (msg) {
    case WM_ERASEBKGND:
        return 1;

    case WM_PAINT:
        on_paint();
        return 0;

    case WM_SIZE:
        if (render_target_) {
            const UINT width = LOWORD(lparam);
            const UINT height = HIWORD(lparam);
            render_target_->Resize(D2D1::SizeU(width, height));
            const D2D1_SIZE_F dip_size = render_target_->GetSize();
            update_layout(dip_size.width, dip_size.height);
        }
        invalidate();
        return 0;

    case WM_DPICHANGED: {
        const auto* suggested = reinterpret_cast<const RECT*>(lparam);
        SetWindowPos(
            hwnd_,
            nullptr,
            suggested->left,
            suggested->top,
            suggested->right - suggested->left,
            suggested->bottom - suggested->top,
            SWP_NOZORDER | SWP_NOACTIVATE
        );
        if (render_target_) {
            const float dpi = static_cast<float>(HIWORD(wparam));
            render_target_->SetDpi(dpi, dpi);
            const D2D1_SIZE_F dip_size = render_target_->GetSize();
            update_layout(dip_size.width, dip_size.height);
        }
        invalidate();
        return 0;
    }

    case WM_GETMINMAXINFO: {
        auto* mmi = reinterpret_cast<MINMAXINFO*>(lparam);
        const UINT dpi = hwnd_ ? GetDpiForWindow(hwnd_) : GetDpiForSystem();
        mmi->ptMinTrackSize.x = MulDiv(320, static_cast<int>(dpi), 96);
        mmi->ptMinTrackSize.y = MulDiv(260, static_cast<int>(dpi), 96);
        return 0;
    }

    case WM_MOUSEMOVE:
        on_mouse_move(GET_X_LPARAM(lparam), GET_Y_LPARAM(lparam));
        return 0;

    case WM_MOUSELEAVE:
        on_mouse_leave();
        return 0;

    case WM_LBUTTONDOWN:
        on_left_button_down(GET_X_LPARAM(lparam), GET_Y_LPARAM(lparam));
        return 0;

    case WM_LBUTTONUP:
        on_left_button_up(GET_X_LPARAM(lparam), GET_Y_LPARAM(lparam));
        return 0;

    case WM_SETCURSOR:
        if (LOWORD(lparam) == HTCLIENT && hovered_button_.has_value()) {
            SetCursor(LoadCursorW(nullptr, IDC_HAND));
            return TRUE;
        }
        break;

    case WM_KEYDOWN:
        on_key_down(wparam);
        return 0;

    case WM_DESTROY:
        discard_device_resources();
        PostQuitMessage(0);
        return 0;

    default:
        break;
    }

    return DefWindowProcW(hwnd_, msg, wparam, lparam);
}

void CounterView::on_increment() {
    service_.increment();
    invalidate();
}

void CounterView::on_decrement() {
    service_.decrement();
    invalidate();
}

void CounterView::on_reset() {
    service_.reset();
    invalidate();
}

void CounterView::invalidate() const {
    if (hwnd_) {
        InvalidateRect(hwnd_, nullptr, FALSE);
    }
}

HRESULT CounterView::ensure_device_independent_resources() {
    if (!d2d_factory_) {
        HRESULT hr = D2D1CreateFactory(
            D2D1_FACTORY_TYPE_SINGLE_THREADED,
            d2d_factory_.GetAddressOf()
        );
        if (FAILED(hr)) {
            return hr;
        }
    }

    if (!dwrite_factory_) {
        HRESULT hr = DWriteCreateFactory(
            DWRITE_FACTORY_TYPE_SHARED,
            __uuidof(IDWriteFactory),
            reinterpret_cast<IUnknown**>(dwrite_factory_.GetAddressOf())
        );
        if (FAILED(hr)) {
            return hr;
        }
    }

    if (!title_font_) {
        HRESULT hr = create_centered_text_format(
            dwrite_factory_.Get(), L"Segoe UI", DWRITE_FONT_WEIGHT_BOLD, 30.0f, &title_font_
        );
        if (FAILED(hr)) {
            return hr;
        }
    }

    if (!subtitle_font_) {
        HRESULT hr = create_centered_text_format(
            dwrite_factory_.Get(), L"Segoe UI", DWRITE_FONT_WEIGHT_NORMAL, 14.0f, &subtitle_font_
        );
        if (FAILED(hr)) {
            return hr;
        }
    }

    if (!counter_font_) {
        HRESULT hr = create_centered_text_format(
            dwrite_factory_.Get(), L"Segoe UI", DWRITE_FONT_WEIGHT_BOLD, 32.0f, &counter_font_
        );
        if (FAILED(hr)) {
            return hr;
        }
    }

    if (!button_large_font_) {
        HRESULT hr = create_centered_text_format(
            dwrite_factory_.Get(), L"Segoe UI", DWRITE_FONT_WEIGHT_BOLD, 20.0f, &button_large_font_
        );
        if (FAILED(hr)) {
            return hr;
        }
    }

    if (!button_small_font_) {
        HRESULT hr = create_centered_text_format(
            dwrite_factory_.Get(), L"Segoe UI", DWRITE_FONT_WEIGHT_SEMI_BOLD, 14.0f, &button_small_font_
        );
        if (FAILED(hr)) {
            return hr;
        }
    }

    return S_OK;
}

HRESULT CounterView::ensure_device_resources() {
    if (render_target_) {
        return S_OK;
    }

    RECT rc{};
    GetClientRect(hwnd_, &rc);
    const D2D1_SIZE_U size = D2D1::SizeU(
        static_cast<UINT32>(std::max<LONG>(1, rc.right - rc.left)),
        static_cast<UINT32>(std::max<LONG>(1, rc.bottom - rc.top))
    );

    HRESULT hr = d2d_factory_->CreateHwndRenderTarget(
        D2D1::RenderTargetProperties(),
        D2D1::HwndRenderTargetProperties(hwnd_, size),
        &render_target_
    );
    if (FAILED(hr)) {
        return hr;
    }

    const float dpi = static_cast<float>(GetDpiForWindow(hwnd_));
    render_target_->SetDpi(dpi, dpi);
    render_target_->SetAntialiasMode(D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);
    render_target_->SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE_CLEARTYPE);

    hr = render_target_->CreateSolidColorBrush(
        ui::color_from_rgb(ui::colors::kTextPrimary),
        &brush_
    );
    if (FAILED(hr)) {
        discard_device_resources();
        return hr;
    }

    const D2D1_SIZE_F dip_size = render_target_->GetSize();
    update_layout(dip_size.width, dip_size.height);
    return S_OK;
}

void CounterView::discard_device_resources() {
    brush_.Reset();
    render_target_.Reset();
}

void CounterView::update_layout(float width, float height) {
    const float total_content_height =
        ui::Header::kTotalHeight +
        kSectionGap +
        ui::CounterDisplay::kHeight +
        kSectionGap +
        ui::Button::kHeight;

    float y = std::max(16.0f, (height - total_content_height) * 0.5f);

    // Header
    header_bounds_ = D2D1::RectF(16.0f, y, width - 16.0f, y + ui::Header::kTotalHeight);
    y += ui::Header::kTotalHeight + kSectionGap;

    // CounterDisplay card
    const float card_width = ui::CounterDisplay::kMinWidth;
    const float card_left = (width - card_width) * 0.5f;
    display_bounds_ = D2D1::RectF(
        card_left,
        y,
        card_left + card_width,
        y + ui::CounterDisplay::kHeight
    );
    y += ui::CounterDisplay::kHeight + kSectionGap;

    // Button row
    float row_width = 0.0f;
    for (std::size_t i = 0; i < buttons_.size(); ++i) {
        row_width += buttons_[i].preferred_width();
        if (i + 1 < buttons_.size()) {
            row_width += kButtonGap;
        }
    }

    float x = (width - row_width) * 0.5f;
    for (auto& btn : buttons_) {
        const float btn_width = btn.preferred_width();
        btn.set_bounds(D2D1::RectF(x, y, x + btn_width, y + ui::Button::kHeight));
        x += btn_width + kButtonGap;
    }
}

void CounterView::on_paint() {
    PAINTSTRUCT ps{};
    BeginPaint(hwnd_, &ps);

    if (SUCCEEDED(ensure_device_resources())) {
        const D2D1_SIZE_F dip_size = render_target_->GetSize();
        update_layout(dip_size.width, dip_size.height);

        render_target_->BeginDraw();
        render_target_->Clear(ui::color_from_rgb(ui::colors::kBackground));

        const ui::PaintContext ctx{
            render_target_.Get(),
            brush_.Get(),
            title_font_.Get(),
            subtitle_font_.Get(),
            counter_font_.Get(),
            button_large_font_.Get(),
            button_small_font_.Get(),
        };

        const ui::Header header(L"Hello, World!", L"Windows Native Counter Sample");
        header.paint(ctx, header_bounds_);

        const ui::CounterDisplay display(service_.current_count());
        display.paint(ctx, display_bounds_);

        for (std::size_t i = 0; i < buttons_.size(); ++i) {
            const ui::ButtonState state{
                hovered_button_.has_value() && *hovered_button_ == i,
                pressed_button_.has_value() && *pressed_button_ == i,
            };
            buttons_[i].paint(ctx, state);
        }

        const HRESULT hr = render_target_->EndDraw();
        if (hr == D2DERR_RECREATE_TARGET) {
            discard_device_resources();
            invalidate();
        }
    }

    EndPaint(hwnd_, &ps);
}

D2D1_POINT_2F CounterView::client_px_to_dip(int x, int y) const {
    const float dpi = static_cast<float>(GetDpiForWindow(hwnd_));
    return D2D1::Point2F(
        static_cast<float>(x) * 96.0f / dpi,
        static_cast<float>(y) * 96.0f / dpi
    );
}

std::optional<std::size_t> CounterView::hit_test_button(float dip_x, float dip_y) const {
    for (std::size_t i = 0; i < buttons_.size(); ++i) {
        if (buttons_[i].hit_test(dip_x, dip_y)) {
            return i;
        }
    }
    return std::nullopt;
}

void CounterView::on_mouse_move(int x, int y) {
    if (!tracking_mouse_) {
        TRACKMOUSEEVENT tme{};
        tme.cbSize = sizeof(tme);
        tme.dwFlags = TME_LEAVE;
        tme.hwndTrack = hwnd_;
        TrackMouseEvent(&tme);
        tracking_mouse_ = true;
    }

    const auto pt = client_px_to_dip(x, y);
    const auto hit = hit_test_button(pt.x, pt.y);
    if (hit != hovered_button_) {
        hovered_button_ = hit;
        invalidate();
    }
}

void CounterView::on_mouse_leave() {
    tracking_mouse_ = false;
    if (hovered_button_.has_value()) {
        hovered_button_.reset();
        invalidate();
    }
}

void CounterView::on_left_button_down(int x, int y) {
    const auto pt = client_px_to_dip(x, y);
    const auto hit = hit_test_button(pt.x, pt.y);
    if (hit.has_value()) {
        pressed_button_ = hit;
        SetCapture(hwnd_);
        invalidate();
    }
}

void CounterView::on_left_button_up(int x, int y) {
    if (!pressed_button_.has_value()) {
        return;
    }

    const std::size_t pressed_index = *pressed_button_;
    pressed_button_.reset();
    if (GetCapture() == hwnd_) {
        ReleaseCapture();
    }

    const auto pt = client_px_to_dip(x, y);
    const auto hit = hit_test_button(pt.x, pt.y);
    hovered_button_ = hit;

    if (hit.has_value() && *hit == pressed_index) {
        buttons_[pressed_index].trigger_click();
    } else {
        invalidate();
    }
}

void CounterView::on_key_down(WPARAM vk) {
    switch (vk) {
    case VK_OEM_PLUS:
    case VK_ADD:
        on_increment();
        break;
    case VK_OEM_MINUS:
    case VK_SUBTRACT:
        on_decrement();
        break;
    case 'R':
    case '0':
        on_reset();
        break;
    default:
        break;
    }
}

} // namespace counter
