# Windows Native Counter Sample (C++20 + Win32 / Direct2D / DirectWrite)

A minimal Windows native desktop "Hello, World!" counter app built with **C++20**, **Win32**, **Direct2D**, **DirectWrite**, and **DWM**—with **zero third-party dependencies**—ported directly from `gpui-sample-project`.

It preserves the exact same **View + Component** UI architecture backed by a decoupled **Service → Repository** domain layer, as well as the Catppuccin Mocha dark theme, rounded UI controls, hover/active states, and per-monitor DPI awareness.

---

## Quick Start

Requires **Visual Studio 2022 Build Tools** (or Visual Studio 2022) with the MSVC C++ toolchain and Windows 10/11 SDK.

Use the included [`dev.ps1`](dev.ps1) helper script from any PowerShell terminal:

| Task | Command | GPUI / Rust equivalent |
| :--- | :--- | :--- |
| Build the project | `.\dev.ps1 build` | `cargo build` |
| Build & run the app | `.\dev.ps1 run` | `cargo run` |
| Run unit tests | `.\dev.ps1 test` | `cargo test` |
| Build Release binary | `.\dev.ps1 build -Config Release` | `cargo build --release` |
| Clean build directory | `.\dev.ps1 clean` | `cargo clean` |

Keyboard shortcuts when the window is focused:
- `+` / `=` — Increment
- `-` — Decrement
- `R` / `0` — Reset

---

## Project Layout & Architecture

```text
windows-native-sample/
├── CMakeLists.txt                       # Build & test configuration (CMake + CTest)
├── dev.ps1                              # One-command build / run / test helper script
├── resources/
│   └── app.manifest                     # Per-Monitor V2 DPI awareness manifest
├── src/
│   ├── main.cpp                         # wWinMain entry point, DPI init, Win32 message loop
│   ├── ui/                              # Reusable stateless Direct2D UI components
│   │   ├── theme.hpp                    # Catppuccin Mocha palette & PaintContext
│   │   ├── button.hpp / .cpp            # Button + ButtonVariant (hit-test, hover/active, callback)
│   │   ├── counter_display.hpp / .cpp   # CounterDisplay rounded card for the count
│   │   └── header.hpp / .cpp            # Header (title + subtitle)
│   └── counter/                         # Counter domain
│       ├── internal/
│       │   └── repository.hpp           # Domain-private CounterRepository interface & impl
│       ├── repository.cpp               # InMemoryCounterRepository implementation
│       ├── service.hpp / .cpp           # Business logic (increment, decrement, reset)
│       └── view.hpp / .cpp              # Stateful Win32 + Direct2D View
└── tests/
    └── counter_service_test.cpp         # Headless unit tests for CounterService (CTest)
```

### Layer Responsibilities

```text
Win32 Input ──► CounterView (Win32 / Direct2D) ──► CounterService (business logic) ──► CounterRepository (data access)
```

1. **View (`src/counter/view.hpp`, `src/counter/view.cpp`)** — Stateful native Win32 window rendered with GPU-accelerated Direct2D + DirectWrite. Composes `ui::Header`, `ui::CounterDisplay`, and `ui::Button`, handles mouse hover/capture/clicks, DPI changes, and dark titlebar styling (`DWMWA_USE_IMMERSIVE_DARK_MODE`), and delegates actions to `CounterService`. Calls `InvalidateRect` on state changes (the Win32 equivalent of GPUI's `cx.notify()`).
2. **Service (`src/counter/service.hpp`, `src/counter/service.cpp`)** — Owns all business logic (`current_count`, `increment`, `decrement`, `reset`) and talks to its repository via `std::unique_ptr<CounterRepository>`.
3. **Repository (`src/counter/internal/repository.hpp`, `src/counter/repository.cpp`)** — Abstract `CounterRepository` interface and `InMemoryCounterRepository` implementation.

### Enforcing the Cross-Domain Rule at Build Time

> **Rule:** Services across domains only call each other through `service`, never through another domain's `repository`.

In `CMakeLists.txt`, `src/counter/internal/` is added as a **`PRIVATE`** include directory on `counter_domain`, and `service.hpp` only forward-declares `class CounterRepository;`. As a result, the GUI target and any future domain libraries (such as `audit`) cannot include `repository.hpp` and are forced to go through `counter::CounterService`.

---

## GPUI (Rust) → Windows Native (C++20) Mapping

| Concept | `gpui-sample-project` (Rust / GPUI) | `windows-native-sample` (C++20 / Win32 + Direct2D) |
| :--- | :--- | :--- |
| App entry & event loop | `gpui_platform::application().run(...)` | `wWinMain` + `GetMessageW` / `DispatchMessageW` |
| GPU 2D rendering | GPUI (`div()`, `rgb()`, `rounded_xl()`) | Direct2D (`ID2D1HwndRenderTarget`, `FillRoundedRectangle`) |
| Text rendering | GPUI text layout | DirectWrite (`IDWriteFactory`, `IDWriteTextFormat`) |
| Native dark titlebar | GPUI window chrome | DWM (`DwmSetWindowAttribute` + `DWMWA_USE_IMMERSIVE_DARK_MODE`) |
| Re-render trigger | `cx.notify()` | `InvalidateRect(hwnd_, nullptr, FALSE)` |
| Repository abstraction | `Box<dyn CounterRepository>` | `std::unique_ptr<CounterRepository>` |
| Domain encapsulation | `mod repository;` (private) | `src/counter/internal/` (`PRIVATE` CMake include) |
| Unit tests | `#[cfg(test)] mod tests` (`cargo test`) | `tests/counter_service_test.cpp` (`ctest`) |
