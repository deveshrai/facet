#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
# Publishes what's in dist/ as the version in CMakeLists.txt, with its part of CHANGELOG.md.
set -euo pipefail
cd "$(dirname "$0")/.."
v=$(sed -n 's/^project(.* VERSION \([0-9.]*\).*/\1/p' CMakeLists.txt)
[ -z "$(git status --porcelain)" ] || { echo "commit first"; exit 1; }
git fetch -q; [ "$(git rev-parse HEAD)" = "$(git rev-parse origin/main)" ] || { echo "push first"; exit 1; }
(cd dist && shasum -a 256 Facet-$v-* > SHA256SUMS.txt)
{ awk -v v="## $v" '$0 == v {on = 1; next} /^## / {on = 0} on' CHANGELOG.md
  if ls dist/Facet-$v-*.dmg >/dev/null 2>&1; then
  echo; echo "**To install on a Mac:** open the disk image and drag Facet to Applications. It isn't signed by Apple, so the first"
  echo "time choose *System Settings › Privacy & Security › Open Anyway*."
  fi
  if ls dist/Facet-$v-*.apk >/dev/null 2>&1; then
  echo; echo "**To install on Android** (arm64): open the APK on the device. Uninstall a Facet you built with Quarry first, as it"
  echo "is signed with another key."
  fi
  if [ -f "dist/checked-$v.md" ]; then echo; cat "dist/checked-$v.md"; fi; } > dist/notes.md
gh release create "v$v" dist/Facet-$v-* dist/SHA256SUMS.txt --title "Facet $v" --notes-file dist/notes.md --prerelease --target main
