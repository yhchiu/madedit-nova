"""Paired measurements for isolated builds of the syntax benchmark.

Run on Xvfb. A snapshot contains the benchmark binary AND its syntax directory.
No application files, paths or document contents are included in the JSON.
"""

import argparse
from contextlib import ExitStack
import hashlib
import json
from pathlib import Path
import shutil
import subprocess
import time
from tempfile import TemporaryDirectory

from performance import environment
from syntax_policy import ALPHA, ROUNDS, evaluate, validate_pair

ROOT = Path(__file__).resolve().parents[1]
OPERATIONS = ('input.start', 'undo.start', 'input.middle', 'undo.middle',
              'input.end', 'undo.end', 'parse', 'scroll', 'redraw')
NO_REPLAY = ('open', 'hex', 'tabs')
UNITS = ('ms', 'cpu_ms', 'lines', 'chars', 'new_calls', 'new_bytes')
SUMMARY = ('median', 'p95', 'max')
START_FIELDS = ('init_ms', 'ui_cpu_ms', 'read_bytes', 'major_faults', 'voluntary', 'involuntary')


def fixtures():
    def mib(n):
        row = b'const int id = 42; // sample'.ljust(63) + b'\n'
        return row * (n * 16384)

    def rows(name, text, mode='type'):
        return name, text.encode('utf-8') * 160, mode

    # IDs are stable report keys, independent of the language detected.
    return {
        'empty': ('blank.py', b'', 'open'),
        'text': rows('words.txt', 'one two three 繁中\r\n'),
        'cpp': rows('code.cpp', 'constexpr int a = 1;\n'),
        'js': rows('web.js', 'async function f() { return 1; }\n', 'newline'),
        'python': rows('script.py', 'def f(x):\n    return "繁中"  # 測試\n', 'paste'),
        'markdown': rows('doc.md', '# Sample\n~~~js\nlet x = 2;\n~~~\n', 'fence'),
        'json': rows('data.json', '{"label":"測試","ok":true}\n', 'split'),
        'yaml': rows('data.yaml', 'title: "繁中#"\r\n# comment\r\n', 'minimap'),
        'yaml_mono': rows('data.yaml', 'title: "繁中#"\r\n# comment\r\n', 'mono'),
        'tabs': rows('tabs.cpp', 'constexpr int a = 1;\n', 'tabs'),
        'typescript': rows('types.ts', 'type T = {id: number};\n'),
        'log': rows('trace.log', '12:34:56 INFO ready\n'),
        'vue': rows('view.vue', '<template><p>{{ a }}</p></template>\n<script>let a = 2;</script>\n'),
        'comment': rows('block.cpp', 'void f() {}\n', 'comment'),
        'wrap': ('wide.js', b'let a = "' + b'x' * 16384 + b'\n' + b'line\n' * 160, 'wrap'),
        'delimiters': rows('cols.csv', ',,' * 40 + '"a,b","c""d"\n'),
        'nested': rows('tags.tsx', '<A>' * 24 + '{x}' + '</A>' * 24 + '\n'),
        'medium': ('medium.cpp', mib(1), 'open'),
        'large': ('large.cpp', mib(16), 'open'),
        'disk': ('disk.cpp', mib(1), 'disk'),
        'hex': ('threshold.cpp', mib(1), 'hex'),
    }


def benchmark_id():
    # CMake embeds the driver and workload hashes into the executable. A
    # digest of the current checkout alone cannot detect an outdated build.
    sources = ('performance.cpp', 'syntax-performance.cpp')
    return 'madedit-bench:' + ':'.join(hashlib.sha256((ROOT / 'tests' / name).read_bytes()).hexdigest()
                                       for name in sources)


def binary_digest(package):
    binary = (package / 'madedit-performance').read_bytes()
    if benchmark_id().encode() + b'\0' not in binary:
        raise ValueError('compiled benchmark differs from sources, rebuild both snapshots')
    return hashlib.sha256(binary).hexdigest()


def corpus_digest(cases):
    """Bind a calibration to the ordered workload, including the runner."""
    digest = hashlib.sha256()

    def add(data):
        digest.update(len(data).to_bytes(8, 'big'))
        digest.update(data)

    add(benchmark_id().encode())
    for source in ('performance.py', 'syntax_performance.py', 'syntax_policy.py'):
        add((ROOT / 'tests' / source).read_bytes())
    add(json.dumps(OPERATIONS).encode())
    for key, (name, data, mode) in cases.items():
        add(json.dumps((key, name, mode)).encode())
        add(data)
    return digest.hexdigest()


