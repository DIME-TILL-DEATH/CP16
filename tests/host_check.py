"""Build selected unmodified firmware functions with host peripherals."""
from pathlib import Path
import subprocess
import tempfile

app = Path(__file__).resolve().parents[1] / 'cp16/src/application'


def part(path, first, after):
    source = (app / path).read_text()
    start = source.index(first)
    return source[start:source.index(after, start)]


def check(*parts, flags=()):
    header = """
#include <cassert>
#include <cstdint>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <algorithm>
namespace kgp_sdk_libc = std;
namespace std {using emb_string = string;}
using std::emb_string;
#define __CCM_BSS__
void __DMB() {}
"""
    with tempfile.TemporaryDirectory() as work:
        d = Path(work)
        for file in ['appdefs.h', 'console.h', 'vdt/vdt.h']:
            (d / file).parent.mkdir(exist_ok=True)
            (d / file).touch()
        exe = d / 'test'
        subprocess.run(['g++', '-std=c++17', '-O2', '-fsanitize=undefined',
                        '-fno-sanitize-recover=all', '-I', d, '-I', app,
                        '-I', app / '../include', *flags, '-x', 'c++', '-', '-o', exe],
                       input='\n'.join([header, *parts]), text=True, check=True)
        subprocess.run([exe], check=True, timeout=10)
