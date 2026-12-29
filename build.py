"""Baut HADAL. Aufrufe:
  python build.py dev            -> build/dev.exe (mit Testfunktionen, ungepackt)
  python build.py release [-opt N] -> HADAL.exe (gepackt, exakt 65536 Byte)
"""
import os, subprocess, sys, json, shutil
R = os.path.dirname(os.path.abspath(__file__)); B = os.path.join(R, 'build')
VC = r'C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat'
os.makedirs(B, exist_ok=True)

def env():
    c = os.path.join(B, 'env.json')
    if not os.path.exists(c):
        o = subprocess.run(f'cmd /s /c ""{VC}" >nul && set"', capture_output=True, text=True, errors='replace').stdout
        json.dump({k: v for k, v in (l.split('=', 1) for l in o.splitlines() if '=' in l) if k.upper() in ('PATH', 'INCLUDE', 'LIB', 'LIBPATH')}, open(c, 'w'))
    e = dict(os.environ); n = json.load(open(c))
    for k in list(e):
        if k.upper() in [x.upper() for x in n]: del e[k]
    e.update(n); return e
E = env()
def run(*a, ok=(0,)):
    exe = shutil.which(a[0], path=next(v for k, v in E.items() if k.upper() == 'PATH')) or a[0]
    r = subprocess.run([exe, *a[1:]], cwd=B, env=E, capture_output=True, text=True, errors='replace')
    t = '\n'.join(l for l in (r.stdout + r.stderr).splitlines() if l.strip() and not l.endswith(('.cpp', '.rc')) and 'Microsoft (R)' not in l and 'Copyright (C)' not in l)
    if t: print(t)
    if r.returncode not in ok: sys.exit(f'FEHLER {r.returncode}: {" ".join(a)}')
    return r.returncode

SIZE = ['/nologo', '/c', '/O1', '/Oi', '/GS-', '/Gy', '/GR-', '/Gw', '/Zl', '/fp:fast', '/Zc:threadSafeInit-', '/W3', '/wd4244', '/wd4305', '/wd4838', '/wd4309', '/wd4018', '/wd4146', '/utf-8', '/Gs1000000']

def libs():
    if not os.path.exists(f'{B}/msvcrt.lib'):
        fn = 'sinf cosf tanf atan2f acosf powf expf logf fmodf memset memcpy malloc calloc free qsort'.split()
        open(f'{B}/msvcrt.def', 'w').write('LIBRARY msvcrt.dll\nEXPORTS\n' + '\n'.join(fn) + '\n')
        run('lib.exe', '/nologo', '/def:msvcrt.def', '/machine:x64', '/out:msvcrt.lib')

CLANG = r'C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\Llvm\x64\bin\clang-cl.exe'
CSIZE = ['/nologo', '/c', '/clang:-Oz', '/Oi', '/GS-', '/Gy', '/GR-', '/Gw', '/Zl', '/fp:fast', '/Zc:threadSafeInit-', '/utf-8', '-w', '-mno-stack-arg-probe', '-fno-asynchronous-unwind-tables', '-fno-vectorize', '-fno-slp-vectorize', '-ffast-math', '-fno-math-errno', '-fmerge-all-constants', '/Gv', '-msse4.1', '/DFI=static inline']

def game(dev, clang=False):
    import shaders
    shaders.build(R, B)
    libs()
    n = 'dev' if dev else 'game'
    if not os.path.exists(f'{B}/hadal.res') or os.path.getmtime(f'{B}/hadal.res') < os.path.getmtime(f'{R}/src/hadal.rc'):
        run('rc.exe', '/nologo', '/fo', 'hadal.res', '../src/hadal.rc')
    if clang: run(CLANG, *CSIZE, *(['/DDEV'] if dev else []), '/I.', f'/Fo{n}.obj', '../src/main.cpp')
    else: run('cl.exe', *SIZE, *(['/DDEV'] if dev else []), '/I.', f'/Fo{n}.obj', '../src/main.cpp')
    run('link.exe', '/nologo', '/NODEFAULTLIB', '/ENTRY:start', '/SUBSYSTEM:WINDOWS', '/FIXED', '/DYNAMICBASE:NO', '/BASE:0x140000000', '/OPT:REF,ICF', '/INCREMENTAL:NO',
        '/MANIFEST:NO', '/STACK:2097152,262144', '/EMITTOOLVERSIONINFO:NO', '/EMITPOGOPHASEINFO', f'/MAP:{n}.map', f'/OUT:{n}.exe', f'{n}.obj', 'hadal.res', 'msvcrt.lib', 'kernel32.lib', 'user32.lib', 'gdi32.lib', 'opengl32.lib', 'winmm.lib', 'ole32.lib')

def release(opt):
    game(False, 'msvc' not in sys.argv)
    for n in ('stub', 'boot'):
        run(CLANG, '/nologo', '/c', '/clang:-Oz', '/DSTUB', '-fno-builtin', '/GS-', '/Zl', '/fp:precise', '-ffp-contract=off', '-w', '-mno-stack-arg-probe', '-fno-asynchronous-unwind-tables', '-fno-vectorize', '-fno-slp-vectorize', '/Gy', f'/Fo{n}.obj', f'../packer/{n}.cpp')
        run('link.exe', '/nologo', '/NODEFAULTLIB', '/ENTRY:start', '/SUBSYSTEM:WINDOWS', '/FIXED', '/DYNAMICBASE:NO', '/BASE:0x180000000', '/OPT:REF,ICF', '/INCREMENTAL:NO', '/MERGE:.rdata=.text', '/MERGE:.data=.text', '/SECTION:.text,ERW', '/IGNORE:4254',
            '/EMITTOOLVERSIONINFO:NO', '/EMITPOGOPHASEINFO', f'/OUT:{n}.exe', f'{n}.obj')
    run('cl.exe', '/nologo', '/O2', '/EHsc', '/MT', '/fp:precise', '/W3', '/wd4244', '/wd4390', '/Fopack.obj', '/Fepack.exe', '../packer/pack.cpp')
    return run(f'{B}\\pack.exe', 'game.exe', 'stub.exe', '../HADAL.exe', '../packer/masks.txt', '-', 'boot.exe', *(['-opt', str(opt)] if opt else []), ok=(0, 2))

if __name__ == '__main__':
    sys.path.insert(0, R)
    if sys.argv[1:2] == ['release']: sys.exit(release(int(sys.argv[sys.argv.index('-opt') + 1]) if '-opt' in sys.argv else 0))
    game(True, 'msvc' not in sys.argv)
