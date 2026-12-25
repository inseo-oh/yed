#!/bin/sh

set -ue
cmake -S . -B build -DCMAKE_EXPORT_COMPILE_COMMANDS=1
cmake --build build 

if command -v emcmake >/dev/null 2>&1; then
    emcmake cmake -S . -B build-wasm
    cmake --build build-wasm
fi

