#!/bin/sh

set -ue
cmake -S . -B build -DCMAKE_EXPORT_COMPILE_COMMANDS=1
cmake --build build 
emcmake cmake -S . -B build-wasm
cmake --build build-wasm
