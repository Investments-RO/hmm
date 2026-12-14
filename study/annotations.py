from itertools import combinations
from statistics import fmean, pstdev

import numpy as np

import run
from quality import WARM, _change_scores, _rater_events, alarm_indices


TOLERANCE = 5


def _pair_f1(left, right):
    if not len(left) and not len(right):
        return None
    i = j = matches = 0
    while i < len(left) and j < len(right):
        delta = int(left[i]) - int(right[j])
        if abs(delta) <= TOLERANCE:
            matches += 1
            i += 1
            j += 1
        elif delta < 0:
            i += 1
        else:
            j += 1
    return 2 * matches / (len(left) + len(right))


def _sensitivity(method, cfg, inputs):
    seeds = run.seeds(method)
    detector = run.detection(method)
    series = {}
    if inputs:
        archive = run.quality_key(method, "u", cfg, "final").with_suffix(".npz")
        with np.load(archive, allow_pickle=False) as traces:
            for key, (size, raters) in inputs.items():
                values = {r: [] for r in raters}
                for seed in seeds:
                    labels = traces[f"{seed}-tcpd-{key}"]
                    if labels.shape != (size,):
                        raise ValueError(f"TCPD trace length mismatch for {method}/{seed}/{key}")
                    alarms = alarm_indices(labels, detector)
                    for r, (points, stop) in raters.items():
                        if len(alarms) or len(points):
                            values[r].append(_change_scores(alarms, points, stop)["f1"])
                scores = {r: fmean(v) for r, v in values.items() if v}
                comparable = len(scores) >= 2
                series[key] = {
                    "f1_by_rater": scores,
                    "both_empty_by_rater": {r: len(seeds) - len(v) for r, v in values.items()},
                    "f1_range": max(scores.values()) - min(scores.values()) if comparable else None,
                    "f1_std": pstdev(scores.values()) if comparable else None,
                    "mean_abs_difference": fmean(abs(a - b) for a, b in combinations(scores.values(), 2))
                    if comparable else None,
                }
    spans = [s["f1_range"] for s in series.values() if s["f1_range"] is not None]
    return {
        "name": run.METHODS[method]["name"],
        "control": run.control(method),
        "cfg": cfg,
        "seeds": len(seeds),
        "series_scored": len(spans),
        "mean_f1_range": run.scalar_avg(spans),
        "max_f1_range": max(spans, default=None),
        "mean_f1_std": run.scalar_avg(s["f1_std"] for s in series.values()),
        "mean_abs_difference": run.scalar_avg(s["mean_abs_difference"] for s in series.values()),
        "series": series,
    }


def agreement():
    series, inputs = {}, {}
    for family, key, x, annotations in run.records("u", False):
        if family != "tcpd":
            continue
        raters = {str(i): _rater_events(tuple(marks), len(x))
                  for i, marks in enumerate(annotations, start=1)}
        cuts = {r: events[0] for r, events in raters.items()}
        pairs = [_pair_f1(left, right) for left, right in combinations(cuts.values(), 2)]
        if len(raters) >= 2:
            inputs[key] = (len(x), raters)
        series[key] = {
            "events_by_rater": {r: len(points) for r, points in cuts.items()},
            "pairs_scored": len(pairs) - pairs.count(None),
            "pairs_empty": pairs.count(None),
            "pairwise_f1": run.scalar_avg(pairs),
            "sensitivity_eligible": key in inputs,
        }
    methods = {
        str(i): _sensitivity(i, cfg, inputs)
        for i, cfg in run.selections('alarm_selected').items() if run.arm(i) == "u"
    }
    return {
        "warmup": WARM,
        "tolerance": TOLERANCE,
        "series_count": len(series),
        "series_with_pairs": sum(s["pairs_scored"] > 0 for s in series.values()),
        "series_for_sensitivity": len(inputs),
        "pairwise_f1": run.scalar_avg(s["pairwise_f1"] for s in series.values()),
        "mean_f1_range": run.scalar_avg(m["mean_f1_range"] for m in methods.values() if not m["control"]),
        "series": series,
        "methods": methods,
        "notes": [
            "Agreement is symmetric F1 with one-to-one matching within five observations in either direction. Pairs of empty lists are excluded. A single empty list gives an F1 of zero.",
            "We average agreement across annotator pairs first, then across series with scorable pairs. Annotator numbers identify positions within each series.",
            "Sensitivity requires at least two annotators with defined F1 scores. An alarm with no marked changes scores zero. Cases with neither changes nor alarms are counted separately and excluded from the average.",
            "An alarm counts from the change point through the next five observations, stopping before the following change.",
            "We average F1 across initializations for each annotator. The range is the difference between the highest and lowest scores for each series. Series receive equal weight, and the overall average excludes benchmarks.",
        ],
    }
