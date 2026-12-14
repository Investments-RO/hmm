# Market regimes and distribution changes

[Study overview](../README.md) · [ETF report](../results/etf.html) · [Method catalog](../catalog/README.md) · [Data guide](../data/README.md) · [Market leaders](../MARKETS.md)

The main question is whether a regime label helps predict the distribution of future ETF returns and volatility. Start with **regime identification on a single series** in the [ETF report](../results/etf.html). That ranking includes the sticky iHMM and the three reference models. Separate rankings cover synchronized series, event times and change detection.

The C++20 and Python experiment runs independently of any trading application, database, signals or trading parameters. The ETF ranking uses public price data. Separate replays use archived price histories for seven additional markets.

## Reproduce the ETF study offline

The repository preserves the actual observations used in the published comparison. Once the files and software dependencies are available locally, the ETF run requires no API key or network connection.

| Archive | Contents | Use |
| --- | --- | --- |
| [etf-observations.zip](../data/etf-observations.zip) | 72 input series, `coverage.json` and `sources.json` | Replay the published experiment from the same observations |
| [etf-prices.zip](../data/etf-prices.zip) | Session-filtered prices for 24 ETFs and the daily closing prices used for comparison | Inspect the inputs before aggregation and trace the construction of returns |

The observation archive contains 1,747,590 log returns derived from 6,618,239 in-session prices. Each `prices/{symbol}-{frequency}.npz` file contains `time`, the last second of the interval in Unix time, and `x`, the change in the natural logarithm of the closing price. The first close establishes the starting level. The [coverage table](../results/etf-coverage.csv) records the available observations and gaps in each series.

### Environment

The published run used Linux x86-64, Python 3.12, NumPy 2.2.6, PyArrow 20.0.0, GCC 14 and the IANA time zone database. [build.py](build.py) uses `g++` on the system path by default. Set `CXX` to select another compatible compiler. For a locally extracted AlmaLinux GCC 14 installation, `GXX_ROOT` can point to the directory containing the extracted `usr` tree.

### Run from the repository’s `study/` directory

Use a clean working directory so the ETF inputs remain separate from any broader diagnostic run. The first command extracts the observations into `study/.work/`. The next two build the native library and timing executable, then run configuration selection, final evaluation and reporting.

```text
python3 -m zipfile -e ../data/etf-observations.zip .work
python3 -B build.py
python3 -B equities.py
```

The runner uses up to 20 worker processes by default. The published run used 22 workers, with one BLAS thread and one OpenMP thread per worker. To request those settings on a Linux host with enough available cores, use the following command for the final step.

```text
REGIME_CPUS=22 OPENBLAS_NUM_THREADS=1 MKL_NUM_THREADS=1 OMP_NUM_THREADS=1 python3 -B equities.py
```

New outputs go to `study/results/`. The [published results](../results/README.md) remain in the repository’s top-level `results/` directory. The working directory holds binaries, cached losses, predictions and intermediate files. The runner reuses per-ETF results when the configuration and input signature match. Hardware, compiler settings and system load can affect timing.

The [archive checksums](../data/MD5SUMS) identify the distributed data files. The [source inventory](../results/etf-sources.md5) records MD5 digests of the original provider files. The working copy of the input manifest is `.work/sources.json`. Full provider archives and intermediate results stay outside Git. Keeping the original downloads, including Yahoo Finance responses, matters when reconstructing the source collection because providers can revise or withdraw intraday data. The preserved observation files let readers replay the ranking without repeating that collection.

## What enters the comparison

The [method registry](methods.json) contains 168 regime identification methods and 72 change detectors. Each candidate enters one input track. Three reference models enter all three tracks, giving 249 entries for 240 candidates.

| Input track | Candidates | What the method sees |
| --- | ---: | --- |
| Single series | 182 | Returns for one target instrument |
| Three synchronized series | 57 | Returns for a target and two peers between common timestamps |
| Event times | 1 | Elapsed time between bars with nonzero returns |

