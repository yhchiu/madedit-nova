import json
import math
import os
from pathlib import Path
import shutil
import subprocess
import sys
from tempfile import TemporaryDirectory
import unittest
from unittest.mock import patch
from copy import deepcopy

from performance import environment
import syntax_performance as bench
from syntax_performance import fixtures, inventory, ROOT, snapshot
import syntax_policy as policy
import syntax_milestone as milestone



class Milestones(unittest.TestCase):
    def setUp(self):
        self.cases = {'text': ('words.txt', b'a\n' * 160, 'type'),
                      'cpp': ('code.cpp', b'b\n' * 160, 'type'),
                      'disk': ('disk.cpp', b'c\n' * 160, 'disk')}
        self.report = dict(kind='observation', corpus=bench.corpus_digest(self.cases),
                           languages=dict.fromkeys(self.cases, 'test'),
                           measurements=dict.fromkeys(bench.expected_metrics(self.cases), 1))

    def test_differences_and_zero_initial(self):
        import csv
        from io import StringIO
        reports = []
        for value in (0, 2, 1, 5):
            report = deepcopy(self.report)
            report['measurements']['first_start_ms'] = value
            reports.append(report)
        stream = StringIO()
        with patch.object(milestone, 'cases', return_value=self.cases):
            milestone.compare(reports, stream)
        row = next(r for r in csv.reader(stream.getvalue().splitlines()) if r[0] == 'first_start_ms')
        self.assertEqual(list(map(float, row[1:])), [1, 0, 2, 1, 5, 2, -1, 4, 1, 5])

    def test_require_distinct_matching_snapshots(self):
        with TemporaryDirectory() as folder, patch.object(bench, 'identity', side_effect=lambda p: p.name):
            paths = [Path(folder) / (stage + '.json') for stage in ('01', '14', '19', '25')]
            for path in paths:
                path.write_text(json.dumps(dict(self.report, version=path.stem)))
            self.assertEqual(len(milestone.load_reports(paths)), 4)
            for wrong in ([paths[0]] * 4, paths[::-1]):
                with self.assertRaises(ValueError):
                    milestone.load_reports(wrong)
            for wrong in (self.report, dict(self.report, version='19')):
                paths[3].write_text(json.dumps(wrong))
                with self.assertRaises(ValueError):
                    milestone.load_reports(paths)

    def test_reject_mismatched_workload_or_invalid_measurements(self):
        for changed in (dict(corpus='other'), dict(kind='calibration'), dict(languages={})):
            with self.assertRaises(ValueError):
                milestone.validate(dict(self.report, **changed), self.cases)
        for value in (math.nan, -1, 160):
            self.report['measurements']['text.input.start.lines.max'] = value
            with self.assertRaises(ValueError):
                milestone.validate(self.report, self.cases)
        self.report['measurements'].pop('text.input.start.lines.max')
        with self.assertRaises(ValueError):
            milestone.validate(self.report, self.cases)


