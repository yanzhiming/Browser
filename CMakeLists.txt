cmake_minimum_required(VERSION 3.24)

project(JumbotronBrowser
    VERSION 0.0.1
    DESCRIPTION "GNOME-native minimal Chromium browser"
    LANGUAGES CXX)

# ---- 全局约定 ------------------------------------------------------------
# C++ 标准以所选 CEF 版本及目标发行版工具链兼容性为准（方案 15.1），当前定 C++20。
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

# 禁止将架构写死：打印目标信息作为构建日志基线（方案 5.3）
message(STATUS "Target system: ${CMAKE_SYSTEM_NAME}")
message(STATUS "Target processor: ${CMAKE_SYSTEM_PROCESSOR}")

if(CMAKE_SYSTEM_PROCESSOR MATCHES "(x86)|(X86)|(amd64)|(AMD64)")
    set(JUMBOTRON_ARCH x86_64)
elseif(CMAKE_SYSTEM_PROCESSOR MATCHES "(aarch64)|(AARCH64)|(arm64)")
    set(JUMBOTRON_ARCH aarch64)
else()
    set(JUMBOTRON_ARCH unknown)
    message(WARNING "Unknown target processor '${CMAKE_SYSTEM_PROCESSOR}'; "
                    "architecture-specific targets stay disabled.")
endif()
message(STATUS "Jumbotron Browser architecture: ${JUMBOTRON_ARCH}")

# 不得默认启用仅适用于某类 CPU 的指令集（如 AVX2）
option(JUMBOTRON_ENABLE_NATIVE_OPT "Enable -march=native (developer machines only, NEVER for release)" OFF)

# ---- 选项（方案 10.2）----------------------------------------------------
option(JUMBOTRON_ENABLE_TESTS     "Build unit tests"              ON)
option(JUMBOTRON_ENABLE_UI        "Build GTK4 UI (auto-skipped if deps missing)" ON)
option(JUMBOTRON_ENABLE_CEF       "Build CEF engine (requires JUMBOTRON_CEF_ROOT or fetched dist)" OFF)
option(JUMBOTRON_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" OFF)

# CEF 根目录：由依赖清单/获取流程提供，不写死在源码里（方案 5.4 / 10.1）
set(JUMBOTRON_CEF_ROOT "" CACHE PATH "Path to CEF binary distribution root")

# ---- 编译警告 ------------------------------------------------------------
add_library(jumbotron-browser_warnings INTERFACE)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(jumbotron-browser_warnings INTERFACE
        -Wall -Wextra -Wpedantic -Wshadow -Wnon-virtual-dtor)
    if(JUMBOTRON_ENABLE_NATIVE_OPT)
        target_compile_options(jumbotron-browser_warnings INTERFACE -march=native)
    endif()
elseif(MSVC)
    target_compile_options(jumbotron-browser_warnings INTERFACE /W4)
endif()
if(JUMBOTRON_WARNINGS_AS_ERRORS)
    target_compile_options(jumbotron-browser_warnings INTERFACE
        $<$<CXX_COMPILER_ID:GNU,Clang>:-Werror> $<$<CXX_COMPILER_ID:MSVC>:/WX>)
endif()

# ---- 模块 ----------------------------------------------------------------
add_subdirectory(src)

if(JUMBOTRON_ENABLE_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

# ---- 构建摘要 ------------------------------------------------------------
message(STATUS "Jumbotron Browser configure summary:")
message(STATUS "  JUMBOTRON_ENABLE_TESTS : ${JUMBOTRON_ENABLE_TESTS}")
message(STATUS "  JUMBOTRON_UI_TARGETS   : ${JUMBOTRON_UI_TARGETS}")
message(STATUS "  JUMBOTRON_ENABLE_CEF   : ${JUMBOTRON_ENABLE_CEF} (root: ${JUMBOTRON_CEF_ROOT})")
message(STATUS "  JUMBOTRON_ENABLE_NATIVE_OPT: ${JUMBOTRON_ENABLE_NATIVE_OPT}")
