cmake_minimum_required(VERSION 3.20)
project(windows_native_sample LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Statically link the MSVC runtime in Release so the .exe is standalone
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:DebugDLL>")

# Domain layer (GUI-independent, testable without a window)
add_library(counter_domain STATIC
    src/counter/repository.cpp
    src/counter/service.cpp
)
target_include_directories(counter_domain
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/src
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src/counter/internal
)
target_compile_definitions(counter_domain PUBLIC UNICODE _UNICODE NOMINMAX WIN32_LEAN_AND_MEAN)
if(MSVC)
    target_compile_options(counter_domain PRIVATE /W4 /WX /permissive- /utf-8)
endif()

# Native Windows GUI executable (Win32 + Direct2D + DirectWrite + DWM)
add_executable(windows-native-sample WIN32
    src/main.cpp
    src/counter/view.cpp
    src/ui/button.cpp
    src/ui/counter_display.cpp
    src/ui/header.cpp
    resources/app.manifest
)
target_link_libraries(windows-native-sample PRIVATE
    counter_domain
    d2d1
    dwrite
    dwmapi
    user32
    gdi32
)
if(MSVC)
    target_compile_options(windows-native-sample PRIVATE /W4 /WX /permissive- /utf-8)
endif()

# Unit tests (CTest)
enable_testing()
add_executable(counter_service_test
    tests/counter_service_test.cpp
)
target_link_libraries(counter_service_test PRIVATE counter_domain)
target_include_directories(counter_service_test PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src/counter/internal
)
if(MSVC)
    target_compile_options(counter_service_test PRIVATE /W4 /WX /permissive- /utf-8)
endif()

add_test(NAME counter_service_test COMMAND counter_service_test)
