import hashlib
import json
from functools import lru_cache

import numpy as np
import pyarrow.parquet as pq

from sources import DATA

WARM = 64
NAN = float("nan")
FIELDS = ("f1", "f1_1", "f1_20", "ari", "recurrence", "novelty", "false_rate",
          "coverage", "delay", "delay95", "precision", "recall")


def _digest(key):
    return hashlib.md5(key.encode("utf-8")).hexdigest()


def _schedule(n, rng, validation):
    labels = np.zeros(n, dtype=np.int32)
    pos = WARM + int(rng.integers(30, 75))
    states = np.array([1, 0, 2, 1, 3, 0, 1, 2, 0, 3, 2])
    j = 0
    while pos < n:
        length = (30 + int(rng.geometric(1 / 70)) if validation
                  else int(rng.choice([31, 57, 91, 137, 213]) + rng.integers(0, 12)))
        labels[pos:pos + length] = states[j % len(states)]
        pos += length
        j += 1
    return labels


def _control(family, d, n, rng, validation, pool):
    truth = _schedule(n, rng, validation)
    noise = rng.normal(size=(n, d)) if validation else rng.standard_t(9, size=(n, d)) * np.sqrt(7/9)
    level = np.array([0., 1.8, -1.6, .8])[truth]
    amplitude = np.array([1., 3., .35, 1.55])[truth]
    if family == "mean":
        x = noise + level[:, None] * np.array([1., -.7, .5])[:d]
    elif family == "scale":
        x = noise * amplitude[:, None]
    elif family == "tails":
        x = noise
        for state, df in enumerate([8., 2.4, 4., 25.]):
            rows = truth == state
            if validation:
                x[rows] = rng.standard_t(df, size=(rows.sum(), d)) * np.sqrt(1 - 2 / df)
            else:
                p = 1 / df
                x[rows] = (rng.normal(size=(rows.sum(), d))
                           * np.where(rng.random((rows.sum(), d)) < p, 6., 1.) / np.sqrt(1 + 35*p))
    elif family == "dependence":
        x = noise
        r = np.array([0., .86, -.84, .48])[truth]
        if d == 1:
            for t in range(1, n):
                x[t, 0] = r[t] * x[t-1, 0] + np.sqrt(1-r[t]**2) * x[t, 0]
        else:
            x[:, 1] = r*x[:, 0] + np.sqrt(1-r*r)*x[:, 1]
            x[:, 2] = .5*r*x[:, 0] + np.sqrt(1-.25*r*r)*x[:, 2]
    elif family == "nonlinear":
        freq = np.array([.025, .24, .085, .155])[truth]
        phase = np.cumsum(2*np.pi*freq[:, None], axis=0) + rng.uniform(-np.pi, np.pi, (1, d))
        x = .35*noise + (np.sin(phase) if validation else np.tanh(2.2*np.sin(phase)))
    elif family == "gradual":
        width = 8 if validation else 16
        smooth = np.convolve(level, np.ones(width)/width, mode="full")[:n]
        x = noise + smooth[:, None]
    elif family == "empirical":
        x = np.empty_like(noise)
        edges = np.r_[0, np.flatnonzero(truth[1:] != truth[:-1])+1, n]
        for a,b in zip(edges[:-1], edges[1:]):
            track = pool[truth[a]]
            offset = int(rng.integers(0, len(track)))
            x[a:b] = track[(np.arange(b-a)+offset) % len(track)]
    else:
        raise ValueError(f"Unknown control family {family}")
    return x, truth


