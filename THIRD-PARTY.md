# What the downloads contain besides Facet

Facet is GPL-3.0 or later (`LICENSE`). Its samples, starter pages and toolbox components are under the MIT license (`MIT.txt`,
in the source code `LICENSES/MIT.txt`).

**Qt 6.12.0**, © The Qt Company Ltd. and contributors, used under the GNU Lesser General Public License
version 3 (`LICENSES/LGPL-3.0-only.txt`, which adds to the GPL in `LICENSE`). It is in the downloads as separate
shared libraries, which you may replace with your own build.

- **Mac:** The Qt Company's own build, unchanged, without its FFmpeg plugin. Source:
  <https://download.qt.io/official_releases/qt/6.12/6.12.0/>
- **Android:** built from the same source with the patches and scripts in
  <https://github.com/deveshrai/quarry> (`patches/`, `scripts/build-qt-android.sh`).

`src/editor/types.json`, the table for completion, is made from the type descriptions that come with Qt.

Qt itself contains other open-source parts (FreeType, HarfBuzz, PCRE2, libpng, zlib and more), listed with
their licenses at <https://doc.qt.io/qt-6/licenses-used-in-qt.html>.

**The compiler in the Android package** is made of clang and lld 21.1.8, unchanged, Apache-2.0 with the LLVM exceptions (`LICENSE-LLVM.txt`), © the LLVM contributors. Source:
<https://github.com/llvm/llvm-project/releases/tag/llvmorg-21.1.8>; how it's built: `tools/make-compiler.sh`. With it come the headers of Qt, and from Android's NDK those of libc++, of LLVM's runtime libraries and of Android's C library (bionic, BSD and other
permissive licenses, © The Android Open Source Project; the kernel's headers under GPL-2.0 with the syscall note). Qt's SQL driver contains SQLite, which is in the public domain.

**The Android package** also has OpenSSL 3, Apache-2.0, © The OpenSSL Project Authors; LLVM's C++ library (libc++),
Apache-2.0 with the LLVM exceptions; and AndroidX libraries, Apache-2.0
(<https://www.apache.org/licenses/LICENSE-2.0>).
