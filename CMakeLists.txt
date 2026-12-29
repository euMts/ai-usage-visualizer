cmake_minimum_required(VERSION 3.31)
project(AIUsageVisualizer LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
find_package(SDL2 2.32 CONFIG REQUIRED)

include(FetchContent)
set(LVGL_ARCHIVE "https://codeload.github.com/lvgl/lvgl/tar.gz/refs/tags/v8.3.11" CACHE STRING "LVGL source archive")
set(STB_ARCHIVE "https://codeload.github.com/nothings/stb/tar.gz/21866938dc8288aec83f31bb02e655a0d3847cd7" CACHE STRING "stb source archive")

FetchContent_Declare(lvgl
    URL "${LVGL_ARCHIVE}"
    URL_HASH SHA256=83b7325a4b78cbb19a39f3ac75346c8086926d7faeab5ff2d825c20da0bbdb46
)
FetchContent_MakeAvailable(lvgl)
# Linux draws the simulator with these headers. macOS uses its own frameworks.
if(NOT APPLE)
    FetchContent_Declare(stb
        URL "${STB_ARCHIVE}"
        URL_HASH SHA256=53acae7521c3456309e5ca44a738819040e2c458b1a8e808d2950abbea5e146c
    )
    FetchContent_MakeAvailable(stb)
endif()
target_include_directories(lvgl PUBLIC include)
set_target_properties(lvgl_examples lvgl_demos PROPERTIES EXCLUDE_FROM_ALL TRUE)
set(simulator_font "${lvgl_SOURCE_DIR}/scripts/built_in_font/Montserrat-Medium.ttf")
set_source_files_properties("${simulator_font}" PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
if(APPLE)
    set(canvas simulator/retina.cpp)
else()
    set(canvas simulator/retina_linux.cpp)
endif()
add_executable(visualizer MACOSX_BUNDLE simulator/main.cpp ${canvas}
    src/platform/display.cpp src/ui/dashboard.cpp src/ui/fonts.cpp
    src/ui/fonts/accents_16.c src/ui/fonts/accents_18.c
    src/i18n/text.cpp src/services/demo.cpp src/services/screen.cpp "${simulator_font}")
set_target_properties(visualizer PROPERTIES MACOSX_BUNDLE_GUI_IDENTIFIER dev.aiusage.visualizer)
target_include_directories(visualizer PRIVATE src)
target_link_libraries(visualizer PRIVATE lvgl::lvgl SDL2::SDL2)
if(APPLE)
    target_link_libraries(visualizer PRIVATE "-framework CoreGraphics" "-framework CoreText" "-framework CoreFoundation")
else()
    target_include_directories(visualizer SYSTEM PRIVATE "${stb_SOURCE_DIR}")
    # The program looks for the fonts in its own folder.
    configure_file("${lvgl_SOURCE_DIR}/scripts/built_in_font/Montserrat-Medium.ttf" "${CMAKE_BINARY_DIR}/Montserrat-Medium.ttf" COPYONLY)
    configure_file("${lvgl_SOURCE_DIR}/scripts/built_in_font/DejaVuSans.ttf" "${CMAKE_BINARY_DIR}/DejaVuSans.ttf" COPYONLY)
endif()