def _events(n, family, rng, validation):
    truth = _schedule(n, rng, validation)
    rate = np.array([1., 3., .4, 1.7])[truth]
    if family == "rate":
        x = rng.exponential(1/rate)
    elif family == "dispersion":
        shape = np.array([1., .18, 5., .45])[truth]
        x = rng.gamma(shape, 1/shape)
    elif family == "excitation":
        decay = 1.8 if validation else 2.4
        branching = np.array([.05, .75, .35, .9])[truth]
        x = np.empty(n)
        excitation = 0.
        for t in range(n):
            gap = 0.
            while True:
                upper = 1. + excitation
                step = rng.exponential(1/upper)
                gap += step
                excitation *= np.exp(-decay*step)
                if rng.random()*upper <= 1.+excitation:
                    break
            x[t] = gap
            excitation += decay*branching[t]
        truth = np.r_[truth[:1], truth[:-1]]
    else:
        raise ValueError(f"Unknown event family {family}")
    return np.maximum(x, 1e-12)[:, None], truth


def _noise(d, n, i, rng, validation, events):
    if events:
        x = rng.exponential(size=(n, d))
        if i == 1:
            x = rng.gamma(2. if validation else 4., size=(n, d))
        if i == 2:
            x[120::317] *= 30
    else:
        x = rng.normal(size=(n, d))
        if i == 1:
            x = rng.standard_t(6 if validation else 4, size=(n, d))
        if i == 2:
            x[120::317] += rng.choice([-12., 12.], size=x[120::317].shape)
    return x, np.zeros(n, dtype=np.int32)


def _tsb(name, d, count, limit, reserve, seen):
    table = pq.read_table(DATA / (name+".parquet"),
                          columns=["labels", "series_id", "n_channels"]+[f"channel_{j}" for j in range(d)])
    ids = table["series_id"].to_pylist()
    chosen, pool = [], []
    for i in sorted(range(len(ids)), key=lambda k:_digest(name+"/"+str(ids[k]))):
        if table["n_channels"][i].as_py() < d:
            continue
        def values(column):
            return table[column][i].values.to_numpy(zero_copy_only=False)
        data = np.column_stack([values(f"channel_{j}") for j in range(d)]).astype(np.float64, copy=False)
        n = len(data)
        if n < 180 or not np.isfinite(data).all():
            continue
        key = hashlib.md5(data[:, 0].tobytes()).digest()
        if key in seen:
            continue
        if len(pool) < reserve:
            pool.append(data)
        else:
            labels = values("labels")
            if len(labels) != n:
                raise ValueError(f"Misaligned TSB labels in {name}/{ids[i]}")
            stride = (n+limit-1)//limit
            y = np.unique(labels[::stride], return_inverse=True)[1].astype(np.int32)
            x = np.ascontiguousarray(data[::stride])
            sampled = hashlib.md5(x[:, 0].tobytes()).digest()
            if sampled in seen:
                continue
            seen.add(sampled)
            chosen.append(("tsb-"+name, f"{name}/{ids[i]}/step{stride}", x, y))
        seen.add(key)
        if len(chosen) == count:
            break
    if len(pool) != reserve or not chosen:
        raise ValueError(f"Insufficient eligible sequences in {name}")
    return chosen, pool


def _tcpd(seen):
    annotations = json.loads((DATA/"annotations.json").read_text(encoding="utf-8"))
    budget = 14500
    for path in sorted(DATA.glob("tcp-*.json"), key=lambda f:_digest(f.name)):
        name = path.stem[4:]
        doc = json.loads(path.read_text(encoding="utf-8"))
        x = np.asarray(doc["series"][0]["raw"], dtype=np.float64)
        if len(x) < 120 or len(x) > budget or not np.isfinite(x).all():
            continue
        key = hashlib.md5(x.tobytes()).digest()
        if key in seen:
            continue
        seen.add(key)
        marks = [sorted(set(int(k) for k in cuts if 0 <= k < len(x)))
                 for cuts in annotations[name].values()]
        if marks:
            budget -= len(x)
            yield "tcpd", name, x[:, None], marks


