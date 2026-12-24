# Copyright (C) 2026 Enkrid
#
# Under the GNU Affero General Public License, version 3 only: see license.
import os
import shutil
import subprocess
import sys
from pathlib import Path

NAMES = ('TMP', 'TEMP', 'TMPDIR', 'ZIG_GLOBAL_CACHE_DIR', 'ZIG_LOCAL_CACHE_DIR')
CACHED = '    os.environ.update(caches_of(config, args.root, given))\n'
READER = ('import argparse, os, sys; from pathlib import Path; sys.path.insert(0, sys.argv[1]); import build\n'
          'names = ("ZIG_GLOBAL_CACHE_DIR", "ZIG_LOCAL_CACHE_DIR")\n'
          'os.environ.update(dict.fromkeys(names, ""))\n'
          'args = argparse.Namespace(root=Path(sys.argv[2]), target=None, debug=False, out=None, set=[], part=None,\n'
          '                          toolchain=False)\n'
          'try:\n    build.prepared(args)\nexcept SystemExit:\n    pass\n'
          '[print(name, os.environ.get(name, "")) for name in names]')


def made(root, home, cut):
    tree, user = home / 'tree', home / 'user'
    tools = tree / '.toolchain' / 'tools'
    user.mkdir(parents=True)
    shutil.copytree(root / '.toolchain' / 'tools', tools, ignore=shutil.ignore_patterns('__pycache__'))
    shutil.copy(root / '.toolchain' / 'toolchain.toml', tree / '.toolchain' / 'toolchain.toml')
    text = (tools / 'build.py').read_text(encoding='utf-8')
    if CACHED not in text:
        sys.exit('child_env: build.py has no %r' % CACHED)
    if cut:
        (tools / 'build.py').write_text(text.replace(CACHED, '', 1), encoding='utf-8', newline='\n')
    return tree, user


def users(user):
    env = {name: value for name, value in os.environ.items() if name != 'MC23T_LOCKS'}
    env.update(dict.fromkeys(NAMES[:3], str(user)), ZIG_GLOBAL_CACHE_DIR=str(user / 'zig-global'),
               ZIG_LOCAL_CACHE_DIR=str(user / 'zig-local'), HOME=str(user), USERPROFILE=str(user),
               LOCALAPPDATA=str(user / 'AppData' / 'Local'))
    env.pop('XDG_CACHE_HOME', None)
    return env


def answer(root, home, line):
    tree, user = made(root, home, line.split()[-1] == 'cut')
    folder = home / 'shared-cache'
    (tree / '.toolchain' / 'config').mkdir()
    (tree / '.toolchain' / 'config' / 'toolchain.local.toml').write_text(
        '[build]\nzig_global_cache = "%s"\n' % folder.as_posix(), encoding='utf-8', newline='\n')
    out = subprocess.run([sys.executable, '-I', '-c', READER, str(tree / '.toolchain' / 'tools'), str(root)],
                         env=users(user), cwd=root, capture_output=True, text=True, errors='replace').stdout
    said = dict(line.split(' ', 1) for line in out.splitlines() if ' ' in line)
    seen = [(root / said.get(name, '')).resolve() for name in NAMES[3:]]
    good = folder.is_dir() and seen[0] == folder.resolve() \
        and seen[1].is_relative_to((tree / 'build' / 'zig-cache' / 'local').resolve())
    return ('the global zig cache through build is the folder of the local file, and the local cache stays in the '
            'tree: %s' % ('yes' if good else 'no'))


def main():
    root, case = Path(sys.argv[1]), Path(sys.argv[2])
    for number, line in enumerate(sys.stdin):
        print('row %d:' % (number + 1), flush=True)
        print(answer(root, case / str(number), line), flush=True)
        print('row %d done' % (number + 1), flush=True)


if __name__ == '__main__':
    main()
