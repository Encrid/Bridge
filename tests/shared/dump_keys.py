# Copyright (C) 2026 Enkrid
#
# Under the GNU Affero General Public License, version 3 only: see license.
import hashlib
import importlib
import random
import sys
from pathlib import Path

PROJECT = ('[project]\nname = "eachless"\ntargets = ["x86_64-linux-gnu", "aarch64-linux-gnu", "aarch64-macos", '
           '"x86_64-windows-gnu", "aarch64-windows-gnu"]\n')
ARTIFACT = '\n[[artifact]]\nname = "noted%d.txt"\nkind = "file"\nsources = ["src/%s"]\nflags = [%s]\n'
NOTES = ('a note', '-DNOTED=1', '-Isrc', '-o', '-fsyntax-only', 'src/f0.c')


def drawn(seed):
    draw = random.Random(seed)
    rows = [(number, 'f%d.%s' % (number, draw.choice(('c', 'txt'))), draw.sample(NOTES, draw.randrange(len(NOTES))))
            for number in range(draw.randint(1, 4))]
    return PROJECT + ''.join(ARTIFACT % (number, name, ', '.join('"%s"' % note for note in notes))
                             for number, name, notes in rows), [name for _, name, _ in rows]


def jobs_of(rewrite, project, text, sources, broken):
    (project / '.toolchain').mkdir(parents=True)
    (project / 'src').mkdir()
    (project / '.toolchain' / 'project.toml').write_text(text, encoding='utf-8')
    for name in sources:
        (project / 'src' / name).write_text('int one(void) { return 1; }\n', encoding='utf-8')
    tools = importlib.import_module('shared')
    build = rewrite.build
    planned = build.planned
    if broken:
        build.planned = lambda config, values, artifact: (lambda kind, mine: (dict(kind, each={}), mine))(
            *planned(config, values, artifact))
    saved = sys.argv
    sys.argv = ['test.py', '--root', str(project)]
    try:
        config, values = build.ready(tools.arguments(), True)
        return ['%s has a job' % source for source, _ in rewrite.dump_jobs(config, values)]
    except (Exception, SystemExit) as error:
        return ['it stops: %s' % error]
    finally:
        sys.argv, build.planned = saved, planned


def eachless(rewrite, home, seeds, broken):
    made = [(seed, *drawn(seed)) for seed in seeds]
    wrong = ['seed %d: %s' % (seed, fault) for seed, text, sources in made
             for fault in jobs_of(rewrite, home / str(seed), text, sources, broken)]
    print('inputs: ' + ' '.join(hashlib.sha256(text.encode()).hexdigest()[:16] for _, text, _ in made), flush=True)
    return '\n'.join(wrong + ['a kind with no step each gives no dump job: %s' % ('no' if wrong else 'yes')])


def main():
    root, case = Path(sys.argv[1]), Path(sys.argv[2])
    seeds = [int(one) for one in Path(sys.argv[3]).read_text(encoding='utf-8').split()]
    sys.path.insert(0, str(root / '.toolchain' / 'tools'))
    rewrite = importlib.import_module('rewrite')
    for number, line in enumerate(sys.stdin):
        kind, *rest = line.split()
        print('row %d:' % (number + 1), flush=True)
        print(eachless(rewrite, case / str(number), seeds, bool(rest)), flush=True)
        print('row %d done' % (number + 1), flush=True)


if __name__ == '__main__':
    main()
