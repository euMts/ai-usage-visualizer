cmake_minimum_required(VERSION 3.31)
project(AIUsageVisualizer LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
find_package(SDL2 2.32 CONFIG REQUIRED)

include(FetchContent)
set(LVGL_ARCHIVE "https://codeload.github.com/lvgl/lvgl/tar.gz/refs/tags/v8.3.11" CACHE STRING "LVGL source archive")

FetchContent_Declare(lvgl
    URL "${LVGL_ARCHIVE}"
    URL_HASH SHA256=83b7325a4b78cbb19a39f3ac75346c8086926d7faeab5ff2d825c20da0bbdb46
)
FetchContent_MakeAvailable(lvgl)
target_include_directories(lvgl PUBLIC include)
set_target_properties(lvgl_examples lvgl_demos PROPERTIES EXCLUDE_FROM_ALL TRUE)
set(simulator_font "${lvgl_SOURCE_DIR}/scripts/built_in_font/Montserrat-Medium.ttf")
set_source_files_properties("${simulator_font}" PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
add_executable(visualizer MACOSX_BUNDLE simulator/main.cpp simulator/retina.cpp
    src/platform/display.cpp src/ui/dashboard.cpp src/ui/fonts.cpp
    src/ui/fonts/accents_16.c src/ui/fonts/accents_18.c
    src/i18n/text.cpp src/services/demo.cpp "${simulator_font}")
set_target_properties(visualizer PROPERTIES MACOSX_BUNDLE_GUI_IDENTIFIER dev.aiusage.visualizer)
target_include_directories(visualizer PRIVATE src)
target_link_libraries(visualizer PRIVATE lvgl::lvgl SDL2::SDL2
    "-framework CoreGraphics" "-framework CoreText" "-framework CoreFoundation")