def inventory(folder):
    definitions = sorted(folder.glob('syntax_*.syn'))
    extensions = [line for line in (folder / 'extension.list').read_text().splitlines()
                  if line.strip() and not line.lstrip().startswith('#')]
    digest = hashlib.sha256()
    for path in sorted(folder.iterdir()):
        if path.suffix in ('.syn', '.list', '.sch'):
            digest.update(path.name.encode() + b'\0' + path.read_bytes() + b'\0')
    return dict(definitions=len(definitions), extensions=len(extensions), syntax_digest=digest.hexdigest())


def snapshot(build, dest):
    if dest.exists():
        raise FileExistsError(dest)
    binary_digest(build)
    dest.mkdir(parents=True)  # Never overwrite a reference build.
    shutil.copy(build / 'madedit-performance', dest)
    shutil.copytree(ROOT / 'syntax', dest / 'syntax')


def identity(package):
    return dict(inventory(package / 'syntax'), binary_digest=binary_digest(package),
                benchmark_id=benchmark_id())


def expected_metrics(cases):
    keys = {'first_start_ms', 'startup_ms', 'startup.read_calls', 'idle.cpu_pct', 'timer_ns'}
    keys.update(phase + '.' + field for phase in ('first', 'return') for field in START_FIELDS)
    memory = ['startup']
    for key, (_, _, mode) in cases.items():
        memory.extend([key, key + '.after', key + '.closed'])
        keys.update({key + '.first_paint_ms', key + '.lookup_ms'})
        if mode != 'hex':
            keys.add(key + '.switch_ms')
        if mode == 'tabs':
            keys.update({key + '.open_group_ms', key + '.close_group_ms'})
        if mode not in NO_REPLAY:
            keys.update('.'.join((key, op, unit, summary)) for op in OPERATIONS
                        for unit in UNITS for summary in SUMMARY)
    keys.update(k + '.' + m for k in memory for m in ('rss_kib', 'process_peak_kib'))
    return keys


def install(package, root):
    shutil.copy(package / 'madedit-performance', root / 'madedit-nova')
    shutil.copytree(package / 'syntax', root / 'syntax')


def launch(root, env):
    proc = subprocess.run(['./madedit-nova'], cwd=root, env=env, check=True,
                          stdout=subprocess.PIPE, timeout=300, encoding='utf-8')
    result = {}
    for line in proc.stdout.splitlines():
        key, value = line.split(' ', 1)
        if key in result:
            raise ValueError('duplicate measurement')
        result[key] = value if key.endswith('.syntax') or key == 'benchmark_id' else float(value)
    if result.pop('benchmark_id', None) != benchmark_id():
        raise ValueError('unexpected benchmark version')
    return result


def sample(package, case=None):
    with TemporaryDirectory(prefix='md-syntax-') as tmp:
        root = Path(tmp)
        install(package, root)
        with (root / 'cases').open('w') as index:
            if case is not None:
                key, (name, data, mode) = case
                (root / name).write_bytes(data)
                if mode == 'tabs':
                    for i in range(3):
                        (root / (str(i) + name)).write_bytes(data)
                print(key, name, mode, file=index)
        result = launch(root, environment(tmp, 'syntax'))
        if case is not None and case[1][2] not in NO_REPLAY:
            # All interactive fixtures are UTF-8. Count physical text once,
            # independently of lexer output and the number of visible wraps.
            expected = sum(map(len, case[1][1].decode('utf-8').splitlines()[:16]))
            if any(result[case[0] + '.parse.chars.' + stat] != expected for stat in SUMMARY):
                raise ValueError('unexpected parser scan length for ' + case[0])
        return result


