# Copyright (C) 2026 Enkrid
#
# Under the GNU Affero General Public License, version 3 only: see license.
import contextlib
import hashlib
import os
import subprocess
import tempfile
import time

# The store of the texts of zig cc -E, for the key rule and the shape rule. It keeps each text in the build folder,
# so each world of --break and each later run reads it. The worlds start at the same time, so 1 of them makes a text and
# the others wait for it.


def opened(zig, folder, clean=lambda text: text):
    # clean gives the part of a text that the rule reads. The store keeps the whole text. env gives zig a short PATH.
    import locks
    from shared import zig_env
    version = subprocess.run([zig, 'version'], capture_output=True, text=True).stdout.strip()
    folder.mkdir(parents=True, exist_ok=True)
    return {'zig': zig, 'version': version, 'folder': folder, 'clean': clean, 'env': zig_env, 'locks': locks, 'ran': 0,
            'read': 0}


def home_forms(home):
    # The place of the job in a text: with each backslash doubled, as in a line marker of Windows, as it is, and
    # with forward slashes. Each form has a mark of its own.
    return [(str(home).replace('\\', '\\\\'), '<home\\>'), (str(home), '<home>'), (home.as_posix(), '<home/>')]


def inputs_digest(store, home, words):
    # The text of zig cc -E depends only on the zig, the command, and the paths and bytes of the files of the job.
    # The kept trees of the modes are under trees, and zig never reads them. The command and each file hold the place
    # of the job as a mark, as a text does, so 2 places of 1 job give 1 digest.
    line = '\0'.join(words)
    for form, mark in home_forms(home):
        line = line.replace(form, mark)
    whole = hashlib.sha256('\0'.join([store['zig'], store['version'], line]).encode())
    for path in sorted(one for one in home.rglob('*') if one.is_file() and one.relative_to(home).parts[0] != 'trees'):
        data = path.read_bytes()
        for form, mark in home_forms(home):
            data = data.replace(form.encode(), mark.encode())
        whole.update(b'\0' + path.relative_to(home).as_posix().encode() + b'\0' + data)
    return whole.hexdigest()


def read_text(path):
    # On Windows, a text that another world replaces at this moment cannot be opened: the caller then runs zig.
    try:
        return path.read_text(encoding='utf-8')
    except (FileNotFoundError, PermissionError):
        return None


@contextlib.contextmanager
def held(store, path):
    # The system gives the lock of a stopped world back at once. Texts whose digests start in the same way share 1
    # lock file, so the store holds at most 256 of them.
    locks = store['locks']
    handle, taken = locks.opened(path.name[:2], store['folder']), False
    try:
        while not taken:
            taken = locks.took(handle)
            time.sleep(0 if taken else 0.02)
        yield
    finally:
        locks.gave(handle) if taken else os.close(handle)


def stored(store, home, words, argv):
    # words is the command of the digest, and argv is the command of zig. A text holds the place of the job as a
    # mark, so 2 places of 1 job give 1 text. The local cache of zig is outside the home, so the files of the home
    # are only the files of the job.
    path = store['folder'] / (inputs_digest(store, home, words) + '.txt')
    text = read_text(path)
    if text is None:
        with held(store, path):
            text = read_text(path)
            if text is None:
                return made(store, home, path, argv)
    for form, mark in reversed(home_forms(home)):
        text = text.replace(mark, form)
    return store['clean'](text), 'read'


def made(store, home, path, argv):
    done = subprocess.run([store['zig'], 'cc'] + argv, cwd=home, capture_output=True, text=True,
                          env=store['env'](ZIG_LOCAL_CACHE_DIR=str(store['folder'].parent / 'zig-cache')))
    # A failed run of zig is a fault of the row, and the store keeps no text of it.
    if done.returncode != 0:
        return 'error: ' + done.stderr, 'ran'
    kept = done.stdout
    for form, mark in home_forms(home):
        kept = kept.replace(form, mark)
    with tempfile.NamedTemporaryFile('w', encoding='utf-8', dir=store['folder'], suffix='.part', delete=False) as out:
        out.write(kept)
    try:
        os.replace(out.name, path)
    except PermissionError:
        os.unlink(out.name)
    return store['clean'](done.stdout), 'ran'
