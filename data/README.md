# From market prices to observations

[Study overview](../README.md) · [Methodology and replay instructions](../study/README.md) · [Results](../results/README.md) · [Market leaders](../MARKETS.md)

The ETF study uses **6,618,239 in-session prices** from 24 US-listed funds. Aggregating these prices at three frequencies gives **1,747,590 log returns**. The counts below refer to the input series before synchronization or repeated runs with different random seeds. Seven additional markets use the configurations selected on the ETFs. Their data are kept in separate archives.

## Choose an archive

| Download | Size | What it contains |
| --- | ---: | --- |
| [etf-observations.zip](etf-observations.zip) | 14.1 MB | The 72 input series used to produce the ETF rankings, with the coverage and source manifests |
| [etf-prices.zip](etf-prices.zip) | 30.5 MB | Session prices for each of the 24 ETFs before aggregation, plus daily reference closes |
| [us100.zip](us100.zip) | 2.6 MB | The selected US100 minute closes and the three return series for the separate replay |
| [six-markets.zip](six-markets.zip) | 6.7 MB | Five-minute prices and three return series for each of US500, US30, GER40, XAUUSD, EURUSD and WTI |

For an offline replay, start with **etf-observations.zip**. Use the price archive to trace the construction of the return series. The [archive checksums](MD5SUMS) identify the distributed files. The [ETF source inventory](../results/etf-sources.md5) records the digests of 91 original provider files. Some cover additional symbols and years, so the repository distributes the extracts used here. Each source’s terms continue to apply.

### ETF file formats

- **Observations.** The archive contains `prices/{symbol}-{frequency}.npz` for each ETF and frequency, `coverage.json` for the series metadata and `sources.json` for provider file digests. Each NPZ file stores `time`, the last second of the interval in Unix time, and `x`, the difference between the natural logarithms of two successive closes. The first close establishes the starting level.
- **Prices.** The 24 CSV files contain the source bars after session filtering and the price adjustments documented below. Each row gives `timestamp_utc` at the start of the source bar, `close` and `session_end_utc` at the end of the trading session. Timestamps are Unix seconds in UTC.
- **Daily references.** The separate `daily-reference.csv` file contains the symbol, the provider’s UTC timestamp in Unix seconds and the daily closing price used for comparison.

## Replay the ETF study offline

