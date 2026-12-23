cmake_minimum_required(VERSION 3.16)
project(SrvrUI LANGUAGES C)
if(WIN32)
    # MSVC C11 feature detection and independent runtime staging (CMP0112).
    cmake_minimum_required(VERSION 3.21)
endif()
include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

if(MSVC)
    # Source strings and glyph regression fixtures are UTF-8 on every host.
    add_compile_options(/utf-8)
endif()

# Portable controls. Battery, listing and file search still depend on OS services.
add_library(srvrui STATIC
    render/desk_render.c render/desk_font.c
    src/adaptive.c src/bitmap.c src/calendar.c src/carousel.c src/check.c src/choices.c
    src/collection.c src/collection_view.c src/color_panel.c src/dialog.c
    src/content.c src/desk_menu.c src/document.c src/edit.c src/file_picker.c src/flow.c src/flyout.c
    src/form.c src/gesture.c src/graphics.c src/grid.c src/image.c src/repeat.c
    src/layout.c src/list.c src/notice.c src/pages.c src/paint.c src/palette.c src/path.c
    src/picker_field.c src/popup.c src/prompt.c src/properties.c src/searchbar.c src/semantics.c src/slider.c src/table.c
    src/tabs.c src/terminal.c src/terminal_view.c src/text.c src/text_search.c
    src/shapes.c src/time_model.c src/toolbar.c src/ui.c src/vector.c src/viewport.c src/widgets.c)
target_include_directories(srvrui PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>)
target_compile_features(srvrui PUBLIC c_std_11)
if(CMAKE_C_COMPILER_ID MATCHES "Clang|GNU")
    target_compile_options(srvrui PRIVATE -Wall -Wextra -Werror)
endif()

option(SRVRUI_BUILD_SDL3 "Build the optional SDL3 adapter and interactive showcase" ON)
option(SRVRUI_SANITIZE "Enable AddressSanitizer and UndefinedBehaviorSanitizer" OFF)
if(SRVRUI_SANITIZE AND CMAKE_C_COMPILER_ID MATCHES "Clang|GNU")
    target_compile_options(srvrui PUBLIC -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(srvrui PUBLIC -fsanitize=address,undefined)
endif()
if(SRVRUI_BUILD_SDL3)
    find_package(SDL3 3.2 CONFIG REQUIRED)
    option(SRVRUI_NATIVE_DIALOG "Enable SDL native file selection" ON)
    option(SRVRUI_NATIVE_SPEECH "Enable optional Windows SAPI announcements" ON)
    option(SRVRUI_NATIVE_ACCESSIBILITY "Publish Windows MSAA focus descriptions" ON)
    add_library(srvrui_sdl3 STATIC adapters/sdl3/srvrui_sdl3.c adapters/sdl3/srvrui_sdl3_image.c
        adapters/sdl3/srvrui_sdl3_chrome.c adapters/sdl3/srvrui_sdl3_picker.c adapters/sdl3/srvrui_sdl3_access.c)
    if(NOT SRVRUI_NATIVE_DIALOG)
        target_compile_definitions(srvrui_sdl3 PRIVATE SRVRUI_NO_DIALOG)
    endif()
    if(NOT SRVRUI_NATIVE_SPEECH)
        target_compile_definitions(srvrui_sdl3 PRIVATE SRVRUI_NO_SPEECH)
    elseif(WIN32)
        target_link_libraries(srvrui_sdl3 PRIVATE ole32)
    endif()
    if(NOT SRVRUI_NATIVE_ACCESSIBILITY)
        target_compile_definitions(srvrui_sdl3 PRIVATE SRVRUI_NO_ACCESSIBILITY)
    elseif(WIN32)
        target_link_libraries(srvrui_sdl3 PRIVATE ole32 oleacc oleaut32 uuid)
    endif()
    target_include_directories(srvrui_sdl3 PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/adapters/sdl3>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}/srvrui>)
    target_link_libraries(srvrui_sdl3 PUBLIC srvrui SDL3::SDL3)
    if(UNIX)
        target_link_libraries(srvrui_sdl3 PRIVATE m)
    endif()
    if(CMAKE_C_COMPILER_ID MATCHES "Clang|GNU")
        target_compile_options(srvrui_sdl3 PRIVATE -Wall -Wextra -Werror)
    endif()
    set(showcase_sources examples/showcase.c examples/settings.c examples/workspace.c examples/collections.c
        examples/drawing.c examples/landscape.c)
    add_executable(showcase WIN32 ${showcase_sources})
    target_link_libraries(showcase PRIVATE srvrui_sdl3)
    if(WIN32 AND TARGET SDL3::SDL3-shared)
        # The executables share the runtime directory. Stage the DLL once,
        # including when only the adapter test is requested.
        add_custom_target(srvrui_sdl3_runtime
            COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:showcase>"
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "$<TARGET_FILE:SDL3::SDL3-shared>" "$<TARGET_FILE_DIR:showcase>"
            VERBATIM)
        add_dependencies(showcase srvrui_sdl3_runtime)
        install(FILES "$<TARGET_FILE:SDL3::SDL3-shared>" DESTINATION ${CMAKE_INSTALL_BINDIR})
    endif()
    if(APPLE)
        add_executable(SrvrUIShowcase MACOSX_BUNDLE ${showcase_sources})
        target_sources(SrvrUIShowcase PRIVATE assets/fonts/LICENSE-DejaVu.txt assets/licenses/LICENSE-SDL.txt)
        set_source_files_properties(assets/fonts/LICENSE-DejaVu.txt assets/licenses/LICENSE-SDL.txt
            PROPERTIES MACOSX_PACKAGE_LOCATION Resources/Licenses)
        target_link_libraries(SrvrUIShowcase PRIVATE srvrui_sdl3)
        set_target_properties(SrvrUIShowcase PROPERTIES
            MACOSX_BUNDLE_GUI_IDENTIFIER "dev.srvros.srvrui-showcase"
            MACOSX_BUNDLE_BUNDLE_NAME "SrvrUI Showcase"
            MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_SOURCE_DIR}/cmake/Info.plist.in")
        install(TARGETS SrvrUIShowcase BUNDLE DESTINATION .)
    endif()