def startup_pair(packages, order, counts, *, gap=False, reuse=True, intervals=None):
    """Fresh installations on both sides, two processes per private profile.

    Only the diagnostic crossover varies the gap and profile reuse. Product
    comparisons always use adjacent starts and a genuine return launch.
    """
    with ExitStack() as stack:
        roots = [Path(stack.enter_context(TemporaryDirectory(prefix='md-start-'))) for _ in packages]
        for package, root in zip(packages, roots):
            install(package, root)

        def profiles(name):
            result = []
            for root in roots:
                path = root / name
                path.mkdir()
                result.append(environment(str(path), 'syntax-start'))
            return result

        envs = profiles('one')
        second = envs if reuse else profiles('two')
        pair = [{} for _ in packages]
        for phase, env in [('first', envs), ('return', second)]:
            starts = []
            for side in order:
                cfg = Path(env[side]['XDG_CONFIG_HOME']) / 'madedit-nova/madedit-nova.cfg'
                saved = cfg.is_file() and cfg.stat().st_size > 0
                if saved != (reuse and phase == 'return'):
                    raise ValueError('unexpected startup profile state')
                starts.append(time.monotonic())
                result = launch(roots[side], env[side])
                if result.pop('definitions') != counts[side]:
                    raise ValueError('incorrect syntax resources')
                key = 'first_start_ms' if phase == 'first' else 'startup_ms'
                pair[side][key] = result.pop('startup_ms')
                if result.keys() != set(START_FIELDS):
                    raise ValueError('unexpected startup diagnostics')
                pair[side].update({phase + '.' + k: v for k, v in result.items()})
                if gap and phase == 'first' and side == order[0]:
                    sample(packages[side])  # Reproduce the intervening idle workload.
            if intervals is not None:
                intervals[phase] = (starts[1] - starts[0]) * 1000
        return pair