class Comparison(unittest.TestCase):
    def setUp(self):
        self.ui = 'text.input.start.ms.p95'
        self.base = {self.ui: 10, 'startup.rss_kib': 50000, 'text.scroll.chars.max': 100}
        self.limits = {self.ui: (.03, .5), 'startup.rss_kib': (0, 1024)}
        self.pairs = [(dict(self.base), dict(self.base)) for _ in range(48)]

    def evaluate(self):
        return policy.evaluate(self.pairs, self.base.keys(), self.limits)

    def test_exact_bounds(self):
        self.assertAlmostEqual(policy.tail(31), .02973168762688516)
        self.assertGreater(policy.tail(30), .05)
        for _, right in self.pairs[:17]:
            right[self.ui] += 2
        result = self.evaluate()
        self.assertEqual(result['status'], 'pass')
        self.assertEqual(result['primary'][self.ui]['upper_excess'], -.5)
        self.pairs[17][1][self.ui] += 2
        self.assertEqual(self.evaluate()['status'], 'uncertain')

    def test_positive_submaterial_shift_is_tracked(self):
        for _, right in self.pairs:
            right[self.ui] += .1
        result = self.evaluate()
        self.assertEqual(result['status'], 'pass')
        self.assertIn(self.ui, result['tracked'])
        self.assertAlmostEqual(result['primary'][self.ui]['upper_excess'], -.4)

    def test_isolated_harm_not_offset_and_diagnostics_separate(self):
        for _, right in self.pairs:
            right['text.scroll.chars.max'] += 10
            right['startup.rss_kib'] -= 2048
        result = self.evaluate()
        self.assertEqual(result['status'], 'pass')
        self.assertIn('text.scroll.chars.max', result['tracked'])
        for _, right in self.pairs:
            right[self.ui] += .51
        self.assertEqual(self.evaluate()['status'], 'stop')

    def test_threshold_equality_and_ties(self):
        for _, right in self.pairs:
            right['startup.rss_kib'] += 1024
        self.assertEqual(self.evaluate()['status'], 'uncertain')
        for _, right in self.pairs:
            right['startup.rss_kib'] += 1
        self.assertEqual(self.evaluate()['status'], 'stop')

    def test_relative_and_absolute_limits(self):
        for left, right in self.pairs:
            left[self.ui] = 100
            right[self.ui] = 102.9
        self.assertEqual(self.evaluate()['status'], 'pass')
        for _, right in self.pairs:
            right[self.ui] = 103.1
        self.assertEqual(self.evaluate()['status'], 'stop')

    def test_decimal_tie_at_rank_31_and_all_ties(self):
        for a, b, rule in ((.020400, .021012, (.03, 0)), (.043000, .044290, (.03, 0)),
                           (.100000, .300000, (0, .2))):
            for tail in ([0] * 48, [-1] * 30 + [0] + [1] * 17):
                with self.subTest(a=a, b=b, inside=tail.count(-1)):
                    pairs = [({'k': a}, {'k': round(b + offset * .000001, 6)}) for offset in tail]
                    result = policy.evaluate(pairs, {'k'}, {'k': rule})
                    self.assertEqual(result['status'], 'uncertain')
                    self.assertEqual(result['primary']['k']['upper_excess'], 0)

    def test_no_penalty_for_isolated_ties_or_signs(self):
        self.pairs[0][1]['startup.rss_kib'] += 4
        for i, (_, right) in enumerate(self.pairs):
            right[self.ui] += (-.5, .1, -.15, .15, -.15)[i % 5] + .1
        result = self.evaluate()
        self.assertEqual(result['status'], 'pass')
        self.assertEqual(result['tracked'], {})

    def test_holm(self):
        self.assertEqual(policy.holm({'a': .01, 'b': .011, 'c': .07}),
                         {'a': .03, 'b': .03, 'c': .07})
        for _, right in self.pairs[:31]:
            right[self.ui] += .6
        self.assertEqual(self.evaluate()['status'], 'uncertain')
        self.assertEqual(self.evaluate()['tracked'], {})

    def test_missing_and_invalid(self):
        for broken in ({}, dict(self.base, cpp=2), *(dict(self.base, **{self.ui: value})
                        for value in (-1, math.inf, math.nan, True))):
            pairs = deepcopy(self.pairs)
            pairs[-1] = (self.base, broken)
            with self.assertRaises(ValueError):
                policy.evaluate(pairs, self.base.keys(), self.limits)
        for short in (self.pairs[:5], self.pairs[:-1], self.pairs * 2):
            with self.assertRaises(ValueError):
                policy.evaluate(short, self.base.keys(), self.limits)

    def test_primary_selection(self):
        cases = fixtures()
        limits = bench.margins(cases)
        self.assertEqual(len(limits), 173)
        self.assertTrue(limits.keys() <= bench.expected_metrics(cases))
        self.assertEqual(limits['idle.cpu_pct'], (0, .2))
        self.assertEqual(limits['cpp.parse.ms.median'], (.03, 0))
        self.assertEqual(limits['first_start_ms'], (.03, 3))
        self.assertEqual(limits['empty.first_paint_ms'], (.03, 5))
        self.assertEqual(limits['large.closed.process_peak_kib'], (.02, 0))
        self.assertNotIn('cpp.parse.ms.p95', limits)
        self.assertNotIn('cpp.redraw.ms.max', limits)

    def test_architecture_sentinel(self):
        for _, right in self.pairs:
            right['text.input.start.lines.max'] = 160
        keys = self.base.keys() | {'text.input.start.lines.max'}
        for left, _ in self.pairs:
            left['text.input.start.lines.max'] = 1
        self.assertEqual(policy.evaluate(self.pairs, keys, self.limits,
                                        line_counts={'text': 160})['status'], 'stop')

    def test_isolation(self):
        with TemporaryDirectory() as tmp:
            root = Path(tmp)
            binary = root / 'madedit-performance'
            compiled = bench.benchmark_id().encode() + b'\0'
            binary.write_bytes(compiled)
            package = root / 'reference'
            snapshot(root, package)
            binary.write_bytes(b'changed')
            self.assertEqual((package / binary.name).read_bytes(), compiled)
            self.assertFalse((package / 'syntax').samefile(ROOT / 'syntax'))
            with self.assertRaises(FileExistsError):
                snapshot(root, package)
            env = environment(tmp, 'syntax')
            run = Path(env['XDG_RUNTIME_DIR'])
            self.assertTrue(run.is_dir() and run != root)
            self.assertEqual(run.stat().st_mode & 0o777, 0o700)
            self.assertEqual(env['XDG_DATA_DIRS'], str(root / 'system/share'))

    def test_reject_stale_compiled_workload_before_measurement(self):
        with TemporaryDirectory() as tmp:
            root = Path(tmp)
            binary = root / 'madedit-performance'
            binary.write_bytes(bench.benchmark_id().encode() + b'\0')
            package = root / 'snapshot'
            snapshot(root, package)
            with patch.object(bench, 'benchmark_id', return_value='madedit-bench:old:driver'), \
                    patch.object(bench, 'measure_pair') as measure:
                with self.assertRaisesRegex(ValueError, 'benchmark'):
                    bench.run(package)
                with self.assertRaisesRegex(ValueError, 'benchmark'):
                    snapshot(root, root / 'stale')
                measure.assert_not_called()

    def test_stale_reference_with_identical_metric_names(self):
        cases = {'text': ('words.txt', b'abc', 'type'), 'cpp': ('code.cpp', b'xyz', 'paste')}
        for changed in (dict(reversed(list(cases.items()))),
                        dict(cases, text=('words.txt', b'def', 'type')),
                        dict(cases, text=('words.txt', b'abc', 'paste')),
                        dict(cases, text=('words.js', b'abc', 'type'))):
            self.assertNotEqual(bench.corpus_digest(cases), bench.corpus_digest(changed))

    def test_distinct_workloads(self):
        cases = fixtures()
        self.assertEqual(cases['yaml'][:2], cases['yaml_mono'][:2])
        self.assertNotEqual(cases['yaml'][2], cases['yaml_mono'][2])
        keys = bench.expected_metrics(cases)
        for op in ('input.start', 'input.middle', 'input.end', 'undo.start', 'undo.middle',
                   'undo.end', 'parse', 'scroll', 'redraw'):
            self.assertIn('wrap.' + op + '.ms.p95', keys)
        self.assertIn('tabs.closed.rss_kib', keys)

    def test_independent_process_per_scenario(self):
        cases = {'large': ('large.cpp', b'xx', 'open'), 'small': ('tiny.cpp', b'x', 'open')}
        count = inventory(ROOT / 'syntax')['definitions']
        start_keys = bench.expected_metrics({})
        seen = []

        def child(package, case=None):
            side = package.name
            self.assertIsNotNone(case)
            key, fixture = case
            seen.append((side, key))
            data = dict.fromkeys(bench.expected_metrics({key: fixture}) - start_keys, 1)
            data[key + '.syntax'] = 'C/C++'
            data[key + '.process_peak_kib'] = len(fixture[1])
            return dict(data, startup_ms=1, definitions=count)

        with patch.object(bench, 'sample', child), patch.object(bench, 'inventory', return_value={'definitions': count}):
            _, pair = bench.measure_pair([Path('A'), Path('B')], cases, (1, 0), startup=False)
        self.assertEqual(seen, [('B', 'large'), ('A', 'large'), ('B', 'small'), ('A', 'small')])
        for data in pair:
            self.assertLess(data['small.process_peak_kib'], data['large.process_peak_kib'])

    def test_adjacent_first_then_same_profile_relaunch(self):
        calls = []

        def launch(root, env):
            config = Path(env['XDG_CONFIG_HOME']) / 'madedit-nova/madedit-nova.cfg'
            calls.append((root, config, config.exists()))
            config.parent.mkdir(parents=True, exist_ok=True)
            config.write_text('test')
            return dict(dict.fromkeys(bench.START_FIELDS, 1), startup_ms=len(calls), definitions=39)

        with patch.object(bench, 'install'), patch.object(bench, 'launch', launch):
            data = bench.startup_pair([ROOT, ROOT], (1, 0), [39, 39])
            self.assertEqual([x['first_start_ms'] for x in data], [2, 1])
            self.assertEqual([x['startup_ms'] for x in data], [4, 3])
        self.assertEqual([c[2] for c in calls], [False, False, True, True])
        self.assertNotEqual(calls[0][1], calls[1][1])
        self.assertEqual(calls[0][:2], calls[2][:2])
        self.assertEqual(calls[1][:2], calls[3][:2])
        self.assertTrue(all(not c[0].exists() for c in calls))

    def test_missing_profile_cannot_masquerade_as_warm(self):
        data = dict(dict.fromkeys(bench.START_FIELDS, 1), startup_ms=10, definitions=39)
        with patch.object(bench, 'install'), patch.object(bench, 'launch', side_effect=lambda *_: dict(data)):
            with self.assertRaisesRegex(ValueError, 'profile'):
                bench.startup_pair([ROOT, ROOT], (0, 1), [39, 39])

    def test_balanced_diagnostic_schedule(self):
        from collections import Counter
        rows = list(bench.diagnostic_schedule())
        self.assertEqual(len(rows), 64)
        self.assertEqual(set(Counter((gap, reuse, order) for gap, reuse, order in rows).values()), {8})
        for i in range(0, 64, 4):
            self.assertEqual(len({(gap, reuse) for gap, reuse, _ in rows[i:i + 4]}), 4)
        for i in range(4):
            self.assertEqual(set(Counter(r[:2] for r in rows[i::4]).values()), {4})

    def test_diagnostic_labels_match_observed_launches(self):
        calls = []

        def launch(root, env):
            cfg = Path(env['XDG_CONFIG_HOME']) / 'madedit-nova/madedit-nova.cfg'
            calls.append((root, cfg, cfg.exists()))
            cfg.parent.mkdir(parents=True, exist_ok=True)
            cfg.write_text('saved')
            return dict(dict.fromkeys(bench.START_FIELDS, 1), startup_ms=10, definitions=39)

        with patch.object(bench, 'identity', return_value={'definitions': 39}), \
                patch.object(bench, 'install'), patch.object(bench, 'launch', launch), \
                patch.object(bench, 'sample', side_effect=lambda _: calls.append('idle')):
            report = bench.diagnose(ROOT)
        self.assertEqual(len(report['observations']), 64)
        for row in report['observations']:
            first = calls.pop(0)
            if row['gap']:
                self.assertEqual(calls.pop(0), 'idle')
            second = calls.pop(0)
            self.assertNotEqual(first[0], second[0])
            for before in (first, second):
                after = calls.pop(0)
                self.assertFalse(before[2])
                self.assertEqual(before[0], after[0])
                self.assertEqual(before[1] == after[1], row['reuse'])
                self.assertEqual(after[2], row['reuse'])
        self.assertFalse(calls)

    def test_interrupted_diagnostics_retain_only_validated_pairs(self):
        data = dict.fromkeys(bench.START_FIELDS, 1)
        pair = [dict(first_start_ms=10, startup_ms=10,
                     **{phase + '.' + k: v for phase in ('first', 'return') for k, v in data.items()})] * 2
        with TemporaryDirectory() as tmp:
            out = Path(tmp) / 'diagnostic.json'
            with patch('builtins.print'), \
                    patch.object(sys, 'argv', ['benchmark', 'diagnose', 'reference', str(out)]), \
                    patch.object(bench, 'identity', return_value={'definitions': 39}), \
                    patch.object(bench, 'startup_pair', side_effect=[pair, subprocess.TimeoutExpired('private', 1)]):
                self.assertEqual(bench.main(), 1)
            self.assertNotIn('private', out.read_text())
            report = json.loads(out.read_text())
            self.assertEqual(report['status'], 'incomplete')
            self.assertEqual(report['failure'], {'category': 'TimeoutExpired', 'pair': 2})
            self.assertEqual([r['pair'] for r in report['observations']], [pair])

    def test_no_idle_between_measured_launches(self):
        calls = []
        def start(*args):
            calls.append('starts')
            keys = {'first_start_ms', 'startup_ms'}
            keys.update(phase + '.' + k for phase in ('first', 'return') for k in bench.START_FIELDS)
            return [dict.fromkeys(keys, 10) for _ in range(2)]

        def idle(package):
            calls.append('idle')
            return dict.fromkeys(('startup_ms', 'startup.read_calls', 'idle.cpu_pct', 'timer_ns',
                                  'startup.rss_kib', 'startup.process_peak_kib', 'definitions'), 39)

        with patch.object(bench, 'startup_pair', start), patch.object(bench, 'sample', idle), \
                patch.object(bench, 'inventory', return_value={'definitions': 39}):
            _, data = bench.measure_pair([ROOT, ROOT], {}, (0, 1))
        self.assertEqual(calls, ['starts', 'idle', 'idle'])
        self.assertEqual(data[0]['startup_ms'], 10)

    def test_resource_snapshot(self):
        self.assertGreaterEqual(inventory(ROOT / 'syntax')['definitions'], 39)
        self.assertGreaterEqual(inventory(ROOT / 'syntax')['extensions'], 89)
        cases = fixtures()
        self.assertTrue({'text', 'cpp', 'js', 'python', 'markdown', 'json', 'yaml',
                         'typescript', 'log', 'vue', 'disk', 'hex'} <= cases.keys())
        self.assertEqual(len(cases['large'][1]), 16 * 1024 * 1024)


