#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
# The compiler that Facet carries on Android: clang and its linker in one program, for arm64 and
# nothing else. It takes an hour or so, and is only needed again for another version of LLVM.
#   tools/make-compiler.sh <LLVM's source> <folder to build in> [output folder]
# Needs CMake and Ninja on the PATH, and ANDROID_NDK_ROOT. JOBS=6 leaves some of the computer to others.
set -euo pipefail
source=$(cd "$1" && pwd) build=$2 out=${3:-$(cd "$(dirname "$0")/.." && pwd)/dist/compiler}
target=aarch64-linux-android28
cmake -S "$source/llvm" -B "$build" -G Ninja -Wno-dev \
    -DCMAKE_TOOLCHAIN_FILE="$ANDROID_NDK_ROOT/build/cmake/android.toolchain.cmake" \
    -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-28 -DANDROID_STL=c++_static \
    -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_FLAGS="-fvisibility=hidden -ffunction-sections -fdata-sections" \
    -DCMAKE_EXE_LINKER_FLAGS="-Wl,--gc-sections -Wl,--icf=safe -Wl,-z,max-page-size=16384 -Wl,--exclude-libs,ALL" \
    -DLLVM_ENABLE_PROJECTS="clang;lld" -DLLVM_TARGETS_TO_BUILD=AArch64 \
    -DLLVM_HOST_TRIPLE=$target -DLLVM_DEFAULT_TARGET_TRIPLE=$target -DLLVM_TOOL_LLVM_DRIVER_BUILD=ON \
    -DLLVM_ENABLE_ZLIB=OFF -DLLVM_ENABLE_ZSTD=OFF -DLLVM_ENABLE_LIBXML2=OFF -DLLVM_ENABLE_LIBEDIT=OFF -DLLVM_ENABLE_LIBPFM=OFF \
    -DLLVM_ENABLE_CURL=OFF -DLLVM_ENABLE_HTTPLIB=OFF -DLLVM_ENABLE_PLUGINS=OFF -DLLVM_ENABLE_BINDINGS=OFF -DLLVM_ENABLE_OCAMLDOC=OFF \
    -DLLVM_INCLUDE_TESTS=OFF -DLLVM_INCLUDE_BENCHMARKS=OFF -DLLVM_INCLUDE_EXAMPLES=OFF -DLLVM_INCLUDE_DOCS=OFF \
    -DCLANG_ENABLE_STATIC_ANALYZER=OFF -DCLANG_ENABLE_ARCMT=OFF -DCLANG_ENABLE_OBJC_REWRITER=OFF -DCLANG_PLUGIN_SUPPORT=OFF \
    -DCLANG_INCLUDE_TESTS=OFF -DCLANG_INCLUDE_DOCS=OFF -DLLD_INCLUDE_TESTS=OFF
cmake --build "$build" ${JOBS:+-j "$JOBS"} --target llvm-driver clang-resource-headers
mkdir -p "$out/include"
"$ANDROID_NDK_ROOT"/toolchains/llvm/prebuilt/*/bin/llvm-strip -o "$out/llvm" "$build/bin/llvm"
cp -R "$build"/lib/clang/*/include/. "$out/include/"
cp "$source/llvm/LICENSE.TXT" "$out/LICENSE-LLVM.txt"
ls -la "$out"
