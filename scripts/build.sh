#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
# Prefer a stable local developer identity. An explicit selection also
# supports Macs with more than one team, or "-" for an ad hoc build.
identity=${REDLINE_SIGN_IDENTITY:-}
if [[ -z "$identity" ]]; then
    identity=$(security find-identity -v -p codesigning | awk '/"Apple Development: / { print $2 }')
    if [[ "$identity" == *$'\n'* ]]; then
        echo "Multiple Apple Development identities. Set REDLINE_SIGN_IDENTITY to one certificate name or hash." >&2
        exit 1
    fi
    if [[ -z "$identity" ]]; then
        if codesign -dv build/REDLINE.app 2>&1 | grep -q '^TeamIdentifier=[A-Z0-9]'; then
            echo "No development identity visible. Keeping the signed build. Check Keychain access or set REDLINE_SIGN_IDENTITY=- for ad hoc signing." >&2
            exit 1
        fi
        echo "No Apple Development identity found. Using ad hoc signing." >&2
        identity=-
    fi
fi
mkdir -p build
tmp=$(mktemp -d build/stage.XXXXXXXX)
app="$tmp/REDLINE.app"
mkdir -p "$app/Contents/"{Resources,MacOS}
cp LICENSE src/Light.metal "$app/Contents/Resources/"
cp scripts/Info.plist "$app/Contents/"
# A checkout can keep an existing preferences domain when the public ID changes.
if [[ -f .local/bundle-id ]]; then
    bundle_id=$(cat .local/bundle-id)
    if [[ ! "$bundle_id" =~ ^[A-Za-z0-9-]+(\.[A-Za-z0-9-]+)+$ ]]; then
        echo "Invalid bundle identifier in .local/bundle-id." >&2
        exit 1
    fi
    plutil -replace CFBundleIdentifier -string "$bundle_id" "$app/Contents/Info.plist"
fi
icons="$tmp/REDLINE.iconset"
mkdir "$icons"
for size in 16 32 128 256 512; do
    sips -z "$size" "$size" assets/REDLINE.png --out "$icons/icon_${size}x${size}.png" >/dev/null
    double=$((size * 2))
    sips -z "$double" "$double" assets/REDLINE.png --out "$icons/icon_${size}x${size}@2x.png" >/dev/null
done
iconutil -c icns "$icons" -o "$app/Contents/Resources/REDLINE.icns"
xcrun clang++ -arch arm64 -std=c++17 -O3 -Wall -fobjc-arc -mmacosx-version-min=14.0 -framework Metal -framework MetalKit -framework Cocoa -framework QuartzCore -framework AVFoundation -framework CoreMedia -framework CoreVideo -framework GameController src/Main.mm -o "$app/Contents/MacOS/REDLINE"
codesign -s "$identity" --timestamp=none "$app"
codesign --verify --strict --deep "$app"
codesign -dv "$app" 2>&1 | grep -E '^(Authority|Signature|TeamIdentifier)='
if [[ -e build/REDLINE.app ]]; then mv build/REDLINE.app "$tmp/previous.app"; fi
mv "$app" build/
rm -rf "$tmp"
echo build/REDLINE.app
