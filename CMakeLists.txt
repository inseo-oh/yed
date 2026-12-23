cmake_minimum_required(VERSION 3.20)
project(yed LANGUAGES C)

if(NOT EMSCRIPTEN)
    message(FATAL_ERROR "This project requires Emscripten. Configure it with: emcmake cmake -S . -B build")
endif()

add_executable(yed
    src/yed_draw.c
    src/yed_main.c
    src/yed_util.c
    src/yed_editor.c
    src/yed_stb_impl.c
)
set_target_properties(yed PROPERTIES
    C_STANDARD 99
    C_STANDARD_REQUIRED ON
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
