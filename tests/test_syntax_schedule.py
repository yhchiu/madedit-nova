"""Offline coverage for the cross-core environment audit."""

import unittest

import syntax_schedule as schedule
import syntax_performance as bench


class Timeline(unittest.TestCase):
    def test_group_layout(self):
        seq = list(bench.groups(bench.fixtures()))
        self.assertEqual(schedule.phases(seq[0][0], seq[0][1]),
                         ['first', 'return', 'idle', 'empty', 'tabs', 'medium', 'large', 'hex'])
        self.assertEqual(schedule.phases(*seq[1]), ['text'])
        self.assertEqual(schedule.phase('first_start_ms'), 'first')
        self.assertEqual(schedule.phase('startup_ms'), 'return')
        self.assertEqual(schedule.phase('startup.rss_kib'), 'idle')
        self.assertEqual(schedule.phase('idle.cpu_pct'), 'idle')
        self.assertEqual(schedule.phase('text.input.middle.ms.p95'), 'text')

    def test_order_and_affinity(self):
        history = [dict(case='text', start=i, end=i+.8, editor=[1,3], display=[2,4], code=0)
                   for i in range(4)]
        records = schedule.reconstruct(history, ['text'], 2)
        self.assertEqual([[v['start'] for v in pair] for pair in records['text']], [[0,1],[3,2]])
        for bad in [dict(editor=[1]), dict(display=[2]), dict(case='cpp'), dict(code=1),
                    dict(start=0), dict(end=float('nan')), dict(end=0)]:
            with self.assertRaises(ValueError):
                schedule.reconstruct([history[0], dict(history[1], **bad), *history[2:]], ['text'], 2)
        for incomplete in (history[:-1], history + history[:1]):
            with self.assertRaises(ValueError):
                schedule.reconstruct(incomplete, ['text'], 2)

    def test_periodic_boundary_and_ties(self):
        pairs = [(10, 10.5) if i % 7 == 0 else (10, 10) for i in range(48)]
        result = schedule.endpoint(pairs, (.03,.5), [(False,False)]*48, True)
        self.assertEqual(result['outside'], [7,0])
        self.assertEqual(result['lag7_hits'], 6)
        self.assertLess(result['pair_phase_p'], .0001)
        clean = schedule.endpoint([(10,10)]*48, (.03,.5), [(True,False)]*48, True)
        self.assertEqual(clean['pair_phase_p'],1)
        self.assertEqual(clean['exposure_p'],1)

    def test_worker_overlap_and_outcome(self):
        self.assertEqual(schedule.exposed([(.4,.6),(.8,.9)], 0, .3),False)
        self.assertTrue(schedule.exposed([(.4,.6),(.8,.9)], .55, .7))
        exposed = [(True,False)]*12 + [(False,True)]*12 + [(False,False)]*24
        values = [(11,10)]*12 + [(10,11)]*12 + [(10,10)]*24
        result = schedule.endpoint(values,(.03,.5),exposed,True)
        self.assertEqual(result['exposed_outside'],24)
        self.assertLess(result['exposure_p'],1e-6)
        self.assertEqual(schedule.endpoint(values,(.03,.5),[(False,False)]*48,True)['exposure_p'],1)

    def test_worker_timeline_requires_prefiltered_activity_and_multiple_intervals(self):
        history = [dict(start=0.1, end=0.9)]
        valid = [[0, .5, [[1, 'events', 5]]], [.5, 1, [[0, 'i915', 6]]]]
        self.assertEqual(schedule.worker_windows(history, valid, 100), [(0, .5)])
        for bad in ([], [[0, 1, []]], [[0, .5, []], [.6, 1, []]],
                    [[0, .5, []], [.5, .8, []]]):
            with self.assertRaises(ValueError):
                schedule.worker_windows(history, bad, 100)
        for record in ([1, 'events', 1], [1, 'events', 4.99], [9, 'i915', 10],
                       [1, 'unknown', 10], [1, 'events']):
            with self.assertRaises(ValueError):
                schedule.worker_windows(history, [[0, .5, [record]], valid[1]], 100)
        with self.assertRaises(ValueError):
            schedule.worker_windows(history, valid, 200)

    def test_old_text_spikes(self):
        # Reproduce the old schedule without treating individual launches as independent pairs.
        outside = {36,43,50,57,64,71,78,85,92}
        values = [(11 if i in outside else 10) for i in range(1,97)]
        pairs = [values[n:n+2][::1 if n%4==0 else -1] for n in range(0,96,2)]
        result = schedule.endpoint(pairs,(.03,.5),[(False,False)]*48,True)
        self.assertLess(result['text_phase_p'], .0001)
        self.assertEqual(max(result['text_phase_hits']),9)


if __name__ == '__main__':
    unittest.main()