class Protocol(unittest.TestCase):
    def setUp(self):
        self.cases = {'empty': ('blank.py', b'', 'open'),
                      'text': ('words.txt', b'abc', 'type'),
                      'cpp': ('code.cpp', b'abc', 'type'),
                      'other': ('file.js', b'xyz', 'type')}
        self.orders = []
        self.add_ms = {}
        self.identity = {p: dict(binary_digest=p, benchmark_id=bench.benchmark_id())
                         for p in ('initial', 'previous', 'candidate')}
        for name, effect in [('identity', self.identity.get), ('fixtures', lambda: self.cases),
                             ('measure_pair', self.fake_measure)]:
            control = patch.object(bench, name, side_effect=effect)
            control.start()
            self.addCleanup(control.stop)

    def fake_measure(self, packages, cases, order, startup):
        self.orders.append(order)
        keys = bench.expected_metrics(cases)
        if not startup:
            keys -= bench.expected_metrics({})
        left = dict.fromkeys(keys, 10)
        right = dict(left)
        if startup:
            right['startup_ms'] += self.add_ms.get(str(packages[0]), 0)
        return [dict.fromkeys(cases, 'test')] * 2, [left, right]

    def test_full_calibration_and_cumulative_failure(self):
        report = bench.run('initial')
        self.assertEqual(bench.audit(report, self.cases)['status'], 'pass')
        self.assertEqual(self.orders, [(0, 1), (1, 0)] * (24 * 4))
        self.add_ms['initial'] = 4
        self.add_ms['previous'] = 2
        comparison = bench.run('initial', 'previous', 'candidate', report)
        self.assertEqual(comparison['status'], 'stop')
        self.assertEqual([g['reference'] for g in comparison['groups']], ['initial', 'previous'])
        self.assertEqual(comparison['groups'][1]['results'][0]['status'], 'pass')
        self.assertIn('startup_ms', comparison['groups'][1]['results'][0]['tracked'])

    def test_failed_or_tampered_reference_never_enables_measurement(self):
        self.add_ms['initial'] = -3
        report = bench.run('initial')
        self.assertEqual(report['status'], 'uncertain')
        self.assertEqual(len(report['groups']), 1)
        self.assertEqual(len(self.orders), 48)
        for modified in (report, dict(report, status='pass')):
            with self.assertRaises(ValueError):
                bench.run('initial', 'previous', 'candidate', modified)
        self.assertEqual(len(self.orders), 48)
        report['groups'][0]['results'][1]['status'] = 'pass'
        with self.assertRaises(ValueError):
            bench.audit(report, self.cases)

    def test_incomplete_or_wrong_protocol(self):
        report = bench.run('initial')
        for broken in (dict(report, groups=report['groups'][:-1]),
                       dict(report, planned_cases=['empty']),
                       dict(report, family_size=1), dict(report, rounds=5),
                       dict(report, corpus_digest='stale')):
            with self.assertRaises(ValueError):
                bench.audit(broken, self.cases)
        with self.assertRaises(ValueError):
            bench.run('previous', 'initial', 'candidate', report)
        with self.assertRaises(ValueError):
            bench.run('initial', candidate='candidate', calibration=report)

    def test_partial_report_preserves_completed_evidence_and_rejects_reuse(self):
        self.add_ms['initial'] = 1
        for error in (subprocess.TimeoutExpired('private', 1), subprocess.CalledProcessError(1, 'private'),
                      ValueError('private')):
            self.orders.clear()

            def fail_after_one_group(*args):
                if len(self.orders) == 50:
                    raise error
                return self.fake_measure(*args)

            with TemporaryDirectory() as tmp, patch.object(bench, 'measure_pair', fail_after_one_group):
                out = Path(tmp) / 'failed.json'
                with patch.object(sys, 'argv', ['benchmark', 'calibrate', 'initial', str(out)]), \
                        patch.object(bench, 'identity', side_effect=lambda p: self.identity[str(p)]), \
                        patch('builtins.print'):
                    self.assertEqual(bench.main(), 1)
                self.assertNotIn('private', out.read_text())
                report = json.loads(out.read_text())
                self.assertEqual(report['status'], 'incomplete')
                self.assertEqual(report['failure']['group'], 2)
                self.assertEqual(report['failure']['pair'], 3)
                self.assertIn('startup_ms', report['groups'][0]['results'][0]['tracked'])
                self.assertEqual(len(report['groups'][1]['pairs']), 2)
                with self.assertRaises(ValueError):
                    bench.audit(report, self.cases)

    def test_invalid_observation_rejected_before_append(self):
        for problem, number in (('language', 1), ('scale', 3), ('nan', 2)):
            self.orders.clear()

            def broken(*args):
                titles, pair = self.fake_measure(*args)
                if len(self.orders) == 48 + number:
                    if problem == 'language':
                        titles[1] = {'text': 'unexpected'}
                    else:
                        pair[1]['text.parse.ms.median'] = 0 if problem == 'scale' else math.nan
                return titles, pair

            with self.subTest(problem=problem), patch.object(bench, 'measure_pair', broken):
                report = bench.run('initial')
                self.assertEqual(report['status'], 'incomplete')
                self.assertEqual(report['failure']['pair'], number)
                self.assertEqual(len(report['groups'][1]['pairs']), number - 1)
                self.assertEqual(len(self.orders), 48 + number)
                json.dumps(report, allow_nan=False)

    def test_risk_scope_and_identical_baselines(self):
        report = bench.run('initial')
        result = bench.run('initial', 'initial', 'candidate', report, ['other'])
        self.assertEqual(result['status'], 'pass')
        self.assertEqual(result['planned_cases'], ['text', 'cpp', 'other'])
        self.assertTrue(all(g['reference'] == 'initial' for g in result['groups']))
        with self.assertRaises(ValueError):
            bench.run('initial', 'initial', 'candidate', report, ['unknown'])
        with self.assertRaises(ValueError):
            bench.run('initial', include=['text'])


