#include "counter/service.hpp"
#include "counter/view.hpp"

#include <windows.h>

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE /*prev_instance*/, PWSTR /*cmd_line*/, int show_cmd) {
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);

    counter::CounterService service;
    counter::CounterView view(std::move(service));

    if (!view.create_window(instance, show_cmd)) {
        MessageBoxW(
            nullptr,
            L"Failed to create the application window.",
            L"Windows Native Counter",
            MB_OK | MB_ICONERROR
        );
        return 1;
    }

    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    return static_cast<int>(msg.wParam);
}
