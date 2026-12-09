#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_DIR="${FMPP_BUILD_DIR:-$ROOT_DIR/build}"
RELEASE_DIR="$BUILD_DIR/release"

cd "$ROOT_DIR"

if [[ ! -f "$BUILD_DIR/CMakeCache.txt" ]]; then
    cmake -S . -B "$BUILD_DIR" -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTS=OFF
fi

cmake --build "$BUILD_DIR" --config Release --target fmpp
rm -rf "$RELEASE_DIR"
mkdir -p "$RELEASE_DIR"
install -m 0755 "$BUILD_DIR/fmpp" "$RELEASE_DIR/fmpp"

echo "Created local release binary: $RELEASE_DIR/fmpp"
"$RELEASE_DIR/fmpp" --version