endif()

install(TARGETS srvrui EXPORT SrvrUITargets ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR})
install(DIRECTORY include/srvros DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
    PATTERN desk_battery.h EXCLUDE PATTERN desk_listing.h EXCLUDE
    PATTERN desk_file_search.h EXCLUDE)
if(SRVRUI_BUILD_SDL3)
    install(TARGETS srvrui_sdl3 EXPORT SrvrUITargets ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR})
    install(FILES adapters/sdl3/srvrui_sdl3.h adapters/sdl3/srvrui_sdl3_image.h
        adapters/sdl3/srvrui_sdl3_chrome.h adapters/sdl3/srvrui_sdl3_picker.h adapters/sdl3/srvrui_sdl3_access.h
        DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/srvrui)
    install(TARGETS showcase RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
endif()
configure_package_config_file(cmake/SrvrUIConfig.cmake.in ${CMAKE_CURRENT_BINARY_DIR}/SrvrUIConfig.cmake
    INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/SrvrUI)
install(EXPORT SrvrUITargets NAMESPACE SrvrUI:: DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/SrvrUI)
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/SrvrUIConfig.cmake DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/SrvrUI)
install(FILES assets/fonts/LICENSE-DejaVu.txt DESTINATION ${CMAKE_INSTALL_DATADIR}/licenses/SrvrUI)
if(SRVRUI_BUILD_SDL3)
    install(FILES assets/licenses/LICENSE-SDL.txt DESTINATION ${CMAKE_INSTALL_DATADIR}/licenses/SrvrUI)
endif()

