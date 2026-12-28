#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
# A disk image with the Mac app:
#   tools/make-dmg.sh <Qt's folder, like ~/Qt/6.12.0/macos> [output folder]
# Needs CMake and Ninja on the PATH, and Xcode. For the kind of Mac it runs on, or for both with
# ARCHS="arm64;x86_64". Signed ad hoc, unless SIGN_IDENTITY names a Developer ID certificate.
set -e
qt=$1
cd "$(dirname "$0")/.."
out=${2:-dist}
version=$(sed -n 's/^project(.* VERSION \([0-9.]*\).*/\1/p' CMakeLists.txt)
build=$(mktemp -d)
cmake -S . -B "$build" -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="$qt" \
    -DCMAKE_OSX_DEPLOYMENT_TARGET=14.4 ${ARCHS:+-DCMAKE_OSX_ARCHITECTURES="$ARCHS"} -Wno-dev >/dev/null
cmake --build "$build" --target facet >/dev/null
app="$build/Facet.app"
mv "$build/facet.app" "$build/moving.app" && mv "$build/moving.app" "$app"
"$qt/bin/macdeployqt" "$app" -qmldir=qml -qmldir=tools -verbose=0 2>/dev/null
# The Mac plays media itself.
rm -f "$app/Contents/PlugIns/multimedia/libffmpegmediaplugin.dylib" "$app"/Contents/Frameworks/lib{av,sw}*.dylib
# macdeployqt leaves these out of release builds, and the preview is made of them.
mkdir -p "$app/Contents/PlugIns/qmltooling"
for p in local preview server inspector; do cp "$qt/plugins/qmltooling/libqmldbg_$p.dylib" "$app/Contents/PlugIns/qmltooling/"; done
for f in "$app/Contents/MacOS/facet" "$app"/Contents/PlugIns/qmltooling/*.dylib; do
    for r in $(otool -l "$f" | awk '/LC_RPATH/ {r = 1} r && $1 == "path" {print $2; r = 0}' | sort -u); do
        case $r in @executable_path/../Frameworks) ;; *) install_name_tool -delete_rpath "$r" "$f" 2>/dev/null ;; esac
    done
    otool -l "$f" | grep -q "@executable_path/../Frameworks" || install_name_tool -add_rpath @executable_path/../Frameworks "$f" 2>/dev/null
done
strip -x "$app/Contents/MacOS/facet"
mkdir -p "$app/Contents/Resources/licenses" "$out"
cp LICENSE THIRD-PARTY.md LICENSES/LGPL-3.0-only.txt LICENSES/MIT.txt "$app/Contents/Resources/licenses/"
codesign --force --deep --sign "${SIGN_IDENTITY:--}" ${SIGN_IDENTITY:+--options runtime --timestamp} "$app"
codesign --verify --deep --strict "$app"
stage="$build/dmg"
mkdir "$stage"
cp -R "$app" "$stage/"
ln -s /Applications "$stage/Applications"
dmg="$out/Facet-$version-macOS.dmg"
hdiutil create -quiet -volname "Facet" -srcfolder "$stage" -ov -format UDZO "$dmg"
echo "$dmg"
