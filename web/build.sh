#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
mkdir -p docs
touch docs/.nojekyll
"${ZIG:-zig}" c++ -std=c++17 -O3 -Wl,--strip-all -fno-exceptions -fno-rtti -target wasm32-wasi -mexec-model=reactor -Wl,-z,stack-size=4194304 -Wl,--initial-memory=33554432 -Wl,--max-memory=100663296 -o docs/game.wasm web/game.cpp
chmod 644 docs/game.wasm
cp Cove.png Foam.png docs/
python3 web/shaders.py