@lru_cache(maxsize=4)
def _sources(d, validation):
    seen = set()
    if not validation:
        for channels in (1, 3):
            seen.update(_sources(channels, True)[2])
    specs = (("skab", 6, 780, 4), ("mocap", 4, 1380, 0)) if validation else (
        ("pump", 6, 2560, 4), ("actrectut", 2, 4500, 0))
    if d == 1 and not validation:
        specs += (("tssb", 5, 1350, 0),)
    result, pool = [], []
    for name, count, limit, reserve in specs:
        chosen, held = _tsb(name, d, count, limit, reserve, seen)
        pool.extend(held)
        result.extend(chosen)
    if not validation and d == 1:
        result.extend(_tcpd(seen))
    return result, pool, frozenset(seen)


@lru_cache(maxsize=6)
def cases(d, validation, events=False):
    if d not in (1, 3) or (events and d != 1):
        raise ValueError("Invalid input dimension")
    phase = "validation" if validation else "final"
    rng = np.random.default_rng([39411263, d, int(validation), int(events)])
    result = []
    if events:
        for family in ("rate", "dispersion", "excitation"):
            for i in range(3 if validation else 7):
                x, y = _events(1800 if validation else 2400, family, rng, validation)
                result.append(("event-"+family, f"{phase}/event-{family}/{i}", x, y))
    else:
        external, pool, _ = _sources(d, validation)
        result.extend(external)
        for family in ("mean", "scale", "dependence", "tails", "nonlinear", "gradual", "empirical"):
            for i in range(1 if validation else 2):
                x, y = _control(family, d, 1536 if validation else 1920, rng, validation, pool)
                result.append((family, f"{phase}/{family}/{i}", np.ascontiguousarray(x), y))
    for i in range(3):
        x, y = _noise(d, 1700 if validation else 2048, i, rng, validation, events)
        result.append(("stationary", f"{phase}/stationary/{i}", x, y))
    return result


def _first(values):
    return np.sort(np.unique(values, return_index=True)[1])[1:]


@lru_cache(maxsize=256)
def _episodes(data):
    y = np.frombuffer(data, dtype=np.int32)
    cuts = np.flatnonzero(y[1:] != y[:-1]) + 1
    cuts = cuts[cuts >= WARM]
    end = np.r_[cuts[1:], len(y)] if len(cuts) else cuts
    novel = _first(y)
    novel = novel[novel >= WARM]
    start = np.r_[WARM, cuts[cuts > WARM]]
    states = np.unique(y[start], return_inverse=True)[1]
    episode = np.repeat(np.arange(len(start)), np.diff(np.r_[start, len(y)]))
    return cuts, end, novel, end[np.searchsorted(cuts, novel)], episode, states


def _match(pred, events, stop):
    if not len(events) or not len(pred):
        return np.empty(0, dtype=np.int64)
    hit = np.searchsorted(pred, events)
    n = np.searchsorted(hit, len(pred))
    actual = pred[hit[:n]]
    return (actual-events[:n])[actual < stop[:n]]


def _change_scores(pred, events, stop, width=1):
    if not len(events):
        score = 0. if len(pred) else NAN
        return dict(f1=score, f1_1=score, f1_20=score, precision=score, recall=NAN, delay=NAN, delay95=NAN)
    lag = np.maximum(0, _match(pred, events, stop) - (width-1))
    n = len(events) + len(pred)
    fast = (lag <= 5)
    matched = int(fast.sum())
    scores = {
        "f1": 2*matched/n,
        "f1_1": 2*int((lag <= 1).sum())/n,
        "f1_20": 2*int((lag <= 20).sum())/n,
        "precision": matched/max(1, len(pred)),
        "recall": matched/len(events),
        "delay": NAN,
        "delay95": NAN
    }
    if matched:
        times = np.sort(lag[fast])
        for key, q in (("delay", .5), ("delay95", .95)):
            rank = (matched-1)*q
            j = int(rank)
            scores[key] = float(times[j] + (rank-j)*(times[min(j+1,matched-1)]-times[j]))
    return scores


def _pairs(ids):
    counts = np.bincount(ids)
    return (int(counts @ counts) - len(ids))//2


