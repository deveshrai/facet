#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""What the compiler on Android reads, in one file: the headers of C, C++ and Qt, and a few small libraries. And the
programs and libraries that go beside the app's own.
    tools/make-kit.py <Qt for Android> <compiler: the output of make-compiler.sh> <output folder>
Needs ANDROID_NDK_ROOT, the one Qt was built with. Makes assets/cpp.kit, assets/cpp.version and lib/arm64-v8a/lib*.so there."""
import hashlib, os, pathlib, shutil, struct, subprocess, sys, zlib

qt, compiler, out = [pathlib.Path(a).resolve() for a in sys.argv[1:4]]
llvm = next((pathlib.Path(os.environ['ANDROID_NDK_ROOT']) / 'toolchains/llvm/prebuilt').iterdir())
root, triple = llvm / 'sysroot/usr', 'aarch64-linux-android'
modules = '''Concurrent Core Gui Multimedia Network OpenGL Qml QmlIntegration QmlMeta QmlModels QmlWorkerScript Quick QuickControls2 Sql Svg Xml'''.split()
files = {}
def add(at, path): files[at] = path.read_bytes()
def tree(at, folder, skip=lambda p: False):
    for p in sorted(folder.rglob('*')):
        name = p.relative_to(folder).as_posix()
        if p.is_file() and not skip(name):
            add(f'{at}/{name}', p)

others = {'arm-linux-androideabi', 'i686-linux-android', 'x86_64-linux-android', 'riscv64-linux-android'}
tree('sysroot/usr/include', root / 'include', lambda n: n.split('/')[0] in others | {'vulkan', 'vk_video', 'aaudio', 'amidi', 'camera', 'media', 'SLES', 'OMXAL', 'GLES', 'GLES2', 'GLES3', 'EGL', 'KHR'})
for n in ('crtbegin_so.o', 'crtend_so.o', 'libc.so', 'libm.so', 'libdl.so', 'liblog.so', 'libandroid.so'):
    add(f'sysroot/usr/lib/{triple}/28/{n}', root / f'lib/{triple}/28' / n)
tree('clang/include', compiler / 'include', lambda n: not n.endswith(('.h', '.modulemap')) or n.split('/')[0] in {'cuda_wrappers', 'openmp_wrappers', 'llvm_libc_wrappers', 'hlsl', 'ppc_wrappers', 'zos_wrappers'}
     or n.startswith(('avx', 'amx', 'altivec', 'riscv', 'hexagon', 'hvx', 'wasm', 'opencl', 'sse', 's390', 'vecintrin', 'msa', 'lsx', 'lasx', 'arm_sme', 'arm_mve', 'arm_cde')))
runtime = next(llvm.glob('lib/clang/*/lib/linux'))
add('clang/lib/builtins.a', runtime / 'libclang_rt.builtins-aarch64-android.a')
add('clang/lib/unwind.a', runtime / 'aarch64/libunwind.a')
for m in modules:
    d = qt / f'include/Qt{m}'
    if d.is_dir(): # of what's private only what C++ in apps does use
        tree(f'qt/include/Qt{m}', d, lambda n: n[:2] == '6.' and '/rhi/' not in n)
    for p in sorted((qt / 'metatypes').glob(f'qt6{m.lower()}_*metatypes.json')):
        add(f'qt/metatypes/{p.name}', p)

def bytes_(b): return struct.pack('>I', len(b)) + b
def part(names): # as Qt's qCompress and QDataStream have it
    raw = b''.join(bytes_(n.encode()) + bytes_(files[n]) for n in names)
    return bytes_(struct.pack('>I', len(raw)) + zlib.compress(raw, 9))
parts, now, size = [], [], 0
for n in files:
    now.append(n); size += len(files[n])
    if size > 6_000_000: parts.append(part(now)); now, size = [], 0
if now: parts.append(part(now))
kit = b''.join(parts)
if out.exists(): shutil.rmtree(out)
(out / 'assets').mkdir(parents=True)
(out / 'assets/cpp.kit').write_bytes(kit)
(out / 'assets/cpp.version').write_text(hashlib.sha256(kit).hexdigest()[:20])
lib = out / 'lib/arm64-v8a'
lib.mkdir(parents=True)
for p, n in ((compiler / 'llvm', 'clang'), (qt / 'libexec/moc', 'moc'), (qt / 'libexec/qmltyperegistrar', 'qmltyperegistrar')):
    subprocess.run([llvm / 'bin/llvm-strip', '-o', lib / f'libfacet_{n}.so', p], check=True)
for m in modules: # those that Facet itself doesn't use. make-apk.sh leaves out what's there already
    if (p := qt / f'lib/libQt6{m}_arm64-v8a.so').exists():
        subprocess.run([llvm / 'bin/llvm-strip', '-o', lib / p.name, p], check=True)
for p in (qt / 'plugins/sqldrivers').glob('libplugins_sqldrivers_qsqlite*.so'):
    subprocess.run([llvm / 'bin/llvm-strip', '-o', lib / p.name, p], check=True)
print(f'{len(files)} files, {sum(map(len, files.values())) / 1e6:.0f} MB, packed {len(kit) / 1e6:.1f} MB')
