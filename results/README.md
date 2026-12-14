# Market study results

[Study overview](../README.md) · [Method catalog](../catalog/README.md) · [Data and coverage](../data/README.md) · [Code and methodology](../study/README.md) · [Market leaders](../MARKETS.md)

## ETF rankings

Start with the [five rankings](../catalog/README.md) or inspect the [complete table](etf.csv) directly on GitHub. To explore the results interactively, download the repository and open [etf.html](etf.html) or the [individual method report](individual.html) in a browser. Both reports work locally.

In the single-series regime ranking, the **three-state Gaussian HMM** reference recorded the largest reduction in forecast error at **1.224%**. The binomial Markov-switching multifractal model followed at **1.115%**. The observed difference is smaller than the study’s one-percentage-point threshold for a clear lead. The [statistical results](etf_statistics.json) show the uncertainty around the rankings.

| Question | Files |
| --- | --- |
| What did each method score by ETF and frequency? | [Detailed scores](etf.json) · [CSV table](etf.csv) |
| How was each configuration selected? | [Tuning windows](etf_selection.json) · [Selection replay](selection_replay.json) |
| How stable was first place? | [Simultaneous intervals and omission analysis](etf_statistics.json) · [Comparison with iHMM](ihmm_pair.json) · [Interval checks](confidence_intervals.json) |
| Which observations were available? | [ETF coverage](etf-coverage.csv) · [Source digests](etf-sources.md5) · [Intervals](intervals.json) |
| How consistent were repeated speed measurements on SPY? | [Repeated measurements](repeated_speed.json) |
| What changed after corrections? | [Effects of the first review](effect.json) · [Differences](differences.json) |
| Did the results hold up under replay? | [Individual checks](individual.json) · [Historical checks](individual_history.json) · [Additional traces](extra_traces.json) · [Full replay](full_replay.json) |
| How were the scores checked? | [Reconciliation](reconcile.json) · [Recalculation](recalculation.json) · [Daily integration](daily_integral.json) · [Alternative daily closes](daily_observations.json) |

### Reading the data

| Field | Interpretation |
| --- | --- |
| `id`, `control` | The method identifier and a flag for reference models. Each of the three references appears in all three regime tracks. |
| `track` | `u` uses one series, `m` uses three synchronized series, and `e` uses elapsed time between price changes. |
| `task`, `rank` | `state` identifies recurring regimes and `change` detects breaks. Rank applies only within a particular track and task. |
| `score` | Percentage reduction in the continuous ranked probability score (CRPS) against the ungrouped history. A value of 1 means 1% less forecast error. |
| `cfg`, `validation_score` | The selected configuration and its mean improvement across four tuning windows. |
| `positive_assets` | Number of the eight held-out ETFs for which the method reduced forecast error. |
| `observations`, `transitions` | Observations processed across all initializations and the corresponding number of state changes or alarms after warm-up. |
| `alarms_1000` | State changes or detector alarms per 1,000 observations after warm-up. Market prices alone cannot identify false alarms. |
| `history_obs_s` | Observations processed per second across the historical replay. |
| `obs_s`, `p99_ns` | Throughput and 99th-percentile latency in nanoseconds from separate SPY measurements. |

Regime forecasts draw on completed episodes of the same state. Detector forecasts use outcomes that have become observable in the latest segment. The rankings answer different questions. Neither score measures trading profit.

[equities.py](../study/equities.py) produces the five main ETF files, [etf.html](etf.html), [etf.csv](etf.csv), [etf.json](etf.json), [etf_selection.json](etf_selection.json) and [etf_statistics.json](etf_statistics.json). The additional tables and the individual report preserve checks made during the study. Some retain intermediate values to document the impact of corrections. Use the main files for final scores. The [offline replay instructions](../study/README.md#reproduce-the-etf-study-offline) start from preserved observations.

## US100 replay

[US100 scores in CSV](us100.csv) · [US100 scores in JSON](us100.json) · [Input data](../data/README.md#us100-data-and-replay) · [Replay instructions](../study/README.md#market-replays-with-frozen-configurations)

The [replay script](../study/replay.py) applies the [frozen ETF configurations](etf_selection.json) without tuning them on US100. The single-series regime ranking was led by **ECM** (ID 137), with a **2.766%** reduction in CRPS. The US100 files use the same method identifiers as the [catalog](../catalog/README.md). Their `5m`, `60m` and `1d` fields give the score at each frequency, and `score` is the equally weighted mean of those three values.

The input contains 81,012 returns across 946 sessions from 3 January 2023 through 9 October 2026. All 367,337 selected one-minute closes matched the parallel Pepperstone NAS100 series at the corresponding UTC timestamps. The synchronized track uses US100, QQQ and SPY. Scoring begins on 27 February 2026 for both studies, but US100 ends earlier. These separate rankings do not establish a paired performance difference between the two markets.

## Six additional markets

The [market leaders](../MARKETS.md) page summarizes the seven separate replays, including US100. The following files contain the full rankings for the six markets drawn from the OANDA archives. Each uses the [configuration selected on the ETFs](etf_selection.json) without further tuning on the target market.

| Symbol | Market | Full results |
| --- | --- | --- |
| US500 | S&P 500 | [CSV](us500.csv) · [JSON](us500.json) |
| US30 | Dow Jones Industrial Average | [CSV](us30.csv) · [JSON](us30.json) |
| GER40 | Germany 40 | [CSV](ger40.csv) · [JSON](ger40.json) |
| XAUUSD | Gold against the US dollar | [CSV](xauusd.csv) · [JSON](xauusd.json) |
| EURUSD | Euro against the US dollar | [CSV](eurusd.csv) · [JSON](eurusd.json) |
| WTI | West Texas Intermediate crude oil | [CSV](wti.csv) · [JSON](wti.json) |

The six histories span 3 January 2023 through 10 December 2026. Scoring starts on 27 February 2026. Some feeds covered only part of 11 December, so all six stop on the preceding complete day. Each replay uses the US equity session, including early closes. For markets with longer or different local trading hours, the ranking describes only the sampled New York window.

In every synchronized replay the target is paired with QQQ and SPY. Each output file uses the identifiers in the [method catalog](../catalog/README.md). Compare `rank` within one market, track and task. The `5m`, `60m` and `1d` fields show whether a method’s performance depends on frequency, and `score` is their equally weighted mean. Each market has its own forecast reference and observation history.

[Data coverage](../data/README.md#six-additional-markets) · [Monthly sources](../data/market-sources.json) · [Offline replay commands](../study/README.md#market-replays-with-frozen-configurations)
