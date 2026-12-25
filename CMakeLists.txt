cmake_minimum_required(VERSION 3.20)
project(yed LANGUAGES C)

add_executable(yed
    src/yed_draw.c
    src/yed_main.c
    src/yed_util.c
    src/yed_editor.c
    src/yed_menu.c
    src/yed_stb_impl.c
)
set_target_properties(yed PROPERTIES
    C_STANDARD 99
    C_STANDARD_REQUIRED ON
)

if(EMSCRIPTEN)
    set_target_properties(yed PROPERTIES
        OUTPUT_NAME "index"
        SUFFIX ".html"
    )
    target_compile_options(yed PRIVATE
        "-sUSE_SDL=2"
        "-sUSE_SDL_TTF=2"
    )
    target_link_options(yed PRIVATE
        "-sUSE_SDL=2"
        "-sUSE_SDL_TTF=2"
        "-sALLOW_MEMORY_GROWTH=1"
        "--embed-file=${CMAKE_CURRENT_SOURCE_DIR}/assets@/assets"
    )
else()
    set(CMAKE_C_CLANG_TIDY "clang-tidy")
    find_package(PkgConfig REQUIRED)

    pkg_check_modules(SDL2 REQUIRED IMPORTED_TARGET sdl2)
    pkg_check_modules(SDL2_TTF REQUIRED IMPORTED_TARGET SDL2_ttf)
    target_link_libraries(yed PRIVATE PkgConfig::SDL2)
    target_link_libraries(yed PRIVATE PkgConfig::SDL2_TTF)
endif()
