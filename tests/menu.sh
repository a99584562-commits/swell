#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
clang++ -O3 -fobjc-arc -std=c++17 -framework Cocoa -framework Metal -framework MetalKit -framework QuartzCore tests/menu.mm -o /tmp/swell-menu
/tmp/swell-menu
