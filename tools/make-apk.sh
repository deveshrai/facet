#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
# The Android package, signed, for the processor that Qt is for (arm64_v8a, or x86_64 for Intel):
#   tools/make-apk.sh <Qt for Android> <Qt for this computer> <keystore> <file with its password> [output folder]
# Needs CMake and Ninja on the PATH, JAVA_HOME, ANDROID_SDK_ROOT and ANDROID_NDK_ROOT. No device or
# emulator. OPENSSL_ROOT_DIR, with libssl_3.so and libcrypto_3.so, gives previews https. JOBS=3 leaves some of the computer to others.
set -euo pipefail
qt=$1 host=$2 key=$3 pass=$4
cd "$(dirname "$0")/.."
out=${5:-dist}
version=$(sed -n 's/^project(.* VERSION \([0-9.]*\).*/\1/p' CMakeLists.txt)
build=$(mktemp -d)
[ -f "${OPENSSL_ROOT_DIR:-}/libssl_3.so" ] || echo "No OPENSSL_ROOT_DIR: previews will have no https" >&2
cmake -S . -B "$build" -G Ninja -DCMAKE_BUILD_TYPE=Release -Wno-dev \
    -DCMAKE_TOOLCHAIN_FILE="$qt/lib/cmake/Qt6/qt.toolchain.cmake" -DQT_HOST_PATH="$host" \
    -DANDROID_SDK_ROOT="$ANDROID_SDK_ROOT" -DANDROID_NDK_ROOT="$ANDROID_NDK_ROOT"
cmake --build "$build" ${JOBS:+-j "$JOBS"} --target apk
unsigned=$(find "$build" -name '*release-unsigned.apk' | head -1)
mkdir -p "$build/more/assets/licenses" "$out"
cp LICENSE THIRD-PARTY.md LICENSES/*.txt "$build/more/assets/licenses/"
(cd "$build/more" && zip -qr "$unsigned" assets)
tools=$(ls -d "$ANDROID_SDK_ROOT"/build-tools/* | sort -V | tail -1)
abi=$(unzip -Z1 "$unsigned" | sed -n 's|^lib/\([^/]*\)/.*|\1|p' | sort -u | tr '\n' - | sed 's/-$//; s/arm64-v8a/arm64/')
apk="$out/Facet-$version-android-$abi.apk"
"$tools/zipalign" -f -P 16 4 "$unsigned" "$build/aligned.apk"
"$tools/apksigner" sign --ks "$key" --ks-pass "file:$pass" --out "$apk" "$build/aligned.apk"
rm -f "$apk.idsig"
"$tools/apksigner" verify --print-certs "$apk"
echo "$apk"