def diagnostic_schedule():
    # Four rotations balance position and the preceding treatment within a
    # block. Reverse the leading side on alternate repetitions of each row.
    for block in range(16):
        for position, shift in enumerate((0, 1, 3, 2)):
            condition = (block + shift) % 4
            lead = (block // 4 + position) % 2
            yield bool(condition & 2), bool(condition & 1), (lead, 1 - lead)


def diagnose(package):
    version = identity(package)
    rows = []
    report = dict(kind='startup-diagnostic', version=version, observations=rows)
    keys = {'first_start_ms', 'startup_ms'}
    keys.update(phase + '.' + k for phase in ('first', 'return') for k in START_FIELDS)
    number = None
    try:
        for number, (gap, reuse, order) in enumerate(diagnostic_schedule(), 1):
            intervals = {}
            pair = startup_pair([package] * 2, order, [version['definitions']] * 2,
                                gap=gap, reuse=reuse, intervals=intervals)
            validate_pair(pair, keys)
            rows.append(dict(gap=gap, reuse=reuse, order=order, intervals_ms=intervals, pair=pair))
        number = None
        if version != identity(package):
            raise ValueError('snapshot changed during diagnostics')
        report['status'] = 'complete'
    except (OSError, subprocess.SubprocessError, ValueError, KeyError, KeyboardInterrupt) as error:
        report.update(status='incomplete', failure=dict(category=type(error).__name__, pair=number))
    return report


def measure_pair(packages, cases, order, startup=True):
    # Run both sides of each scenario back-to-back. A complete side can
    # take minutes, during which system load and clock speeds may change.
    counts = [inventory(p / 'syntax')['definitions'] for p in packages]
    pair = startup_pair(packages, order, counts) if startup else [{}, {}]
    # Preserve the fresh-profile RSS, read count and idle experiment, but
    # never interpose its 3.4 s wait between two measured launches.
    if startup:
        for side in order:
            data = sample(packages[side])
            data.pop('startup_ms')
            if data.pop('definitions') != counts[side] or pair[side].keys() & data.keys():
                raise ValueError('incorrect idle workload')
            pair[side].update(data)

    # VmHWM never decreases during the life of a process. Use one process
    # per scenario so neither a large document nor its caches pollute the next.
    for case in cases.items():
        for side in order:
            result = sample(packages[side], case)
            result.pop('startup_ms')
            if result.pop('definitions') != counts[side] or pair[side].keys() & result.keys():
                raise ValueError('inconsistent or duplicated case')
            pair[side].update(result)
    languages = []
    keys = expected_metrics(cases)
    if not startup:
        keys -= expected_metrics({})
    for data in pair:
        titles = {key: data.pop(key + '.syntax') for key in cases}
        if not all(titles.values()) or set(data) != keys:
            raise ValueError('missing language or unexpected measurements')
        languages.append(titles)
    return languages, pair


def margins(cases):
    """Relative fraction and absolute floor, in the endpoint's native units."""
    limits = {'first_start_ms': (.03, 3), 'startup_ms': (.03, 3),
              'startup.rss_kib': (0, 1024), 'idle.cpu_pct': (0, .2)}
    for key, (_, data, mode) in cases.items():
        limits[key + '.first_paint_ms'] = (.03, 5)
        if len(data) >= 1024 * 1024:
            limits[key + '.closed.process_peak_kib'] = (.02, 0)
        if mode not in NO_REPLAY:
            limits[key + '.parse.ms.median'] = (.03, 0)
            for op in OPERATIONS:
                if op != 'parse':
                    limits[key + '.' + op + '.ms.p95'] = (.03, .5)
    return limits


def groups(cases):
    # Complete the cheap startup/open group before the interactive groups.
    yield True, {k: v for k, v in cases.items() if v[2] in NO_REPLAY}
    for key, case in cases.items():
        if case[2] not in NO_REPLAY:
            yield False, {key: case}


def group_metrics(startup, subset):
    keys = expected_metrics(subset)
    if not startup:
        keys -= expected_metrics({})
    limits = {k: v for k, v in margins(subset).items() if k in keys}
    return keys, limits


def check_languages(languages, subset, same_build):
    if (len(languages) != 2 or
            any(t.keys() != subset.keys() or not all(t.values()) for t in languages) or
            (same_build and languages[0] != languages[1])):
        raise ValueError('missing or inconsistent language detection')


def assess(group, startup, subset, family_size, same_build):
    keys, limits = group_metrics(startup, subset)
    counts = {k: data.count(b'\n') for k, (_, data, _) in subset.items()
              if k in ('text', 'cpp', 'disk') and data.count(b'\n') >= 100}
    if group['cases'] != list(subset):
        raise ValueError('unexpected cases')
    check_languages(group['languages'], subset, same_build)
    pairs = group['pairs']
    results = [evaluate(pairs, keys, limits, family_size, counts)]
    if same_build:
        results.append(evaluate([(b, a) for a, b in pairs], keys, limits, family_size, counts))
    return results


def collect(packages, startup, subset, group, same_build, original, candidate_titles):
    keys, limits = group_metrics(startup, subset)
    relative_only = [k for k, (_, floor) in limits.items() if not floor]
    for n in range(ROUNDS):
        titles, pair = measure_pair(packages, subset, (0, 1) if n % 2 == 0 else (1, 0), startup)
        validate_pair(pair, keys)
        for baseline in pair if same_build else pair[:1]:
            if any(baseline[key] <= 0 for key in relative_only):
                raise ValueError('missing positive baseline scale')
        check_languages(titles, subset, same_build)
        if original is not None and any(titles[0][k] != original[k] for k in subset):
            raise ValueError('reference language changed')
        if candidate_titles is not None and candidate_titles != titles[1]:
            raise ValueError('candidate language changed between comparisons')
        if group['languages'] is not None and group['languages'] != titles:
            raise ValueError('inconsistent language detection')
        group['languages'] = titles
        group['pairs'].append(pair)


def family(cases, directions):
    # A positive-change test for each measured key and a second test for
    # exceeding the material limit on each primary endpoint.
    return directions * (len(expected_metrics(cases)) + len(margins(cases)))


def verdict(results):
    states = {item['status'] for item in results}
    return 'stop' if 'stop' in states else 'uncertain' if 'uncertain' in states else 'pass'


def audit(report, cases):
    """Recompute A/A evidence. A partial run is never a usable calibration."""
    versions = report['versions']
    if ('failure' in report or report['kind'] != 'calibration' or report.get('corpus_digest') != corpus_digest(cases)
            or len(versions) != 2 or versions[0] != versions[1]
            or versions[0].get('benchmark_id') != benchmark_id()
            or report['planned_cases'] != list(cases) or report['family_size'] != family(cases, 2)
            or report['rounds'] != ROUNDS or report['alpha'] != ALPHA):
        raise ValueError('invalid same-build reference')
    schedule = list(groups(cases))
    data = report['groups']
    if not 0 < len(data) <= len(schedule):
        raise ValueError('unexpected calibration groups')
    results = []
    for group, (startup, subset) in zip(data, schedule):
        if verdict(results) != 'pass' or group['reference'] != 'initial':
            raise ValueError('unexpected group after stop')
        recomputed = assess(group, startup, subset, family(cases, 2), True)
        if group['results'] != recomputed:
            raise ValueError('stored results differ from paired evidence')
        results.extend(recomputed)
    status = verdict(results)
    if status != report['status'] or (status == 'pass' and len(data) != len(schedule)):
        raise ValueError('incomplete or inconsistent calibration')
    return dict(status=status, completed_groups=len(data), planned_groups=len(schedule),
                uncertain=[r['uncertain'] for r in results if r['uncertain']],
                material=[r['material'] for r in results if r['material']],
                rescans=[r['rescans'] for r in results if r['rescans']])


def run(initial, previous=None, candidate=None, calibration=None, include=None):
    cases = fixtures()
    same = candidate is None
    if same:
        if previous is not None or calibration is not None or include is not None:
            raise ValueError('calibration requires the full matrix')
        packages = [initial, initial]
    else:
        if previous is None or calibration is None:
            raise ValueError('both baselines and a calibration are required')
        packages = [initial, previous, candidate]
    versions = [identity(p) for p in packages]
    references = [(0, 'initial')]
    original = None
    if not same:
        if (versions[0] != calibration['versions'][0] or audit(calibration, cases)['status'] != 'pass'):
            raise ValueError('unverified calibration, stop before comparing products')
        original = {k: v for g in calibration['groups'] for k, v in g['languages'][0].items()}
        if versions[1] != versions[0]:
            references.append((1, 'previous'))
        if include is not None:
            if not include or not set(include) <= cases.keys():
                raise ValueError('empty or unknown workload selection')
            cases = {k: v for k, v in cases.items() if k in include or k in ('text', 'cpp')}

    digest = corpus_digest(cases)
    total = family(cases, 2 if same else len(references))
    report = dict(kind='calibration' if same else 'comparison', versions=versions,
                  corpus_digest=digest, rounds=ROUNDS, alpha=ALPHA, groups=[],
                  planned_cases=list(cases), family_size=total)
    try:
        for number, (startup, subset) in enumerate(groups(cases), 1):
            outcomes = []
            candidate_titles = None
            for index, name in references:
                group = dict(cases=list(subset), reference=name, languages=None, pairs=[])
                report['groups'].append(group)
                collect([packages[index], packages[-1]], startup, subset, group, same,
                        original if index == 0 else None, candidate_titles)
                candidate_titles = group['languages'][1]
                group['results'] = assess(group, startup, subset, total, same)
                outcomes.extend(group['results'])
            report['status'] = verdict(outcomes)
            if report['status'] != 'pass':
                break
        if versions != [identity(p) for p in packages] or digest != corpus_digest(cases):
            raise ValueError('snapshot changed during comparison')
        if same:
            audit(report, cases)
    except (OSError, subprocess.SubprocessError, ValueError, KeyError, KeyboardInterrupt) as error:
        # Keep completed comparisons and validated pairs. Never persist the
        # exception text, which may contain commands or environment paths.
        completed = len(group['pairs'])
        report.update(status='incomplete',
                      failure=dict(category=type(error).__name__, reference=name, group=number,
                                   pair=completed + 1 if completed < ROUNDS else None))
    return report


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    commands = parser.add_subparsers(dest='command', required=True)
    save = commands.add_parser('snapshot')
    save.add_argument('build', type=Path)
    save.add_argument('destination', type=Path)
    check = commands.add_parser('audit')
    check.add_argument('report', type=Path)
    for name in ('diagnose', 'calibrate', 'compare'):
        cmd = commands.add_parser(name)
        cmd.add_argument('initial', type=Path)
        if name == 'compare':
            cmd.add_argument('previous', type=Path)
            cmd.add_argument('candidate', type=Path)
            cmd.add_argument('calibration', type=Path)
            cmd.add_argument('--cases', nargs='+', help='preselected risk scope, default full matrix')
        cmd.add_argument('output', type=Path)
    args = parser.parse_args()
    if args.command == 'snapshot':
        snapshot(args.build, args.destination)
        return 0
    if args.command == 'audit':
        result = audit(json.loads(args.report.read_text()), fixtures())
        print(json.dumps(result, indent=2))
        return int(result['status'] != 'pass')
    if args.output.exists():
        parser.error('choose a new report path')
    if args.command == 'diagnose':
        report = diagnose(args.initial)
    elif args.command == 'calibrate':
        report = run(args.initial)
    else:
        report = run(args.initial, args.previous, args.candidate,
                     json.loads(args.calibration.read_text()), args.cases)
    with args.output.open('x') as stream:
        json.dump(report, stream, allow_nan=False, sort_keys=True)
    print(report['status'])
    return int(report['status'] != ('complete' if args.command == 'diagnose' else 'pass'))


if __name__ == '__main__':
    try:
        raise SystemExit(main())
    except (ValueError, KeyError) as error:
        raise SystemExit(str(error))
