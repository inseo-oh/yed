cmake_minimum_required(VERSION 3.20)
project(yed LANGUAGES CXX)

add_executable(yed
    src/yed_draw.cc
    src/yed_main.cc
    src/yed_util.cc
    src/yed_editor.cc
    src/yed_menu.cc
    src/yed_topmenu.cc
)
set_target_properties(yed PROPERTIES
    CXX_STANDARD 98
    CXX_STANDARD_REQUIRED ON
)

if(EMSCRIPTEN)
    set_target_properties(yed PROPERTIES
        OUTPUT_NAME "index"
        SUFFIX ".html"
    )
    target_compile_options(yed PRIVATE
        "-sUSE_SDL=3"
        "-sUSE_SDL_TTF=3"
    )
    target_link_options(yed PRIVATE
        "-sUSE_SDL=3"
        "-sUSE_SDL_TTF=3"
        "-sALLOW_MEMORY_GROWTH=1"
        "--embed-file=${CMAKE_CURRENT_SOURCE_DIR}/assets@/assets"
    )
else()
    set_property(TARGET yed PROPERTY CXX_CLANG_TIDY clang-tidy)
    find_package(PkgConfig REQUIRED)

    pkg_check_modules(SDL3 REQUIRED IMPORTED_TARGET sdl3)
    pkg_check_modules(SDL3_TTF REQUIRED IMPORTED_TARGET sdl3-ttf)
    target_link_libraries(yed PRIVATE PkgConfig::SDL3)
    target_link_libraries(yed PRIVATE PkgConfig::SDL3_TTF)
endif()
