#!/bin/sh

set -ue
emcmake cmake -S . -B build
cmake --build build
