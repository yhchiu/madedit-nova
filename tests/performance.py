"""Run the optional madedit-performance target on an isolated X11 display."""

import argparse
import json
import os
from pathlib import Path
import shutil
from statistics import median
import subprocess
from tempfile import TemporaryDirectory

LIMITS = dict(rss_mib=10, idle_cpu_pct=1, edit_p95_ms=2)
WORK = ['scan_10000_ms', 'complete_4001_ms', 'save_16mib_ms']


def regressions(base, current):
    failures = [key for key, delta in LIMITS.items() if current[key] - base[key] >= delta]
    if current['startup_ms'] >= 1.05 * base['startup_ms']:
        failures.append('startup_ms')
    return failures


def sample(binary, full):
    with TemporaryDirectory(prefix='md-perf-') as tmp:
        root = Path(tmp)
        shutil.copy(binary, root / 'madedit')
        (root / 'syntax').symlink_to(Path(__file__).resolve().parents[1] / 'syntax')
        if full:
            (root / 'tree').mkdir()
            for i in range(10000):
                (root / 'tree' / ('f%d.txt' % i)).touch()
            with (root / 'sample.txt').open('w') as stream:
                for i in range(4001):
                    line = 'var%d = value_%d + beta * gamma ' % (i % 100, i % 100)
                    stream.write(line.ljust(63) + '\n')
        env = dict(os.environ, HOME=tmp, XDG_CONFIG_HOME=tmp, XDG_DATA_HOME=tmp,
                   GDK_BACKEND='x11', NO_AT_BRIDGE='1', LC_ALL='C.UTF-8',
                   MADEDIT_BENCHMARK='full' if full else 'startup')
        result = subprocess.run(['./madedit'], env=env, cwd=tmp, check=True,
                                stdout=subprocess.PIPE, timeout=60, universal_newlines=True)
        return {k: float(v) for k, v in (line.split() for line in result.stdout.splitlines())}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('build', type=Path, nargs='?')
    parser.add_argument('--baseline', type=Path)
    parser.add_argument('--self-test', action='store_true')
    args = parser.parse_args()
    if args.self_test:
        values = dict.fromkeys(list(LIMITS) + ['startup_ms'], 100)
        assert not regressions(values, values)
        for key in values:
            assert regressions(values, dict(values, **{key: 120})) == [key]
        return 0
    if not args.build:
        parser.error('specify a build directory')
    exe = args.build / 'madedit-performance'
    first = sample(exe, False)['startup_ms']
    starts = [sample(exe, False)['startup_ms'] for _ in range(8)]
    data = sample(exe, True)
    starts.append(data['startup_ms'])
    data.update(first_start_ms=first, startup_ms=median(starts))
    report = dict(metrics=data)
    if args.baseline:
        base = json.loads(args.baseline.read_text())['metrics']
        report.update(regressions=regressions(base, data),
                      change_pct={k: round(100 * (data[k] / base[k] - 1), 2)
                                  for k in WORK + ['startup_ms']})
    print(json.dumps(report, indent=2, sort_keys=True))
    return int(bool(report.get('regressions')))


if __name__ == '__main__':
    raise SystemExit(main())
