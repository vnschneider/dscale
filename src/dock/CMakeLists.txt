find_path(DDE_SHELL_INCLUDE_DIR applet.h PATH_SUFFIXES dde-shell REQUIRED)
find_library(DDE_SHELL_LIBRARY dde-shell REQUIRED)

set(applet_id "io.github.vnschneider.dscale.dock")
add_library(dscale-dock MODULE DockApplet.cpp)
set_target_properties(dscale-dock PROPERTIES PREFIX "" OUTPUT_NAME "${applet_id}")
set_property(TARGET dscale-dock APPEND PROPERTY AUTOMOC_MACRO_NAMES D_APPLET_CLASS)
target_include_directories(dscale-dock PRIVATE "${DDE_SHELL_INCLUDE_DIR}")
target_link_libraries(dscale-dock PRIVATE Qt6::Core Dtk6::Core "${DDE_SHELL_LIBRARY}")
install(TARGETS dscale-dock LIBRARY DESTINATION "${CMAKE_INSTALL_LIBDIR}/dde-shell")
install(DIRECTORY package/ DESTINATION "${CMAKE_INSTALL_DATADIR}/dde-shell/${applet_id}")

if(BUILD_TESTING)
    find_program(DOCK_XVFB_RUN xvfb-run)
    if(DOCK_XVFB_RUN)
        add_executable(test_dock_activation ../../tests/test_dock_activation.cpp)
        target_include_directories(test_dock_activation PRIVATE "${DDE_SHELL_INCLUDE_DIR}")
        target_link_libraries(test_dock_activation PRIVATE dscale_ui Qt6::Test "${DDE_SHELL_LIBRARY}")
        add_dependencies(test_dock_activation dscale-dock dscale)
        add_test(NAME test_dock_activation COMMAND ${DOCK_XVFB_RUN} -a
            ${CMAKE_COMMAND} -E env "PATH=$<TARGET_FILE_DIR:dscale>:$ENV{PATH}"
            "DSCALE_TEST_DOCK=$<TARGET_FILE:dscale-dock>" "QT_QPA_PLATFORM=xcb"
            $<TARGET_FILE:test_dock_activation>)
    endif()
endif()
