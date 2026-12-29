"""Offline checks for the timing and scheduling of the Linux A/A experiment.

These diagnostics are separate from the non-inferiority and regression tests.
They cannot approve a noisy control or prove independence.
"""
import argparse
from decimal import Decimal
import json
from math import comb, isfinite
from pathlib import Path
from statistics import median

import syntax_performance as bench
from syntax_policy import holm

EDITOR = [1, 3]
DISPLAY = [2, 4]


def phases(startup, subset):
    return (['first', 'return', 'idle'] if startup else []) + list(subset)


def phase(key):
    if key == 'first_start_ms':
        return 'first'
    if key == 'startup_ms':
        return 'return'
    if key in ('startup.rss_kib', 'idle.cpu_pct'):
        return 'idle'
    return key.split('.')[0]


def reconstruct(history, names, rounds):
    if len(history) != 2 * rounds * len(names):
        raise ValueError('incomplete process history')
    pairs = {name: [] for name in names}
    rows = iter(history)
    last = -1
    for n in range(rounds):
        for name in names:
            pair = [next(rows), next(rows)]
            for row in pair:
                if (row['case'] != name or row['editor'] != EDITOR or row['display'] != DISPLAY
                        or row['code'] != 0
                        or not last <= row['start'] < row['end'] or not isfinite(row['end'])):
                    raise ValueError('bad process order, timestamp or affinity')
                last = row['end']
            pairs[name].append(pair[::-1] if n % 2 else pair)
    return pairs


def exposed(windows, start, end):
    return any(a < end and b > start for a,b in windows)


def concentration(population, count, hits, sizes):
    # Conditional on the number of affected pairs, allow the most favorable
    # of the seven phase offsets. Each pair is counted at most once per offset.
    def tail(hit, size):
        return sum(comb(size,n) * comb(population-size,count-n)
                   for n in range(hit, min(size,count)+1)) / comb(population,count)
    return min(1., 7 * min(tail(h,s) for h,s in zip(hits,sizes)))


def endpoint(values, limit, overlaps, text):
    rate, floor = map(lambda x: Decimal(str(x)), limit)
    outside = [0,0]
    pair_hits, pair_sizes, launch_hits, launch_sizes = ([0]*7 for _ in range(4))
    misses = []
    exposed_count = matching = 0
    differences = []
    excesses = [[],[]]
    for n, ((left,right), flags) in enumerate(zip(values,overlaps)):
        pair_sizes[n%7] += 1
        for side in (0,1):
            launch_sizes[(2*n+side)%7] += 1
        failed = []
        for side,(a,b) in enumerate([(left,right),(right,left)]):
            a,b = Decimal(str(a)),Decimal(str(b))
            excess = b-a-max(rate*a,floor)
            excesses[side].append(float(excess))
            if excess >= 0:
                failed.append(1-side)
                outside[side] += 1
        if flags[0] != flags[1]:
            differences.append(left-right if flags[0] else right-left)
        if failed:
            misses.append(n)
            pair_hits[n%7] += 1
            slower = failed[0]
            launch_hits[(2*n+(slower ^ (n%2)))%7] += 1
            if flags[0] != flags[1]:
                exposed_count += 1
                matching += int(flags[slower])
    total = len(values)
    if len(overlaps) != total or total != bench.ROUNDS:
        raise ValueError('missing exposure or measurement')
    result = dict(outside=outside, outside_pairs=[i+1 for i in misses],
                  lag7_hits=sum(i+7 in misses for i in misses),
                  pair_phase_p=concentration(total,len(misses),pair_hits,pair_sizes),
                  exposed_outside=matching, discordant_outside=exposed_count,
                  exposure_p=sum(comb(exposed_count,i) for i in range(matching,exposed_count+1))/2**exposed_count,
                  exposed_pairs=len(differences),
                  exposed_median_delta=median(differences) if differences else None,
                  halves=[[median(side[:total//2]),median(side[total//2:])] for side in excesses])
    if text:
        result.update(text_phase_hits=launch_hits,
                      text_phase_p=concentration(total,len(misses),launch_hits,launch_sizes))
    return result


def worker_windows(history, workers, hz):
    """Validate the monitor's contiguous intervals and prefiltered CPU ticks.

    The eight-CPU host records only workers with at least 50 ms of CPU in
    the interval. Empty intervals are meaningful, but a single aggregate
    cannot support a chronological audit. Inspect sampling gaps separately.
    """
    if type(hz) is not int or hz <= 0:
        raise ValueError('invalid CPU clock tick rate')
    if (not history or len(workers) < 2 or workers[0][0] > history[0]['start']
            or workers[-1][1] < history[-1]['end']):
        raise ValueError('worker timeline does not cover launches')
    windows = []
    previous = workers[0][0]
    for start, end, cores in workers:
        if not previous == start < end or not isfinite(start) or not isfinite(end):
            raise ValueError('discontinuous worker timeline')
        for core, kind, ticks in cores:
            if (type(core) is not int or core not in range(8) or kind not in ('events', 'i915', 'other')
                    or type(ticks) is not int or ticks * 20 < hz):
                raise ValueError('invalid worker observation')
        if any(core in DISPLAY + EDITOR and kind in ('events', 'i915') for core, kind, _ in cores):
            windows.append((start, end))
        previous = end
    return windows


def audit(report, history, workers, hz):
    state = bench.audit(report, bench.fixtures())
    windows = worker_windows(history, workers, hz)
    selected=[]
    metrics={}
    tests={}
    cursor=0
    for group,(startup,subset) in zip(report['groups'],bench.groups(bench.fixtures())):
        names=phases(startup,subset)
        end=cursor+2*len(names)*bench.ROUNDS
        if cursor and history[cursor]['start'] < history[cursor-1]['end']:
            raise ValueError('interleaved groups')
        process=reconstruct(history[cursor:end],names,bench.ROUNDS)
        cursor=end
        active={name:[[exposed(windows,row['start'],row['end']) for row in pair]
                      for pair in records] for name,records in process.items()}
        selected.extend(names)
        for key,limit in bench.group_metrics(startup,subset)[1].items():
            values=[(a[key],b[key]) for a,b in group['pairs']]
            data=endpoint(values,limit,active[phase(key)],phase(key)=='text')
            metrics[key]=data
            tests.update({(key,k):v for k,v in data.items() if k.endswith('_p')})
    if cursor != len(history):
        raise ValueError('unexpected extra processes')
    # Preserve the unspent share of an early-stopped full schedule.
    planned=bench.margins(bench.fixtures())
    full=2*len(planned)+sum(phase(k)=='text' for k in planned)
    adjusted=holm(tests)
    flags=[]
    for (key,test),p in adjusted.items():
        value=min(1.,p*full/len(tests))
        metrics[key][test+'_adjusted']=value
        if value <= bench.ALPHA:
            flags.append([key,test,value])
    return dict(calibration=state['status'],processes=cursor,phases=selected,
                tests=len(tests),planned=full,flags=sorted(flags),metrics=metrics)


if __name__ == '__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('folder',type=Path)
    folder=parser.parse_args().folder
    def lines(name):
        return [json.loads(line) for line in (folder/name).read_text().splitlines()]
    info = json.loads((folder / 'environment.json').read_text())
    result = audit(json.loads((folder / 'control.json').read_text()), lines('launches.jsonl'),
                   lines('workers.jsonl'), info['hz'])
    print(json.dumps(result,indent=2,sort_keys=True))
    raise SystemExit(int(result['calibration']!='pass' or bool(result['flags'])))
