#!/bin/bash
set -eu
mkdir -p build
clang++ -std=c++17 -O2 tools/preview.cpp -o build/preview
build/preview >build/idle.ppm
build/preview 1300 >build/wave.ppm
for img in idle wave; do sips -s format png build/$img.ppm --out $img.png; done
build/preview home | "${PYTHON:-python3}" tools/encode-preview.py