include(CTest)
if(BUILD_TESTING)
    if(MSVC)
        # /UNDEBUG conflicts with the generator's /DNDEBUG (warning D9025).
        add_compile_options("/FI${CMAKE_CURRENT_SOURCE_DIR}/tests/enable_assertions.h")
    elseif(CMAKE_C_COMPILER_ID MATCHES "Clang|GNU")
        add_compile_options(-UNDEBUG)
    endif()
    foreach(name IN ITEMS widgets widget_text widget_edit widget_ui widget_theme density layout choices
                          adaptive grid viewport form content semantics pages picker_field
                          commands command_ui flyout toolbar collection collection_ui gesture carousel repeat
                          graphics shapes vector)
        add_executable(test_${name} tests/test_${name}.c)
        target_link_libraries(test_${name} PRIVATE srvrui)
        add_test(NAME ${name} COMMAND test_${name})
    endforeach()
    if(SRVRUI_BUILD_SDL3)
        foreach(test IN ITEMS test_sdl3 test_sdl3_image test_sdl3_chrome test_sdl3_picker test_sdl3_access)
            add_executable(${test} tests/${test}.c)
            target_link_libraries(${test} PRIVATE srvrui_sdl3)
            if(TARGET srvrui_sdl3_runtime)
                add_dependencies(${test} srvrui_sdl3_runtime)
            endif()
            if(CMAKE_C_COMPILER_ID MATCHES "Clang|GNU")
                target_compile_options(${test} PRIVATE -Wall -Wextra -Werror)
            endif()
        endforeach()
        add_test(NAME sdl3_adapter COMMAND test_sdl3)
        add_test(NAME sdl3_image COMMAND test_sdl3_image)
        if(NOT SRVRUI_NATIVE_DIALOG)
            target_compile_definitions(test_sdl3_picker PRIVATE SRVRUI_NO_DIALOG)
        endif()
        if(NOT SRVRUI_NATIVE_SPEECH)
            target_compile_definitions(test_sdl3_access PRIVATE SRVRUI_NO_SPEECH)
        endif()
        if(NOT SRVRUI_NATIVE_ACCESSIBILITY)
            target_compile_definitions(test_sdl3_access PRIVATE SRVRUI_NO_ACCESSIBILITY)
        endif()
        add_test(NAME sdl3_chrome COMMAND test_sdl3_chrome)
        add_test(NAME sdl3_access COMMAND test_sdl3_access)
        add_test(NAME sdl3_picker COMMAND test_sdl3_picker)
        add_test(NAME showcase_smoke COMMAND showcase --smoke ${CMAKE_CURRENT_BINARY_DIR}/review)
        add_test(NAME showcase_density2 COMMAND showcase --density 2 --smoke ${CMAKE_CURRENT_BINARY_DIR}/review-2x)
        add_test(NAME settings_smoke COMMAND showcase --settings --smoke ${CMAKE_CURRENT_BINARY_DIR}/settings)
        add_test(NAME settings_density2 COMMAND showcase --settings --density 2 --smoke ${CMAKE_CURRENT_BINARY_DIR}/settings-2x)
        add_test(NAME pages_smoke COMMAND showcase --pages --smoke ${CMAKE_CURRENT_BINARY_DIR}/pages)
        add_test(NAME pages_density2 COMMAND showcase --pages --density 2 --smoke ${CMAKE_CURRENT_BINARY_DIR}/pages-2x)
        add_test(NAME collections_smoke COMMAND showcase --collections --smoke ${CMAKE_CURRENT_BINARY_DIR}/collections)
        add_test(NAME collections_density2 COMMAND showcase --collections --density 2 --smoke ${CMAKE_CURRENT_BINARY_DIR}/collections-2x)
        add_test(NAME drawing_smoke COMMAND showcase --drawing --smoke ${CMAKE_CURRENT_BINARY_DIR}/drawing)
        add_test(NAME drawing_density2 COMMAND showcase --drawing --density 2 --smoke ${CMAKE_CURRENT_BINARY_DIR}/drawing-2x)
        add_test(NAME titlebar_smoke COMMAND showcase --titlebar --smoke ${CMAKE_CURRENT_BINARY_DIR}/titlebar)
        set_tests_properties(sdl3_adapter sdl3_chrome sdl3_access titlebar_smoke showcase_smoke showcase_density2 settings_smoke settings_density2
            pages_smoke pages_density2 collections_smoke collections_density2 drawing_smoke drawing_density2
            PROPERTIES ENVIRONMENT "SDL_VIDEO_DRIVER=dummy")
    endif()
    find_package(Python3 COMPONENTS Interpreter REQUIRED)
    if(MSVC)
        get_filename_component(msvc_bin "${CMAKE_LINKER}" DIRECTORY)
        find_program(SRVRUI_DUMPBIN dumpbin HINTS "${msvc_bin}" REQUIRED)
        set(symbol_tool --dumpbin "${SRVRUI_DUMPBIN}")
    else()
        set(symbol_tool --nm "${CMAKE_NM}")
    endif()
    add_test(NAME widget_boundary COMMAND ${Python3_EXECUTABLE}
        ${CMAKE_CURRENT_SOURCE_DIR}/tests/check_widget_boundary.py $<TARGET_FILE:srvrui> ${symbol_tool})
    # In a matched OS checkout, catch drift in the shared contract snapshots.
    set(os_shared "${CMAKE_CURRENT_SOURCE_DIR}/../../shared/include/srvros")
    if(EXISTS "${os_shared}/key_event.h")
        foreach(header IN ITEMS key_event calendar image_limits desktop_menu)
            add_test(NAME contract_${header} COMMAND ${CMAKE_COMMAND} -E compare_files
                "${CMAKE_CURRENT_SOURCE_DIR}/include/srvros/${header}.h"
                "${os_shared}/${header}.h")
        endforeach()
    endif()
    add_test(NAME widget_boundary_checker COMMAND ${Python3_EXECUTABLE}
        ${CMAKE_CURRENT_SOURCE_DIR}/tests/test_widget_boundary.py)
endif()
