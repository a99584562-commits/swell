#!/bin/bash
set -eu
cd "$(dirname "$0")"
app=Swell.app/Contents
mkdir -p "$app/MacOS" "$app/Resources"
clang++ -mmacosx-version-min=13.0 -O3 -std=c++17 -fobjc-arc -framework Cocoa -framework Metal -framework MetalKit -framework GameController -framework AVFoundation -framework QuartzCore main.mm -o "$app/MacOS/Swell"
cp Info.plist "$app/"
cp Swell.icns Barrel.h Ocean.metal Cove.png Foam.png "$app/Resources/"
codesign --force --sign - Swell.app
codesign --verify --strict Swell.app