The references are one permanent state, rolling volatility terciles and a three-state Gaussian hidden Markov model. Candidate names and paper links identify the source ideas. The [annotated catalog](../catalog/README.md) and the `variant` field in [etf.json](../results/etf.json) describe the chronological implementations evaluated here. Some are substantial simplifications. For example, the sticky iHMM samples one sequential trajectory and caps the state space at 48. The results apply to these implementations and cannot establish the performance of the original authors’ software or a production deployment.

## ETF selection and evaluation

[equities.py](equities.py) uses prices from 24 US-listed ETFs for configuration selection and ranking. External labels, controlled simulations, F1 scores, alarms on noise and cryptocurrency returns play no part in choosing the ETF leader.

| Exposure | Configuration selection | Held-out evaluation |
| --- | --- | --- |
| Equity indices | SPY, QQQ, EWG, EWJ | EWU, EWZ |
| Bonds | SHY, IEF, TLT, LQD | HYG, TIP |
| Currencies | FXE, FXB, FXY, FXF | FXC, FXA |
| Commodities | GLD, SLV, USO, UNG | DBA, CPER |

### Chronological split

| Phase | Dates | Purpose |
| --- | --- | --- |
| Development and initialization | 1 January 2023 through 14 May 2025 | Accumulate history and initialize the models |
| Configuration selection | 15 May 2025 through 26 February 2026 | Compare configurations in four consecutive windows on the 16 designated ETFs |
| Final evaluation | 27 February 2026 through the last available session | Rank the selected configurations on the eight held-out ETFs |

Each candidate has three configurations, giving 720 candidate configurations. Each reference uses its fixed central configuration. Stochastic methods use ten predetermined seeds. A single configuration is chosen for each candidate by its mean percentage improvement across the four equally weighted selection windows. Ties favor the central configuration. A forecast whose outcome extends beyond a selection window is excluded from that window.

The final replay runs each selected configuration across all 24 ETFs. Only the eight held-out targets contribute to the final score. The model processes each series in chronological order, including its earlier history, and the decision time is the observation at which the model emits its answer. The final window excludes incomplete outcomes at the end of each series.

### Forecasts and scoring

The continuous ranked probability score (CRPS) measures the error of a forecast distribution against the realized value. Lower raw CRPS is better. The reported score is the percentage reduction in CRPS relative to the empirical distribution of all available outcomes for the same instrument, frequency, horizon and target.

At decision time `t`, an outcome from time `i` is available only if `i + h ≤ t`, where `h` is the forecast horizon. A decision at `t` forecasts observations `t + 1` through `t + h`. The two targets are cumulative log return and the square root of the sum of squared log returns over that interval. Both are evaluated at 1, 5 and 20 observations.

- **Regime identification** uses matured outcomes from previous episodes of the current state. The ongoing episode is excluded from this conditional sample.
- **Change detection** starts a fresh segment at each alarm and uses only matured outcomes from the latest segment. There is no assumption that a segment repeats an earlier regime.

Both approaches blend the conditional sample with the ungrouped reference distribution. With `n` eligible outcomes, the conditional sample receives weight `n / (n + 50)` and the reference receives `50 / (n + 50)`. With no eligible sample, the reference supplies the entire forecast. The implementation is in [scoring.hpp](scoring.hpp).

For each combination of ETF, frequency, horizon and target, the score is `100 × (1 − total model CRPS / total reference CRPS)`. The final score is the equally weighted mean across **8 ETFs × 3 frequencies × 3 horizons × 2 targets = 144 combinations**. This gives a daily series the same weight as a five-minute series. Ranking uses unrounded values, and the highest reduction ranks first.

The two tasks answer different questions and have separate rankings. The frequency of alarms after the first 64 observations is directly observable. Without independent labels for market changes, the ETF study cannot identify false alarms or measure F1. The scores quantify forecast error and do not estimate trading profit.

### Uncertainty and sensitivity

The analysis resamples 10,000 shared calendars of days at each of two mean block lengths, 32 and 64 days. A common calendar preserves the pairing of methods and instruments within each draw. Simultaneous 95% intervals cover score differences across the field within each ranking. The critical value comes from the maximum absolute standardized pairwise difference in each centered bootstrap sample.