@unittest.skipUnless(os.environ.get('MADEDIT_BENCHMARK_SNAPSHOT'), 'requires a snapshot and Xvfb')
class ResourceIsolation(unittest.TestCase):
    def test_real_return_launch_reads_an_existing_profile(self):
        package = Path(os.environ['MADEDIT_BENCHMARK_SNAPSHOT'])
        count = inventory(package / 'syntax')['definitions']
        launch = bench.launch
        profiles = []

        def observe(root, env):
            settings = Path(env['XDG_CONFIG_HOME']) / 'madedit-nova/madedit-nova.cfg'
            cache = Path(env['XDG_CACHE_HOME']) / 'madedit-nova'
            profiles.append((settings, settings.is_file(), cache.is_dir()))
            return launch(root, env)

        with patch.object(bench, 'launch', observe):
            data = bench.startup_pair([package] * 2, (0, 1), [count] * 2)
        self.assertEqual([p[1:] for p in profiles], [(False, False)] * 2 + [(True, True)] * 2)
        self.assertEqual([p[0] for p in profiles[:2]], [p[0] for p in profiles[2:]])
        self.assertNotEqual(profiles[0][0], profiles[1][0])
        for row in data:
            for phase, key in [('first', 'first_start_ms'), ('return', 'startup_ms')]:
                self.assertGreater(row[phase + '.ui_cpu_ms'], 0)
                self.assertGreaterEqual(row[key], row[phase + '.init_ms'])

    @unittest.skipUnless(os.environ.get('MADEDIT_BENCHMARK_FULL'), 'requires full GUI replay')
    def test_all_groups_once_without_performance_inference(self):
        package = Path(os.environ['MADEDIT_BENCHMARK_SNAPSHOT'])
        cases = fixtures()
        seen = set()
        for startup, subset in bench.groups(cases):
            titles, (left, right) = bench.measure_pair([package] * 2, subset, (0, 1), startup)
            self.assertEqual(titles[0], titles[1])
            self.assertEqual(left.keys(), right.keys())
            self.assertFalse(seen.intersection(left))
            seen.update(left)
        self.assertEqual(seen, bench.expected_metrics(cases))

    def test_single_scan_across_wrapped_rows(self):
        package = Path(os.environ['MADEDIT_BENCHMARK_SNAPSHOT'])
        case = fixtures()['wrap']
        data = bench.sample(package, ('wrap', case))
        expected = sum(len(line) for line in case[1].decode().splitlines()[:16])
        self.assertEqual(expected, 16453)
        for statistic in bench.SUMMARY:
            self.assertEqual(data['wrap.parse.chars.' + statistic], expected)

    def test_duplicate_title_with_extra_mapping(self):
        package = Path(os.environ['MADEDIT_BENCHMARK_SNAPSHOT'])
        case = ('probe', ('probe.madbench', b'one two three\n', 'open'))
        with TemporaryDirectory() as system:
            syntax = Path(system) / 'madedit-nova/syntax'
            syntax.mkdir(parents=True)
            shutil.copy(package / 'syntax/syntax_python.syn', syntax)
            (syntax / 'extension.list').write_text('madbench syntax_python.syn\n')

            def exposed(tmp, workload):
                env = environment(tmp, workload)
                env['XDG_DATA_DIRS'] += ':' + system
                return env

            with patch.dict(os.environ, XDG_DATA_DIRS=system):
                isolated = bench.sample(package, case)
                # Positive control. A count of titles alone misses this leak.
                with patch.object(bench, 'environment', exposed):
                    leaked = bench.sample(package, case)
            self.assertEqual(isolated['definitions'], leaked['definitions'])
            self.assertEqual(leaked['probe.syntax'], 'Python')
            self.assertEqual(isolated['probe.syntax'], 'Plain Text')


if __name__ == '__main__':
    unittest.main()
