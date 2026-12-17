#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
for test in check endurance session barrel; do
    clang++ -O3 -std=c++17 "tests/$test.cpp" -o "/tmp/swell-$test"
    "/tmp/swell-$test"
done
