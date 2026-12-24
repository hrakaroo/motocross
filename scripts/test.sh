#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p build
xcrun clang++ -std=c++17 -arch arm64 -O3 -Wall -Isrc tests/ride.cpp -o build/checks
build/checks "${1:-}"
xcrun clang++ -std=c++17 -arch arm64 -O3 -Wall -Isrc tests/dynamics.cpp -o build/dynamics
build/dynamics
xcrun clang++ -std=c++17 -arch arm64 -O3 -Wall -Isrc tests/crash.cpp -o build/crash-tests
build/crash-tests
xcrun clang++ -std=c++17 -arch arm64 -O3 -Wall -Isrc tests/racing.cpp -o build/racing
build/racing
if [[ "${1:-}" == "--field-sweep" ]]; then
 build/racing --field-sweep
fi
if [[ "${1:-}" == "--graphics" ]]; then
 scripts/build.sh
 build/REDLINE.app/Contents/MacOS/REDLINE --proof
 build/REDLINE.app/Contents/MacOS/REDLINE --field --falls --rain
 build/REDLINE.app/Contents/MacOS/REDLINE --field --glacier
 build/REDLINE.app/Contents/MacOS/REDLINE --field --inlet
 build/REDLINE.app/Contents/MacOS/REDLINE --cup
fi
xcrun clang++ -std=c++17 -arch arm64 -O2 -Isrc -fobjc-arc -mmacosx-version-min=14.0 \
  -framework Metal -framework MetalKit -framework Cocoa -framework QuartzCore \
  -framework AVFoundation -framework GameController tests/state.mm -o build/state
build/state
