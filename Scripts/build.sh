#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
flags=(-c release --arch arm64 --arch x86_64)
swift build "${flags[@]}"
binary="$(swift build "${flags[@]}" --show-bin-path)/StageSlice"
stage="$(mktemp -d "$PWD/.build/package.XXXXXX")"
trap 'rm -rf "$stage"' EXIT
app="$stage/StageSlice.app"
mkdir -p "$app/Contents/MacOS" "$app/Contents/Resources" "$stage/StageSlice.iconset" dist
cp "$binary" "$app/Contents/MacOS/StageSlice"
archs="$(lipo -archs "$app/Contents/MacOS/StageSlice")"
for arch in arm64 x86_64; do grep -qw "$arch" <<< "$archs"; done
cp macOS/Resources/Info.plist "$app/Contents/Info.plist"
swift macOS/Icon.swift "$stage/StageSlice.iconset"
iconutil -c icns "$stage/StageSlice.iconset" -o "$app/Contents/Resources/StageSlice.icns"
codesign --force --sign "${SIGN_IDENTITY:--}" "$app"
codesign --verify --strict --all-architectures "$app"
ditto -c -k --keepParent "$app" "$stage/StageSlice-macOS-universal.zip"
if [[ -d dist/StageSlice.app ]]; then mv dist/StageSlice.app "$stage/previous.app"; fi
mv "$app" dist/
mv "$stage/StageSlice-macOS-universal.zip" dist/
echo "Built $PWD/dist/StageSlice.app and distribution ZIP"
