#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
DIST="$ROOT/dist/macos"
rm -rf "$DIST"
mkdir -p "$DIST"

build_plugin() {
    local name="$1"
    local src="$ROOT/$name"
    local build="$ROOT/build-macos-$name"

    rm -rf "$build"
    cmake -S "$src" -B "$build" \
        -DCMAKE_BUILD_TYPE=Release \
        -DCMAKE_OSX_DEPLOYMENT_TARGET=11.0 \
        -DCMAKE_OSX_ARCHITECTURES="x86_64;arm64"
    cmake --build "$build" --config Release

    local bundle
    bundle="$(find "$build" -type d -name "$name.vst3" -print -quit)"
    if [[ -z "$bundle" ]]; then
        echo "Could not find $name.vst3 under $build" >&2
        exit 1
    fi

    codesign --force --deep --sign - "$bundle"

    local stage="$DIST/stage-$name/Library/Audio/Plug-Ins/VST3"
    mkdir -p "$stage"
    cp -R "$bundle" "$stage/"

    pkgbuild \
        --root "$DIST/stage-$name" \
        --identifier "com.hithandaudio.$(echo "$name" | tr '[:upper:]' '[:lower:]')" \
        --version "1.0.0" \
        "$DIST/${name}_macOS.pkg"
}

build_plugin Hithand1
build_plugin Hithand2
build_plugin Hithand3

rm -rf "$DIST"/stage-*
echo "Built:"
ls -l "$DIST"
