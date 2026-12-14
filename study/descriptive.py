from collections import defaultdict

import numpy as np

import quality
import run

EXTRA_FIELDS = (
    "Observations in unchanged series", "Alarms in unchanged series", "Alarms per 1,000 observations in unchanged series",
    "Unchanged series with no alarms", "Time to first alarm on noise (restricted mean, steps)",
    "Censoring horizon (steps)", "Censored noise series", "Noise series evaluated",
)


def _mean(rows):
    values = defaultdict(list)
    for row in rows:
        for key, value in row.items():
            values[key].append(value)
    return {key: avg for key, seq in values.items() if (avg := run.scalar_avg(seq)) is not None}


def _state_stats(labels, truth):
    pred = labels[quality.WARM:]
    valid = pred >= 0
    names, codes = np.unique(pred[valid], return_inverse=True)
    k = len(names)
    result = {"Predicted states": float(k)}
    if not k:
        return result
    episode, states = quality._episodes(np.asarray(truth, dtype=np.int32).tobytes())[-2:]
    active = episode[valid]
    runs = 1 + np.count_nonzero(codes[1:] != codes[:-1])
    real_runs = 1 + np.count_nonzero(active[1:] != active[:-1])
    result["Predicted episode length (steps)"] = len(codes) / runs
    result["Fragmentation"] = np.unique(active*k + codes).size / real_runs
    result["Confusion"] = np.unique(states[active]*k + codes).size / k
    return result


def _unchanged(truth, n):
    if isinstance(truth, np.ndarray):
        return not len(quality._episodes(np.asarray(truth, dtype=np.int32).tobytes())[0])
    return bool(truth) and all(not len(quality._rater_events(tuple(marks), n)[0]) for marks in truth)


def label_stats(i, track, cfg):
    detector = run.detection(i)
    path = run.quality_key(i, track, cfg, "final").with_suffix(".npz")
    families = defaultdict(list)
    positions = alarms = both_empty = censored = 0
    records = run.records(track, False)
    horizon = min(len(x) for family, _, x, _ in records if family == "stationary") - quality.WARM
    waiting = []
    with np.load(path, allow_pickle=False) as traces:
        for seed in run.seeds(i):
            series = defaultdict(list)
            for family, key, _, truth in records:
                labels = traces[f"{seed}-{family}-{key}"]
                row = {}
                if family == "stationary":
                    hits = quality.alarm_indices(labels[:quality.WARM+horizon], detector)
                    waiting.append(int(hits[0]) - quality.WARM + 1 if len(hits) else horizon)
                    censored += int(not len(hits))
                else:
                    width = 16 if family == "gradual" else 1
                    row["recall"] = quality.quality(labels, truth, detector, False, width)["recall"]
                    if _unchanged(truth, len(labels)):
                        count = len(quality.alarm_indices(labels, detector))
                        positions += len(labels) - quality.WARM
                        alarms += count
                        both_empty += int(count == 0)
                if not detector and isinstance(truth, np.ndarray):
                    row.update(_state_stats(labels, truth))
                series[family].append(row)
            for family, rows in series.items():
                families[family].append(_mean(rows))
    result = _mean(_mean(rows) for rows in families.values())
    result.update(zip(EXTRA_FIELDS, (
        positions, alarms, 1000. * alarms / positions if positions else None, both_empty,
        run.scalar_avg(waiting), horizon, censored, len(waiting),
    ), strict=True))
    return {"Missed changes (%)": 100.0 * (1.0 - result.pop("recall")), **result}
