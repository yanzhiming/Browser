# Jumbotron Browser 源码模块
# 架构约束：common / engine 不依赖任何 GUI 库；只有 ui / app 依赖 GTK4 + libadwaita。

# ---- common：纯 C++ 工具（URL 解析、日志） ---------------------------------
add_library(jumbotron_common STATIC
    common/url-utils.cpp
    common/logging.cpp)
target_include_directories(jumbotron_common PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(jumbotron_common PRIVATE jumbotron-browser_warnings)

# ---- engine：适配层接口 + Stub 实现 ----------------------------------------
add_library(jumbotron_engine STATIC
    engine/stub/stub-engine.cpp)
target_include_directories(jumbotron_engine PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(jumbotron_engine
    PUBLIC jumbotron_common
    PRIVATE jumbotron-browser_warnings)

# CEF 引擎（ADR-0001 选型完成且提供 JUMBOTRON_CEF_ROOT 后启用）
if(JUMBOTRON_ENABLE_CEF)
    if(NOT EXISTS "${JUMBOTRON_CEF_ROOT}/CMakeLists.txt")
        message(FATAL_ERROR
            "JUMBOTRON_ENABLE_CEF=ON but JUMBOTRON_CEF_ROOT does not look like a CEF distribution: "
            "${JUMBOTRON_CEF_ROOT}. Run scripts/fetch-cef.py first.")
    endif()
    message(STATUS "CEF engine enabled from: ${JUMBOTRON_CEF_ROOT}")
    # 具体接入将在 ADR-0001 定案后实现（add_subdirectory(engine/cef)）
endif()

# ---- ui + app：GTK4 + libadwaita（依赖缺失时自动跳过，不阻塞核心构建） ------
set(JUMBOTRON_UI_TARGETS "off")
if(JUMBOTRON_ENABLE_UI)
    find_package(PkgConfig QUIET)
    if(PkgConfig_FOUND)
        pkg_check_modules(GTK4 QUIET IMPORTED_TARGET gtk4>=4.10)
        pkg_check_modules(ADWAITA QUIET IMPORTED_TARGET libadwaita-1>=1.4)
    endif()

    if(GTK4_FOUND AND ADWAITA_FOUND)
        message(STATUS "GTK4 ${GTK4_VERSION} + libadwaita ${ADWAITA_VERSION} found; building UI")

        add_library(jumbotron_ui STATIC
            ui/main-window.cpp)
        target_include_directories(jumbotron_ui PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
        target_link_libraries(jumbotron_ui
            PUBLIC jumbotron_engine PkgConfig::GTK4 PkgConfig::ADWAITA
            PRIVATE jumbotron-browser_warnings)

        add_executable(jumbotron-browser app/main.cpp)
        target_link_libraries(jumbotron-browser PRIVATE jumbotron_ui jumbotron-browser_warnings)

        set(JUMBOTRON_UI_TARGETS "gtk4+adwaita")
    else()
        message(WARNING
            "GTK4 >= 4.10 and libadwaita >= 1.4 not found; UI and app targets are SKIPPED. "
            "Core and tests still build. Install e.g. 'dnf install gtk4-devel libadwaita-devel' "
            "or 'apt install libgtk-4-dev libadwaita-1-dev' to build the UI.")
    endif()
endif()
