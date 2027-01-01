"""Cross-build the Geode 6.2.1 Win64 mod from the local macOS tool cache."""
from pathlib import Path
import concurrent.futures, subprocess, os, sys, zipfile
root = Path(__file__).resolve().parents[1]
os.chdir(root)
deps = root / '.deps'
if (deps / '6.2.1/sdk/VERSION').is_file(): deps = deps / '6.2.1'
sdk = deps / 'sdk'
if (sdk / 'VERSION').read_text().strip() != '6.2.1':
    raise SystemExit('Use Geode SDK 6.2.1 for this build')
win = deps / 'splat'
build = root / 'build/windows'
build.mkdir(parents=True, exist_ok=True)
generated = build / 'generated'
bindings = deps / 'bindings/bindings'
bro = bindings / '2.2091'
subprocess.run([deps/'Codegen', 'Win64', bro, generated], check=True)
linker = deps / 'android-ndk-r29/toolchains/llvm/prebuilt/darwin-x86_64/bin/lld-link'
if not linker.is_file():
    rust = Path(subprocess.check_output(['rustc','--print','sysroot'],text=True).strip())
    linker = next(rust.glob('lib/rustlib/*/bin/gcc-ld/lld-link'))
libdirs = [win/'crt/lib/x86_64',win/'sdk/lib/um/x86_64',win/'sdk/lib/ucrt/x86_64',
           sdk/'loader/include/link/win64', sdk/'bin/6.2.1']
def package(name):
    # Codegen and the loader use different mat-json versions. A shared
    # CPM cache can also contain dependencies for earlier Geode SDKs.
    versions = {'result':'9983', 'json':'f358', 'asp2':'1cbb', 'tuliphook':'2947', 'nontype_functional':'9abc'}
    cache = deps/'cache'/name
    if name in versions and (cache/versions[name]/'include').is_dir():
        return cache/versions[name]
    paths = list(cache.glob('*/include'))
    if len(paths) != 1:
        raise SystemExit(f'Expected one Geode 6.2.1 {name} dependency in {cache}')
    return paths[0].parent
headers = sdk/'loader/include'
includes = [root/"include", headers, headers/'Geode/cocos/include', headers/'Geode/cocos/extensions',
            headers/'Geode/fmod', generated, bindings/'include']
includes += [package(name)/'include' for name in ['fmt','result','json','tuliphook','asp2','arc','nontype_functional','crashy']]
includes += [win/'crt/include'] + [win/'sdk/include'/s for s in ('ucrt','shared','um')]
flags = ['clang++','--target=x86_64-pc-windows-msvc','-std=c++23','-fms-compatibility-version=19.44',
         '-fms-runtime-lib=dll','-fexceptions','-fcxx-exceptions','-ffunction-sections','-fdata-sections',
         '-O2','-DNOMINMAX','-D_ALLOW_COMPILER_AND_STL_VERSION_MISMATCH','-D_HAS_ITERATOR_DEBUGGING=0','-DARC_FEATURE_TIME=1',
         '-DGEODE_COMP_GD_VERSION=22091', '-DGEODE_GD_VERSION=2.2091', '-DGEODE_GD_VERSION_STRING="2.2091"',
         '-Wno-nonportable-include-path','-Wno-ignored-attributes','-Wno-unknown-attributes','-Wno-microsoft-template']
for d in includes:
    flags.extend(['-isystem',d])
def link(name,objects,libs):
    subprocess.run([linker,'/nologo','/opt:ref','/opt:icf','/out:'+str(build/name),
        *['/libpath:'+str(p) for p in libdirs],*objects,*libs.split()],check=True)
def unity(name,files):
    p = build/(name+'.cpp')
    content = ''.join(f'#include "{f}"\n' for f in files)
    if not p.exists() or p.read_text()!=content: p.write_text(content)
    return p
def compile_one(pair):
    name,source = pair
    obj = build/(name+'-6.2.1.obj')
    mod = name in ('mod','entry')
    if name not in ('mod','entry','test','fonttest') and obj.exists() and obj.stat().st_mtime>source.stat().st_mtime and '--clean' not in sys.argv:
        return obj
    extra = ['-DMAT_JSON_DYNAMIC=1','-DGEODE_MOD_ID="ytlaw80.korean_text"','-DPROJECT_NAME=KoreanText'] if mod else []
    if name not in ('test','fonttest'): extra.append('-DNDEBUG')
    if name == 'arc': extra.append(f'-ffile-prefix-map={package("arc")}=arc')
    print('Compiling',name,flush=True)
    subprocess.run([*flags,*extra,'-c',source,'-o',obj],check=True)
    return obj
sources = [('entry',sdk/'entry.cpp'),('mod',root/'src/main.cpp')]
for name,globs in [('arc',['*.cpp','future/*.cpp','runtime/Runtime.cpp','runtime/TimeDriver.cpp','sync/*.cpp','task/*.cpp','time/*.cpp']),
                   ('asp2',['*.cpp','fs/*.cpp','thread/*.cpp','time/*.cpp','platform/windows/**/*.cpp','simd/x86/**/*.cpp'])]:
    files = sorted(p for g in globs for p in (package(name)/'src').glob(g))
    sources.append((name,unity(name,files)))
sources.append(('fmt',package('fmt')/'src/format.cc'))
files = [generated/'Geode/GeneratedSource.cpp',*sorted((bro/'inline').glob('*.cpp')),*sorted((generated/'Geode/source').glob('*.cpp'))]
for i in range(0,len(files),128):
    name = 'bindings'+str(i//128)
    sources.append((name,unity(name,files[i:i+128])))
if '--deps' in sys.argv: sources = [s for s in sources if s[0]!='mod']
with concurrent.futures.ThreadPoolExecutor(max_workers=4) as pool:
    objects = list(pool.map(compile_one,sources))
if '--deps' in sys.argv: sys.exit()
link('text-test.exe',[compile_one(('test',root/'tests/text.cpp'))],'kernel32.lib')
link('font-test.exe',[compile_one(('fonttest',root/'tests/fonts.cpp'))],'kernel32.lib dwrite.lib')
dll = 'ytlaw80.korean_text.dll' 
link(dll,objects,'/dll dwrite.lib Geode.lib libcocos2d.lib libExtensions.lib glew32.lib fmod.lib opengl32.lib kernel32.lib user32.lib shell32.lib advapi32.lib ws2_32.lib userenv.lib delayimp.lib ole32.lib')
with zipfile.ZipFile(build/'ytlaw80.korean_text.geode','w',zipfile.ZIP_DEFLATED) as z:
    for item in ('mod.json', 'about.md', 'changelog.md', 'LICENSE.txt', 'logo.png'):
        z.write(item)
    z.write(build/dll,dll)
    for file in sorted(Path("include/KoreanText").glob("*.hpp")):
        if file.is_file(): z.write(file,file.as_posix())
print('Windows package:', build/'ytlaw80.korean_text.geode')
