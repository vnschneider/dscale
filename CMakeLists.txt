cmake_minimum_required(VERSION 3.22)

project(dscale
    VERSION 0.1.0
    DESCRIPTION "Native Deepin X11 Per-Monitor Display Scale Manager"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

option(DSCALE_BUILD_UI "Build native DTK6 desktop GUI and system tray targets" ON)
option(DSCALE_BUILD_DOCK "Build the optional Deepin 25 dde-shell dock applet" OFF)
option(DSCALE_BUILD_CONTROL_CENTER "Build the optional Deepin 25 Control Center page" OFF)

include(GNUInstallDirs)
include(CTest)
if(DSCALE_BUILD_CONTROL_CENTER AND NOT DSCALE_BUILD_UI)
    message(FATAL_ERROR "The Control Center page requires the DScale desktop application")
endif()
if(DSCALE_BUILD_DOCK AND NOT DSCALE_BUILD_UI)
    message(FATAL_ERROR "The dock applet requires the DScale desktop application")
endif()

if(DSCALE_BUILD_UI)
    find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets Network DBus Svg LinguistTools Test)
    find_package(Dtk6 REQUIRED COMPONENTS Core Gui Widget)
else()
    find_package(Qt6 REQUIRED COMPONENTS Core Network DBus Test)
endif()

find_package(PkgConfig REQUIRED)
pkg_check_modules(X11_DEPS REQUIRED IMPORTED_TARGET x11 xrandr xrender)

add_compile_options(-Wall -Wextra -Wpedantic)

# 1. Core + XRandR backend library (headless-capable for watchdog, CLI, and unit tests)
add_library(dscale_core STATIC
    src/core/Types.h
    src/core/Types.cpp
    src/core/EdidParser.h
    src/core/EdidParser.cpp
    src/core/MonitorManager.h
    src/core/MonitorManager.cpp
    src/core/LayoutManager.h
    src/core/LayoutManager.cpp
    src/core/EventWatcher.h
    src/core/EventWatcher.cpp
    src/core/RollbackManager.h
    src/core/RollbackManager.cpp
    src/core/ConfigManager.h
    src/core/ConfigManager.cpp
    src/core/ProfileManager.h
    src/core/ProfileManager.cpp
    src/core/SingleInstanceIpc.h
    src/core/SingleInstanceIpc.cpp
    src/backend/DisplayBackend.h
    src/backend/XRandRBackend.h
    src/backend/XRandRBackend.cpp
    src/backend/MockDisplayBackend.h
    src/backend/MockDisplayBackend.cpp
    src/cli/CliRunner.h
    src/cli/CliRunner.cpp
)