A first-place score alone does not establish a clear lead. For the ETF study, a candidate must have a positive overall score and positive scores in all four asset classes. The simultaneous lower bound on its lead over each competitor must exceed one percentage point under both block lengths. The same candidate must remain first when each ETF and each asset class is omitted in turn.

The leave-one-ETF-out calculation removes the ETF as a target from the average. In the synchronized track it can still supply an input channel for another target. The [statistics file](../results/etf_statistics.json) records the intervals and sensitivity results. The study is exploratory because the final period was already examined in the broader comparison. Independent confirmation requires fresh data.

## Market replays with frozen configurations

[replay.py](replay.py) applies the ETF configurations to seven additional markets. It reads the published [etf_selection.json](../results/etf_selection.json), takes the first entry in each configuration menu and checks that every expected method and track is present. None of the seven target histories enters configuration selection. Each method still updates its internal state as observations arrive.

Start in `study/` with the ETF observations extracted and the native library built. The two commands below complete that preparation if you skipped the ETF run. The published configuration file makes it possible to replay a market without rerunning ETF selection.

```text
python3 -m zipfile -e ../data/etf-observations.zip .work
python3 -B build.py
```

### US100

```text
python3 -m zipfile -e ../data/us100.zip .work
python3 -B replay.py US100
```