def _state_scores(result, values, episodes, valid, width):
    _, _, novel, novel_stop, episode, states = episodes
    pred = values[WARM:]
    idx = np.flatnonzero(valid)
    if len(idx):
        observed = values[values >= 0]
        used = len(observed)-len(idx)
        first = _first(observed)
        arrivals = idx[first[first >= used]-used]+WARM
        if len(arrivals) or len(novel):
            matched = int((_match(arrivals,novel,novel_stop) <= width+4).sum())
            result["novelty"] = 2*matched/(len(arrivals)+len(novel))
    elif len(novel):
        result["novelty"] = 0.
    if len(states) < 2:
        return
    ids, inv = np.unique(pred[idx], return_inverse=True)
    k = len(ids)
    truth_valid = states[episode[idx]]
    if len(idx) > 1 and truth_valid.min() != truth_valid.max():
        a, b = _pairs(truth_valid), _pairs(inv)
        both = _pairs(truth_valid*k + inv)
        expected = 2*a*b/(len(idx)*(len(idx)-1))
        denom = .5*(a+b)-expected
        result["ari"] = float((both-expected)/denom) if denom else 1.
    true_pairs = _pairs(states)
    if not k:
        if true_pairs:
            result["recurrence"] = 0.
        return
    segments = episode[idx]
    counts = np.bincount(segments*k+inv, minlength=len(states)*k).reshape(len(states),k)
    peak = counts.max(axis=1)
    eligible = np.flatnonzero(counts[segments,inv] == peak[segments])
    ids_at_peak = segments[eligible]
    first = eligible[np.r_[True, ids_at_peak[1:] != ids_at_peak[:-1]]]
    dominant = np.full(len(states), -1, dtype=np.int64)
    dominant[segments[first]] = inv[first]
    present = peak > 0
    observed_states = dominant[present]
    all_pairs = _pairs(observed_states) - int(np.count_nonzero(
        (dominant[1:] == dominant[:-1]) & present[1:] & present[:-1]))
    matched = _pairs(states[present]*k + observed_states)
    if all_pairs or true_pairs:
        result["recurrence"] = 2*matched/(all_pairs+true_pairs)


@lru_cache(maxsize=256)
def _rater_events(marks, n):
    points = np.asarray([k for k in marks if WARM <= k < n],dtype=np.int64)
    return points, np.r_[points[1:], n]


def alarm_indices(values, detector):
    if detector:
        return np.flatnonzero(values[WARM:] == 1) + WARM
    idx = np.flatnonzero(values >= 0)
    observed = values[idx]
    alarms = idx[1:][observed[1:] != observed[:-1]]
    return alarms[alarms >= WARM]


def quality(labels, truth, detector, stationary, width=1):
    values = np.asarray(labels).reshape(-1)
    n = len(values)
    if isinstance(truth, np.ndarray) and truth.shape != (n,):
        raise ValueError("Unaligned state labels")
    result = dict.fromkeys(FIELDS, NAN)
    if n <= WARM:
        return result
    valid = values[WARM:] >= 0
    result["coverage"] = float(valid.sum()/(n-WARM))
    alarms = alarm_indices(values, detector)
    if stationary:
        result["false_rate"] = 1000.*len(alarms)/(n-WARM)
    elif isinstance(truth, np.ndarray):
        episodes = _episodes(np.asarray(truth, dtype=np.int32).tobytes())
        cuts, stop = episodes[:2]
        result.update(_change_scores(alarms,cuts,stop,width))
        if not detector:
            _state_scores(result, values, episodes, valid, width)
    else:
        per_rater = []
        for marks in truth:
            cuts, stop = _rater_events(tuple(marks), n)
            per_rater.append(_change_scores(alarms, cuts, stop, width))
        if per_rater:
            for field in per_rater[0]:
                scores = [row[field] for row in per_rater if row[field] == row[field]]
                if scores:
                    result[field] = sum(scores)/len(scores)
    return result
