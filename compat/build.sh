#!/usr/bin/env bash
set -euo pipefail
repo=$(cd "$(dirname "$0")/.." && pwd)
ndk=${ANDROID_NDK_ROOT:-"$HOME/Library/Android/sdk/ndk/30.0.16248370"}
revision=$(git -C "$repo" rev-parse --short=7 HEAD)
version=${NEOZYGISK_COMPAT_VERSION:-"v2.4-298-$revision-frida-compat-release"}
if ! grep -Eq '^Pkg.Revision[[:space:]]*=[[:space:]]*30\.0\.16248370[[:space:]]*$' "$ndk/source.properties"; then
    echo 'This compatibility build requires Android NDK 30.0.16248370.' >&2
    exit 1
fi
cmake -S "$repo/compat" -B "$repo/build/compat-release" -G Ninja \
    -DCMAKE_TOOLCHAIN_FILE="$ndk/build/cmake/android.toolchain.cmake" \
    -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-26 \
    -DANDROID_STL=c++_static -DCMAKE_BUILD_TYPE=Release \
    -DZKSU_VERSION="$version"
cmake --build "$repo/build/compat-release" --target zygisk cleanup_test -j "${NEOZYGISK_BUILD_JOBS:-6}"
cp "$repo/build/compat-release/loader/libzygisk.so" "$repo/libzygisk.so"
