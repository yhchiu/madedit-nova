"""Predeclared paired inference for syntax performance. No GUI dependencies."""

import math
from decimal import Decimal
from statistics import median

ROUNDS = 48
ALPHA = .05
# Each pair is one observation, including when the endpoint is a P95 of
# 100 UI operations. Ties are never counted as evidence in either direction.
TAIL = [sum(math.comb(ROUNDS, i) for i in range(k, ROUNDS + 1)) / 2**ROUNDS
        for k in range(ROUNDS + 1)]
RANK = next(k for k, p in enumerate(TAIL) if p <= ALPHA)


def tail(wins):
    return TAIL[wins]


def holm(probabilities):
    """Holm step-down adjusted p values. No independence across keys assumed."""
    adjusted = {}
    maximum = 0
    for index, (key, p) in enumerate(sorted(probabilities.items(), key=lambda item: item[1])):
        maximum = max(maximum, p * (len(probabilities) - index))
        adjusted[key] = min(1, maximum)
    return adjusted


def validate_pair(pair, keys):
    if len(pair) != 2:
        raise ValueError('incomplete pair')
    for data in pair:
        if data.keys() != keys or not all(type(x) in (int, float) and math.isfinite(x) and x >= 0
                                          for x in data.values()):
            raise ValueError('missing or invalid measurements')


def evaluate(pairs, keys, limits, family_size=None, line_counts=None):
    """Test one direction of one group, with a share of the full error budget."""
    if len(pairs) != ROUNDS or not limits or not limits.keys() <= keys:
        raise ValueError('incomplete planned comparison')
    for pair in pairs:
        validate_pair(pair, keys)

    primary, signals, changes = {}, {}, {}
    for key in keys:
        delta = [b[key] - a[key] for a, b in pairs]
        changes[key] = median(delta)
        signals[key, 'increase'] = tail(sum(d > 0 for d in delta))
        if key not in limits:
            continue
        # Use the decimal values emitted by the benchmark. Binary addition
        # can move exact ties to either side of the strict boundary.
        fraction, absolute = (Decimal(str(x)) for x in limits[key])
        readings = [(Decimal(str(a[key])), Decimal(str(b[key]))) for a, b in pairs]
        margins = [max(absolute, fraction * a) for a, _ in readings]
        if min(margins) <= 0:
            raise ValueError('missing positive scale for ' + key)
        # Invert the one-sided sign test on the paired excess over the limit.
        # The global non-inferiority claim requires ALL endpoints to pass.
        excess = sorted(b - a - margin for (a, b), margin in zip(readings, margins))
        signals[key, 'material'] = tail(sum(d > 0 for d in excess))
        primary[key] = dict(baseline=median(a[key] for a, _ in pairs),
                            candidate=median(b[key] for _, b in pairs),
                            change=changes[key], margin=float(median(margins)),
                            upper_excess=float(excess[RANK - 1]),
                            p_noninferior=tail(sum(d < 0 for d in excess)))

    # Allocate alpha proportional to each group's planned number of tests,
    # including both directions or both baselines, even if collection stops.
    total = len(signals) if family_size is None else family_size
    if total < len(signals):
        raise ValueError('invalid planned family size')
    adjusted = {k: min(1, p * total / len(signals)) for k, p in holm(signals).items()}
    tracked = {k: dict(change=changes[k], adjusted_p=adjusted[k, 'increase'],
                       tier='primary' if k in limits else 'diagnostic')
               for k in keys if adjusted[k, 'increase'] <= ALPHA}
    material, uncertain = [], []
    for key, values in primary.items():
        values['p_material_adjusted'] = adjusted[key, 'material']
        if values['p_material_adjusted'] <= ALPHA:
            material.append(key)
        elif values['upper_excess'] >= 0:
            uncertain.append(key)

    # Only fixtures where inserting "x" on the first line leaves subsequent
    # lexical state unchanged. Real state changes (fences, comments) are valid.
    rescans = []
    for name, count in (line_counts or {}).items():
        key = name + '.input.start.lines.max'
        if any(b[key] >= count for _, b in pairs):
            rescans.append(key)
    status = 'stop' if material or rescans else 'uncertain' if uncertain else 'pass'
    return dict(status=status, primary=primary, tracked=tracked, changes=changes,
                material=sorted(material), uncertain=sorted(uncertain), rescans=sorted(rescans))
