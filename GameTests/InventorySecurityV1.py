"""Compile the current container methods, not a copied historical implementation.

Run from the canonical tree or the repository restore layout with Python 3.
MSVC vcvarsall.bat is required. Tests do not launch the game or contact SQL.
"""
from pathlib import Path
from tempfile import TemporaryDirectory
import argparse
import re
import subprocess

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
SOURCE = ROOT / 'Source/Program'
if not SOURCE.is_dir():
    SOURCE = ROOT / 'GameSource/Program'
NAMES = ('GetAtId', 'GetAt', 'IsEquip', 'Swap2', 'Swap')

def extract(text, name):
    match = re.search(r'(?m)^template\s*<class T>\s+[^\n]*CItemContainer<T>::'+name+r'\(', text)
    if not match:
        raise ValueError('Current implementation missing: '+name)
    start = text.index('{', match.start())
    depth = 0
    for i in range(start, len(text)):
        depth += (text[i] == '{') - (text[i] == '}')
        if depth == 0:
            return text[match.start():i+1]
    raise ValueError('Unterminated method: '+name)

def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--vcvars', type=Path, default=Path(r'C:\Program Files\Microsoft Visual Studio\2026\BuildTools\VC\Auxiliary\Build\vcvarsall.bat'))
    args = ap.parse_args()
    source = (SOURCE/'_Common/item.h').read_bytes().decode('latin1').replace('\r\n','\n')
    methods = '\n\n'.join(extract(source, name) for name in NAMES)
    harness = (HERE/'InventorySecurityV1.cpp.in').read_text(encoding='utf-8')
    assert harness.count('// @ACTUAL_CONTAINER_METHODS@') == 1
    with TemporaryDirectory(prefix='fv5-inventory-security-') as tmp:
        work=Path(tmp)
        (work/'fixture.cpp').write_text(harness.replace('// @ACTUAL_CONTAINER_METHODS@', methods), encoding='utf-8')
        for arch in ('x86','x64'):
            command=(f'call "{args.vcvars}" {arch} >nul && cl /nologo /EHsc /std:c++17 /O2 /D__XDUALEQUIP '
                     f'/I"{SOURCE / "WorldServer"}" fixture.cpp /Fo"{arch}.obj" /Fe"{arch}.exe" && {arch}.exe')
            # A batch file avoids cmd.exe's backslash-quote interpretation of a
            # Python-created Windows argument containing quoted executable paths.
            (work/'run.cmd').write_text('@echo off\n'+command+'\nexit /b %errorlevel%\n',encoding='ascii')
            result=subprocess.run(['cmd.exe','/d','/c','run.cmd'],cwd=work,capture_output=True,text=True)
            print(arch, result.stdout.strip(), flush=True)
            if result.returncode:
                print(result.stderr)
                raise SystemExit(result.returncode)

if __name__=='__main__':
    main()
