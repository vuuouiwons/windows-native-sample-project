#pragma once

#include "counter/service.hpp"
#include "ui/button.hpp"
#include "ui/theme.hpp"

#include <windows.h>
#include <d2d1.h>
#include <dwrite.h>
#include <wrl/client.h>

#include <optional>
#include <string>
#include <vector>

namespace counter {

/// Stateful Win32 + Direct2D view for the counter domain.
///
/// Composes stateless UI components from `ui::*`, handles Win32 window messages
/// (mouse hover/click, keyboard shortcuts, resize, DPI changes), and delegates
/// all business logic to CounterService.
class CounterView {
public:
    explicit CounterView(CounterService service);
    ~CounterView();

    CounterView(const CounterView&) = delete;
    CounterView& operator=(const CounterView&) = delete;

    /// Creates and shows the native Win32 window centered on screen.
    bool create_window(HINSTANCE instance, int show_cmd);

private:
    static LRESULT CALLBACK window_proc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam);
    LRESULT handle_message(UINT msg, WPARAM wparam, LPARAM lparam);

    // Domain actions (mirroring GPUI's on_increment / on_decrement / on_reset)
    void on_increment();
    void on_decrement();
    void on_reset();
    void invalidate() const;

    // Direct2D / DirectWrite lifecycle
    HRESULT ensure_device_independent_resources();
    HRESULT ensure_device_resources();
    void discard_device_resources();
    void update_layout(float width, float height);
    void on_paint();

    // Input helpers
    D2D1_POINT_2F client_px_to_dip(int x, int y) const;
    std::optional<std::size_t> hit_test_button(float dip_x, float dip_y) const;
    void on_mouse_move(int x, int y);
    void on_mouse_leave();
    void on_left_button_down(int x, int y);
    void on_left_button_up(int x, int y);
    void on_key_down(WPARAM vk);

    CounterService service_;
    HWND hwnd_ = nullptr;
    bool tracking_mouse_ = false;

    std::vector<ui::Button> buttons_;
    std::optional<std::size_t> hovered_button_;
    std::optional<std::size_t> pressed_button_;

    D2D1_RECT_F header_bounds_{};
    D2D1_RECT_F display_bounds_{};

    Microsoft::WRL::ComPtr<ID2D1Factory> d2d_factory_;
    Microsoft::WRL::ComPtr<IDWriteFactory> dwrite_factory_;
    Microsoft::WRL::ComPtr<ID2D1HwndRenderTarget> render_target_;
    Microsoft::WRL::ComPtr<ID2D1SolidColorBrush> brush_;

    Microsoft::WRL::ComPtr<IDWriteTextFormat> title_font_;
    Microsoft::WRL::ComPtr<IDWriteTextFormat> subtitle_font_;
    Microsoft::WRL::ComPtr<IDWriteTextFormat> counter_font_;
    Microsoft::WRL::ComPtr<IDWriteTextFormat> button_large_font_;
    Microsoft::WRL::ComPtr<IDWriteTextFormat> button_small_font_;
};

} // namespace counter