Run these commands from [study/](../study/) in a Linux environment with the [documented dependencies](../study/README.md#environment). They work from the preserved inputs without contacting a data provider.

```text
python3 -m zipfile -e ../data/etf-observations.zip .work
python3 -B build.py
python3 -B equities.py
```

[run.py](../study/run.py) reads returns, aligns the synchronized series at common timestamps and calculates elapsed time between nonzero returns for the event track. [equities.py](../study/equities.py) writes new reports to `study/results/`, leaving the [published results](../results/) in place. Execution times depend on the processor and system load.

## ETF coverage by instrument

The first four ETFs in each asset class supplied the tuning data. The other two were held out for scoring. The last three columns count returns at each frequency.

| Symbol | Exposure | Role | Prices | 5 minutes | 1 hour | 1 day |
| --- | --- | --- | ---: | ---: | ---: | ---: |
| SPY | Equity indices | Tuning | 373,989 | 76,874 | 6,901 | 989 |
| QQQ | Equity indices | Tuning | 373,995 | 76,876 | 6,901 | 989 |
| EWG | Equity indices | Tuning | 323,850 | 76,627 | 6,901 | 989 |
| EWJ | Equity indices | Tuning | 372,537 | 76,874 | 6,901 | 989 |
| EWU | Equity indices | Held out | 329,070 | 76,739 | 6,901 | 989 |
| EWZ | Equity indices | Held out | 373,585 | 76,874 | 6,901 | 989 |
| SHY | Bonds | Tuning | 364,548 | 76,876 | 6,901 | 989 |
| IEF | Bonds | Tuning | 372,240 | 76,876 | 6,901 | 989 |
| TLT | Bonds | Tuning | 373,949 | 76,876 | 6,901 | 989 |
| LQD | Bonds | Tuning | 373,566 | 76,874 | 6,901 | 989 |
| HYG | Bonds | Held out | 372,602 | 76,720 | 6,891 | 989 |
| TIP | Bonds | Held out | 353,089 | 76,865 | 6,901 | 989 |
| FXE | Currencies | Tuning | 97,144 | 48,423 | 6,848 | 989 |
| FXB | Currencies | Tuning | 23,390 | 17,779 | 5,788 | 989 |
| FXY | Currencies | Tuning | 141,959 | 61,102 | 6,899 | 989 |
| FXF | Currencies | Tuning | 49,818 | 30,894 | 6,437 | 989 |
| FXC | Currencies | Held out | 36,563 | 25,033 | 6,388 | 989 |
| FXA | Currencies | Held out | 19,186 | 15,029 | 5,417 | 988 |
| GLD | Commodities | Tuning | 373,903 | 76,874 | 6,901 | 989 |
| SLV | Commodities | Tuning | 373,728 | 76,874 | 6,901 | 989 |
| USO | Commodities | Tuning | 371,516 | 76,873 | 6,901 | 989 |
| UNG | Commodities | Tuning | 370,909 | 76,873 | 6,901 | 989 |
| DBA | Commodities | Held out | 232,027 | 73,169 | 6,901 | 989 |
| CPER | Commodities | Held out | 171,076 | 61,007 | 6,890 | 989 |
| **Total** | | | **6,618,239** | **1,561,881** | **161,974** | **23,735** |

The collection period runs from 1 January 2023 through 12 December 2026 UTC. The first and last available sessions are 3 January 2023 and 11 December 2026. Each bar uses the last available price in its interval. Hourly bars begin on the half-hour and end no later than the session close. Missing intervals remain empty, so the duration of a step depends on market hours and liquidity.

The [detailed coverage table](../results/etf-coverage.csv) lists the first and last observation, day count, longest gap and largest absolute return in every series. The [preparation code](../study/sources.py) documents the switch from one-minute to five-minute source bars and the other transformations. HYG observations through 23 July 2024 inclusive come from the GG Addam archive. UNG prices before 24 January 2024 reflect the reverse split.

## US100 data and replay

The US100 source was a separate `GR_US100` M1 binary file containing price history only. The session filter mapped 16:30–23:00 on the broker clock to 09:30–16:00 New York time and shortened the window on early-close days. The extract covers **946 sessions**, from 3 January 2023 through 9 October 2026.

All **367,337 selected one-minute closes** matched the corresponding closes in a parallel Pepperstone NAS100 feed at the same UTC timestamps. That comparison covers the selected timestamps only.

| Series | One-minute closes | 5-minute returns | Hourly returns | Daily returns | Total returns |
| --- | ---: | ---: | ---: | ---: | ---: |
| US100 | 367,337 | 73,472 | 6,595 | 945 | **81,012** |

The [US100 archive](us100.zip) contains `us100.csv` with the columns `timestamp_utc` and `close`, plus `prices/US100-5m.npz`, `prices/US100-60m.npz` and `prices/US100-1d.npz`. After extracting the ETF observations and building the native library, run the following commands from `study/`.

```text
python3 -m zipfile -e ../data/us100.zip .work
python3 -B replay.py US100
```

[replay.py](../study/replay.py) reads the [frozen ETF configurations](../results/etf_selection.json). The synchronized track pairs US100 with QQQ and SPY. Scoring starts on 27 February 2026, the same date as the ETF evaluation, but ends earlier. Read the [US100 results](../results/README.md#us100-replay) as a separate application of the selected methods. The [methodology guide](../study/README.md#market-replays-with-frozen-configurations) explains how the replay aggregates scores.

## Six additional markets

The [six-market archive](six-markets.zip) covers three equity indices, gold, the euro against the US dollar and West Texas Intermediate crude oil. The [monthly source manifest](market-sources.json) records the URLs, dates and checksums for 288 OANDA source files published on Hugging Face by bunqi, with 48 monthly files per symbol.

The sample runs from **3 January 2023 through 10 December 2026**, the last common complete day. Some series had only partial data for 11 December. The session filter uses the same US equity calendar as the ETF study, from 09:30 to 16:00 New York time with a shorter window on early-close days. For markets with different trading hours, the sample covers only the overlap with that window.

The GER40 label refers to OANDA’s DE30/EUR series. [OANDA’s instrument description](https://www.oanda.com/uk-en/trading/instruments/germany30/) explains that the underlying German index expanded to 40 constituents in September 2021, before the study began.

### Full input history

| Symbol | Sessions | Five-minute closes | 5-minute returns | Hourly returns | Daily returns | Total returns |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| US500 | 988 | 76,740 | 76,739 | 6,888 | 987 | 84,614 |
| US30 | 988 | 76,740 | 76,739 | 6,888 | 987 | 84,614 |
| GER40 | 973 | 75,642 | 75,641 | 6,789 | 972 | 83,402 |
| XAUUSD | 988 | 76,737 | 76,736 | 6,888 | 987 | 84,611 |
| EURUSD | 988 | 76,740 | 76,739 | 6,888 | 987 | 84,614 |
| WTI | 988 | 76,739 | 76,738 | 6,888 | 987 | 84,613 |
| **Total** | | **459,338** | **459,332** | **41,229** | **5,907** | **506,468** |

Each `{SYMBOL}.csv` file contains `timestamp_utc`, the opening time of the source five-minute bar, and `close`, its closing price. The return files follow the pattern `prices/{SYMBOL}-{frequency}.npz`, with uppercase symbols and frequency codes `5m`, `60m` and `1d`. The first closing price at each frequency provides the starting level.

### Returns in the scoring period

Scoring begins on **27 February 2026**. These counts describe the available single-series returns before synchronization, event filtering or removal of incomplete forecast horizons.

| Symbol | 5 minutes | 1 hour | 1 day |
| --- | ---: | ---: | ---: |
| US500 | 15,408 | 1,383 | 198 |
| US30 | 15,408 | 1,383 | 198 |
| GER40 | 15,252 | 1,369 | 196 |
| XAUUSD | 15,405 | 1,383 | 198 |
| EURUSD | 15,408 | 1,383 | 198 |
| WTI | 15,408 | 1,383 | 198 |

### Replay the six markets

Once the ETF observations are in `study/.work/` and the native library has been built, run both commands from `study/`.

```text
python3 -m zipfile -e ../data/six-markets.zip .work
python3 -B replay.py US500 US30 GER40 XAUUSD EURUSD WTI
```

The [replay script](../study/replay.py) uses the [frozen ETF selection](../results/etf_selection.json) for each target. All synchronized runs use QQQ and SPY as the two additional inputs. See the [market leaders](../MARKETS.md) for a summary or open the [full results](../results/README.md#six-additional-markets) for the rankings by market, track and task.
