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
    if current.get('shortcut_p95_ms', 0) >= 1:
        failures.append('shortcut_p95_ms')
    if current.get('cached_completion_p95_ms', 0) >= 20:
        failures.append('cached_completion_p95_ms')
    return failures


def environment(tmp, workload):
    root = Path(tmp)
    # The app creates madedit-nova/ below the runtime directory. Keep
    # it separate from the executable of the same name.
    (root / 'run').mkdir(mode=0o700)
    # GTK needs its data, but the application must never see an installed
    # madedit-nova/syntax alongside the snapshot, even under a duplicate title.
    share = root / 'system/share'
    share.mkdir(parents=True)
    for name in ('glib-2.0', 'icons', 'mime', 'themes'):
        source = Path('/usr/share') / name
        if source.is_dir():
            (share / name).symlink_to(source)
    env = {key: value for key, value in os.environ.items() if not key.startswith('GIT_')}
    env.update(HOME=tmp, XDG_CONFIG_HOME=tmp + '/config', XDG_DATA_HOME=tmp + '/data',
               XDG_STATE_HOME=tmp + '/state', XDG_CACHE_HOME=tmp + '/cache', XDG_RUNTIME_DIR=tmp + '/run',
               XDG_CONFIG_DIRS=tmp + '/system/config', XDG_DATA_DIRS=str(share), GIT_CONFIG_NOSYSTEM='1',
               GDK_BACKEND='x11', NO_AT_BRIDGE='1', LC_ALL='C.UTF-8',
               MADEDIT_BENCHMARK=workload)
    return env


def sample(binary, workload='startup'):
    with TemporaryDirectory(prefix='md-perf-') as tmp:
        root = Path(tmp)
        shutil.copy(binary, root / 'madedit-nova')
        (root / 'syntax').symlink_to(Path(__file__).resolve().parents[1] / 'syntax')
        if workload == 'full':
            (root / 'tree').mkdir()
            for i in range(10000):
                (root / 'tree' / ('f%d.txt' % i)).touch()
            with (root / 'sample.txt').open('w') as stream:
                for i in range(4001):
                    line = 'var%d = value_%d + beta * gamma ' % (i % 100, i % 100)
                    stream.write(line.ljust(63) + '\n')
        env = environment(tmp, workload)
        if workload == 'external':
            (root / 'selection.txt').write_bytes((b'x' * 63 + b'\n') * 2048)
        elif workload not in ('startup', 'full'):
            folder = root / 'features'
            folder.mkdir()
            for i in range(1000):
                body = 'void test%d() {\n  return;\n}\n' if workload == 'fold' else 'void test%d() {}\n'
                (folder / ('sample%d.cpp' % i)).write_text(body % i)
            if workload == 'minimap':
                (folder / 'sample0.cpp').write_text('int value = 42; // sample\n' * 4001)
            if workload == 'build':
                (root / 'bench.mad-project').write_text('[Folders]\napp=features\n[Build]\nCommand=cat output.txt\n')
                (root / 'output.txt').write_text('features/sample0.cpp:1:2: error: fixture\n' * 8192)
            if workload == 'git':
                subprocess.run(['git', 'init', '-q'], env=env, cwd=folder, check=True)
        result = subprocess.run(['./madedit-nova'], env=env, cwd=tmp, check=True,
                                stdout=subprocess.PIPE, timeout=60, universal_newlines=True)
        return {k: float(v) for k, v in (line.split() for line in result.stdout.splitlines())}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('build', type=Path, nargs='?')
    parser.add_argument('--baseline', type=Path)
    parser.add_argument('--features', action='store_true',
                        help='sample each implemented feature in isolation (requires Git)')
    parser.add_argument('--self-test', action='store_true')
    args = parser.parse_args()
    if args.self_test:
        values = dict.fromkeys(list(LIMITS) + ['startup_ms'], 100)
        assert not regressions(values, values)
        assert not regressions(values, dict(values, shortcut_p95_ms=0.99))
        assert regressions(values, dict(values, shortcut_p95_ms=1)) == ['shortcut_p95_ms']
        assert not regressions(values, dict(values, cached_completion_p95_ms=19.99))
        assert regressions(values, dict(values, cached_completion_p95_ms=20)) == ['cached_completion_p95_ms']
        for key in values:
            assert regressions(values, dict(values, **{key: 120})) == [key]
        return 0
    if not args.build:
        parser.error('specify a build directory')
    exe = args.build / 'madedit-performance'
    if args.features:
        print(json.dumps({feature: sample(exe, feature) for feature in ('watch', 'index', 'git', 'diff', 'live', 'cross', 'fold', 'recovery', 'minimap', 'build', 'external')},
                         indent=2, sort_keys=True))
        return 0
    first = sample(exe)['startup_ms']
    starts = [sample(exe)['startup_ms'] for _ in range(8)]
    data = sample(exe, 'full')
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
