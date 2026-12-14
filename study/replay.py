import argparse
from pathlib import Path
import time
import numpy as np

import run
import equities
from analysis import read, write_csv
from run import ARM, CUTS, IDS, PERIODS, RESULTS, arm, control, data_for, detection, seeds
from quality import alarm_indices, WARM


def replay(job):
    symbol, pick = job
    i, track, cfg = pick['id'], pick['track'], pick['cfg']
    count = observed = elapsed = exposure = 0
    scores = {}
    for freq in PERIODS:
        times, x, v = data_for(symbol, freq, track)
        start = int(np.searchsorted(times, CUTS[1]))
        end = len(times)
        days = (times[start:] - run.START) // 86400
        losses = np.zeros((6, run.DAYS, 2))
        for seed in seeds(i):
            t0 = time.perf_counter_ns()
            labels = run.infer(i, x, cfg, seed)
            elapsed += time.perf_counter_ns() - t0
            observed += end
            exposure += end - WARM
            count += len(alarm_indices(labels, detection(i)))
            if detection(i):
                losses += equities.points(v, labels, start, end, days, 'market')
            else:
                for j, horizon in enumerate(run.HORIZONS):
                    for vol in (0, 1):
                        pair = run.loss_series(v, labels, start, end, horizon, vol)
                        for col in (0, 1):
                            losses[2*j + vol, :, col] += np.bincount(days, weights=pair[:, col], minlength=run.DAYS)
        losses /= len(seeds(i))
        sums = losses.sum(axis=1)
        if not np.isfinite(sums).all() or np.any(sums[:, 1] <= 0):
            raise ValueError((i, track, freq))
        scores[freq] = float(100 * (1 - (sums[:, 0] / sums[:, 1]).mean()))
    return dict(symbol=symbol, id=i, name=run.METHODS[i]['name'], track=track, task=run.METHODS[i]['task'], cfg=cfg, control=control(i),
                score=float(np.mean(list(scores.values()))), **scores, history_obs_s=1e9*observed/elapsed,
                observations=observed, transitions=count, alarms_1000=1000*count/exposure)


def main():
    parser = argparse.ArgumentParser(description='Replay the frozen ETF configurations on additional markets.')
    parser.add_argument('symbols', nargs='+', choices=run.REPLAY_MARKETS)
    symbols = parser.parse_args().symbols
    menu = read(Path('../results/etf_selection.json'))
    picks = [options[0] for options in menu]
    expected = {(i, t) for i in IDS for t in (ARM if control(i) else [arm(i)])}
    if len(picks) != len(expected) or {(p['id'], p['track']) for p in picks} != expected:
        raise ValueError('Incomplete frozen selection')
    RESULTS.mkdir(exist_ok=True)
    with run.mp.get_context('fork').Pool(len(run.CORES), initializer=run.bind) as pool:
        for symbol in dict.fromkeys(symbols):
            rows = list(pool.imap_unordered(replay, [(symbol, pick) for pick in picks]))
            publish(symbol, rows)


def publish(symbol, rows):
    ordered = []
    for track in ARM:
        for task in ('state', 'change'):
            group = [r for r in rows if r['track'] == track and r['task'] == task]
            group.sort(key=lambda r: (-r['score'], r['id']))
            for rank, r in enumerate(group, 1):
                ordered.append(dict(rank=rank, **r))
    write_csv(symbol.lower()+'.csv', ordered, list(ordered[0]))
    run.save(RESULTS/(symbol.lower()+'.json'), ordered)


if __name__ == '__main__':
    main()