The [US100 archive](../data/us100.zip) contains 367,337 checked one-minute session closes from 3 January 2023 through 9 October 2026. They yield 81,012 returns across the three frequencies. The [data guide](../data/README.md#us100-data-and-replay) explains how the broker clock was mapped to New York time and how the closes were checked against a parallel feed.

### US500, US30, GER40, XAUUSD, EURUSD and WTI

```text
python3 -m zipfile -e ../data/six-markets.zip .work
python3 -B replay.py US500 US30 GER40 XAUUSD EURUSD WTI
```

The [six-market archive](../data/six-markets.zip) preserves the selected five-minute prices and the three return series for each symbol. The [source manifest](../data/market-sources.json) records the URLs, dates and checksums of 288 monthly OANDA files published by bunqi on Hugging Face. The sample begins on 3 January 2023. It ends on 10 December 2026, the last common complete day, because some series had only partial coverage on 11 December. The [coverage table](../data/README.md#six-additional-markets) lists counts by symbol and frequency.

### Common replay protocol

All seven replays use the ETF trading calendar and the 09:30–16:00 New York window, shortened on early-close days. For GER40, currencies, gold and oil, this window captures only the part of the trading day that overlaps the US equity session. The synchronized track pairs each target with QQQ and SPY, using only common timestamps. The single-series and event tracks use the target alone.

Scoring starts on 27 February 2026 for every market. Each frequency receives the mean score across two targets and three horizons. The three frequency scores carry equal weight in the market score. The earlier cutoffs and differing availability of observations preclude a paired comparison with the full ETF result.

The runner writes one CSV and one JSON file per symbol in `study/results/`, using lowercase filenames such as `us500.csv` and `us500.json`. See the [market leaders](../MARKETS.md) for a summary and the [results guide](../results/README.md#six-additional-markets) for the full files.

## Market data and time conventions

### ETF prices

The collection spans 1 January 2023 through 12 December 2026 UTC. The first and last available ETF sessions are 3 January 2023 and 11 December 2026. [sources.py](sources.py) records the source revisions, calendar and transformations.

- **Main sources.** [Syncster](https://huggingface.co/datasets/syncster-data/historical-market-data) supplies one-minute prices through 23 October 2026. Yahoo Finance supplies five-minute prices for the remaining sessions, starting on 26 October.
- **HYG.** From 3 January 2023 through 23 July 2024 inclusive, the last intraday quote from Syncster differed by more than 1% from the [Yahoo Finance daily close](https://finance.yahoo.com/quote/HYG/history/) in 390 sessions. Those sessions use [GG Addam OHLCV-1m](https://huggingface.co/datasets/ggaddam/OHLCV-1m/tree/ef1551b11d8ee3e35c7521cf36deee155b43e77d/data). Two minutes in that extract had duplicate records. A stable sort preserves source order, and the last record for each minute is retained. The common sources apply from 24 July 2024.
- **Closing price check.** For every ETF and available session, the last intraday quote is compared with the daily Yahoo Finance close. A missing reference or a discrepancy above 1% stops data preparation. Agreement at the close cannot verify every intraday observation.
- **Market hours.** Regular trading runs from 9:30 a.m. to 4 p.m. New York time, with a 1 p.m. close on short sessions. The fixed calendar incorporates the exchange schedules for [2023–2025](https://ir.theice.com/press/news-details/2022/NYSE-Group-Announces-2023-2024-and-2025-Holiday-and-Early-Closings-Calendar/default.aspx) and [2026](https://ir.theice.com/press/news-details/2023/NYSE-Group-Announces-2024-2025-and-2026-Holiday-and-Early-Closings-Calendar/default.aspx) and excludes 9 January 2025.
- **Price adjustments.** UNG prices before 24 January 2024 reflect the [reverse split](https://www.sec.gov/Archives/edgar/data/1376227/000117120024000010/i24014_ung-8k.htm). Returns measure price changes and exclude reinvested dividends.

### From prices to observations

The study uses five-minute, hourly and daily bars. Each interval takes its last available close. Hourly bars begin on the half-hour, and a bar ends no later than the session close. A bar’s timestamp is the final second of its interval. Empty intervals remain empty. A horizon counts available observations, so the elapsed time can vary with liquidity, weekends and holidays.

[run.py](run.py) intersects timestamps for the synchronized track and computes returns between common endpoints. Within each asset class, each tuning ETF uses the next two tuning ETFs in cyclic order. Each held-out ETF uses the other held-out ETF in its class and the first tuning ETF in that class. For event time, the input is the elapsed time between successive bars with nonzero returns, and the forecast targets use the corresponding returns.

## Execution speed

The short benchmark measures throughput on three passes over 20,000 observations from the five-minute SPY series in the corresponding track. The reported rate is the median, with the process pinned to one Intel Xeon Gold 5412U core in the published run. A separate timed pass measures per-observation latency. The 99th percentile is the time within which 99% of measured steps finished.

Historical throughput divides all processed observations by accumulated inference time across every initialization and all 24 ETFs. It excludes CRPS calculation and disk reads and writes. The short benchmark and historical throughput therefore measure different workloads. Neither includes order execution.

The files in `.work/market/*.npz` preserve state labels in observation order, daily losses and inference times. Detector results use a separate cache under `.work/etf/`. The [individual method report](../results/individual.html) provides a method-by-method view.

## Broader diagnostic study

This optional analysis adds annotated series, controlled processes and six cryptocurrency pairs. It answers separate questions about label quality and alarm behavior. The ETF-only ranking above is independent of those criteria.

### Collection and execution

Full collection requires network access to the data providers and rewrites the working series. Run it in a separate working copy if you want to preserve the offline ETF workspace. With the native library built, run these commands from `study/`.

```text
python3 -B sources.py
python3 -B run.py
python3 -B analysis.py
```

- [Binance Public Data](https://github.com/binance/binance-public-data) supplies six USDT spot pairs. Collection uses monthly archives through November 2026 and daily archives through 12 December 2026, the last complete UTC day at collection.
- [TSB-SEG](https://github.com/fchavelli/TSB-SEG), [TCPD](https://github.com/alan-turing-institute/TCPD) and controlled processes provide series with annotations or known regimes. [quality.py](quality.py) defines source separation, sample selection and subsampling. Real ETF regimes have no assumed ground-truth labels.
- The first four instruments in each of five classes supply 20 known instruments, or 60 series across the three frequencies. Two instruments per class are held out. The dates follow the ETF split. The ten held-out instruments yield 180 equally weighted combinations of instrument, frequency, horizon and target.
- Separate annual diagnostics include earlier periods for the held-out instruments. They reserve 120 initial observations and exclude outcomes that extend beyond the year being scored.

### Label quality and alarms

Each candidate has three configurations. The diagnostic study selects one configuration per objective before final evaluation. Stochastic methods use the same ten predetermined initializations. Coverage is measured after 64 warm-up observations. Eligibility requires at least 99% coverage and no more than one alarm per 1,000 observations on controlled stationary noise.

For F1, each annotated change can match one alarm from the change itself through five observations later, ending before the next change. Gradual changes also allow the duration of the transition. A state change counts as an alarm. The alarm objective compares all 240 candidates, first minimizing the number of detection criteria violated, then maximizing F1. Ties favor the central configuration.

If alarms occur without a marked event, both F1 and precision are zero. When there are neither marked events nor alarms, F1 is undefined and the case is counted separately. TCPD applies this rule to each annotator. The study also reports alarms on series for which no annotator recorded a change and the time to the first alarm on noise, capped at the end of the observation period. Only controlled noise determines the one-per-1,000 threshold.

### Regime selection

All 504 regime configurations run on the 60 known series. In addition to the detection criteria, strict qualification requires a positive adjusted Rand index (ARI). Each F1 score for changes, recurring states and novel states must be within 0.05 of the best reference selected for that metric during tuning, or better.

The four tuning windows receive equal weight. Outcomes that cross a window boundary are excluded. Selection gives priority to the following tiers in order.

1. Configurations meeting every strict requirement.
2. Configurations meeting the criteria against references that also satisfy the detection requirements.
3. Configurations meeting the detection requirements alone.
4. All remaining configurations.

Within each tier, the highest mean CRPS reduction wins. Label quality breaks ties, followed by proximity to the central configuration. The alternative comparison against qualifying references is reported separately. If only the permanent state qualifies, that comparison supplies weak evidence and cannot establish a winner.

Every method runs on the historical data, including methods that fail qualification. For regime methods, historical observations and throughput refer to the selected regime configuration. The alarm ranking uses the detection configuration for F1, annotation agreement and speed.

### Statistical interpretation

The broader market comparison uses the same forecast targets, maturity rules, reference weight of 50 observations and paired calendar bootstrap as the ETF study. A clear lead requires simultaneous lower bounds above one percentage point at mean block lengths of both 32 and 64 days, positive scores in at least four classes and a stable leader when each asset class is removed.

F1 comparisons resample families of annotated series. The analysis also removes one family at a time to see whether the leading detector changes. Results that depend on a single family or asset class remain descriptive. The study makes no claim of 80% statistical power or independent validation following code corrections.

## Output files

The scripts write to the local `study/results/` directory. The links below open the corresponding published ETF files.

| File | Contents |
| --- | --- |
| [etf.html](../results/etf.html), [etf.csv](../results/etf.csv) | ETF rankings, forecast scores and speed |
| [etf_selection.json](../results/etf_selection.json) | Scores for all 720 candidate configurations and the fixed references |
| [etf_statistics.json](../results/etf_statistics.json) | Simultaneous intervals and ranking sensitivity |
| [etf.json](../results/etf.json) | Selected configurations, method details and scores by target ETF and frequency |
| `us100`, `us500`, `us30`, `ger40`, `xauusd`, `eurusd`, `wti` in CSV and JSON | Separate market replays with the ETF configurations held fixed |
| `report.html` | Broader diagnostic report with method details, instrument and frequency filters, and speed charts |
| `ranking.csv` | Metrics, eligibility, annual results, timing and memory |
| `validation.csv` | All 504 regime configurations, four tuning scores, selection decisions and unmet criteria |
| `alarms.csv` | Configurations and measurements for the separate detection objective |
| `instruments.csv` | Results by instrument and frequency, activity after initialization, and median and 95th percentile elapsed time for each horizon |
| `coverage.json` | Calendar, observation counts and gaps |
| `calibration.json`, `selected.json`, `alarm_selected.json`, `qualification.json` | Evaluated configurations, selections and reasons for exclusion |
| `statistics.json`, `annotations.json` | Simultaneous intervals, sensitivity and agreement between annotators |
| `run.json`, `methods.json`, `report.json` | Run identifier, implementation variants and report data |