target_include_directories(dscale_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(dscale_core PUBLIC
    Qt6::Core
    Qt6::Network
    Qt6::DBus
    PkgConfig::X11_DEPS
)

# 2. Standalone non-GUI transactional watchdog executable
add_executable(dscale-watchdog
    src/watchdog/main.cpp
)
target_link_libraries(dscale-watchdog PRIVATE dscale_core)

install(TARGETS dscale-watchdog
    RUNTIME DESTINATION ${CMAKE_INSTALL_LIBEXECDIR}/dscale
)

if(DSCALE_BUILD_UI)
    # 3. DTK6 UI & System Tray library
    add_library(dscale_ui STATIC
        src/ui/MonitorCanvasWidget.h
        src/ui/MonitorCanvasWidget.cpp
        src/ui/ConfirmScaleDialog.h
        src/ui/ConfirmScaleDialog.cpp
        src/ui/SettingsDialog.h
        src/ui/SettingsDialog.cpp
        src/ui/ProfilesDialog.h
        src/ui/ProfilesDialog.cpp
        src/ui/MainWindow.h
        src/ui/MainWindow.cpp
        src/ui/UpdateNotice.cpp
        src/ui/InstalledUpdate.cpp
        src/ui/DdcBrightnessWidget.h
        src/ui/DdcBrightnessWidget.cpp
        src/ui/GlobalShortcut.cpp
        src/tray/TrayManager.h
        src/tray/TrayManager.cpp
        resources/dscale.qrc
    )

    target_include_directories(dscale_ui PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/src
    )

    pkg_check_modules(XCB REQUIRED IMPORTED_TARGET xcb)
    target_link_libraries(dscale_ui PUBLIC
        PkgConfig::XCB
        dscale_core
        Dtk6::Widget
        Dtk6::Gui
        Dtk6::Core
        Qt6::Widgets
        Qt6::Gui
        Qt6::Svg
    )

    # 4. Translations (.ts -> .qm)
    qt6_add_translation(DSCALE_QM_FILES
        translations/dscale_en_US.ts
        translations/dscale_zh_CN.ts
        translations/dscale_pt_BR.ts
    )
    add_custom_target(dscale_translations ALL DEPENDS ${DSCALE_QM_FILES})

    # 5. Build-time multi-size PNG icon generator
    add_executable(dscale-icon-gen
        src/tools/icon_gen.cpp
    )
    target_link_libraries(dscale-icon-gen PRIVATE Qt6::Core Qt6::Gui Qt6::Svg)

    set(GENERATED_HICOLOR_DIR "${CMAKE_CURRENT_BINARY_DIR}/generated-icons/hicolor")
    set(GENERATED_ICON_STAMP "${GENERATED_HICOLOR_DIR}/512x512/apps/io.github.vnschneider.dscale.png")

    add_custom_command(
        OUTPUT "${GENERATED_ICON_STAMP}"
        COMMAND $<TARGET_FILE:dscale-icon-gen>
                "${CMAKE_CURRENT_SOURCE_DIR}/resources/icons/io.github.vnschneider.dscale.svg"
                "${GENERATED_HICOLOR_DIR}"
        DEPENDS dscale-icon-gen "${CMAKE_CURRENT_SOURCE_DIR}/resources/icons/io.github.vnschneider.dscale.svg"
        COMMENT "Generating multi-resolution PNG icons (16..512px) for hicolor theme"
        VERBATIM
    )
    add_custom_target(dscale_icons ALL DEPENDS "${GENERATED_ICON_STAMP}")

    # 6. Main DScale desktop + CLI executable
    add_executable(dscale
        src/main.cpp
    )
    target_compile_definitions(dscale PRIVATE DSCALE_VERSION="${PROJECT_VERSION}")
    target_link_libraries(dscale PRIVATE dscale_ui)
    add_dependencies(dscale dscale_translations dscale_icons dscale-watchdog)

    # 7. Installation rules (FHS / Debian / Freedesktop compliant)
    if(DSCALE_BUILD_DOCK)
        add_subdirectory(src/dock)
    endif()
    if(DSCALE_BUILD_CONTROL_CENTER)
        add_subdirectory(src/control-center)
    endif()
    install(TARGETS dscale
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    )

    install(FILES ${DSCALE_QM_FILES}
        DESTINATION ${CMAKE_INSTALL_DATADIR}/dscale/translations
    )

    install(FILES packaging/io.github.vnschneider.dscale.desktop
        DESTINATION ${CMAKE_INSTALL_DATADIR}/applications
    )

    install(FILES packaging/io.github.vnschneider.dscale.metainfo.xml
        DESTINATION ${CMAKE_INSTALL_DATADIR}/metainfo
    )

    install(FILES resources/icons/io.github.vnschneider.dscale.svg
        DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps
    )

    install(FILES
        resources/icons/dscale-tray-dark.svg
        resources/icons/dscale-tray-light.svg
        DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/status
    )

    install(DIRECTORY "${GENERATED_HICOLOR_DIR}/"
        DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor
    )
endif()

# 8. Automated CTest suite
if(BUILD_TESTING)
    add_executable(test_math_edid tests/test_math_edid.cpp)
    target_link_libraries(test_math_edid PRIVATE dscale_core Qt6::Test)
    add_test(NAME test_math_edid COMMAND test_math_edid)

    add_executable(test_layout_planner tests/test_layout_planner.cpp)
    target_link_libraries(test_layout_planner PRIVATE dscale_core Qt6::Test)
    add_test(NAME test_layout_planner COMMAND test_layout_planner)

    add_executable(test_rollback_transaction tests/test_rollback_transaction.cpp)
    target_link_libraries(test_rollback_transaction PRIVATE dscale_core Qt6::Test)
    add_test(NAME test_rollback_transaction COMMAND test_rollback_transaction)
    set_tests_properties(test_rollback_transaction PROPERTIES
        ENVIRONMENT "DSCALE_WATCHDOG_BIN=$<TARGET_FILE:dscale-watchdog>"
    )

    add_executable(test_profiles_config tests/test_profiles_config.cpp)
    target_link_libraries(test_profiles_config PRIVATE dscale_core Qt6::Test)
    add_test(NAME test_profiles_config COMMAND test_profiles_config)

    if(DSCALE_BUILD_UI)
        add_executable(test_ui_desktop tests/test_ui_desktop.cpp)
        target_link_libraries(test_ui_desktop PRIVATE dscale_ui Qt6::Test)
        add_test(NAME test_ui_desktop COMMAND test_ui_desktop)
        find_program(XVFB_RUN xvfb-run)
        find_program(XDOTOOL xdotool)
        if(XVFB_RUN AND XDOTOOL)
            add_test(NAME test_global_shortcut COMMAND ${XVFB_RUN} -a
                $<TARGET_FILE:test_ui_desktop> testGlobalShortcutRegistration testGlobalShortcutRaisesHiddenWindow)
            set_tests_properties(test_global_shortcut PROPERTIES
                ENVIRONMENT "QT_QPA_PLATFORM=xcb;DSCALE_SHORTCUT_TEST_XVFB=1")
        endif()
        set_tests_properties(test_ui_desktop PROPERTIES
            ENVIRONMENT "QT_QPA_PLATFORM=offscreen:size=1920x1200;DSCALE_WATCHDOG_BIN=$<TARGET_FILE:dscale-watchdog>"
        )
    endif()
endif()
