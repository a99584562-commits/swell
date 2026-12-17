set -eu
clang++ -O2 -fobjc-arc -std=c++17 -framework Cocoa -framework Metal -framework MetalKit -framework QuartzCore preview.mm -o /tmp/swellpreview
