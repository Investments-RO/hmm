![When do markets change regimes? Of 128 single-series regime models, 78 improved the forecast.](figures/cover.svg)

<p align="center">
  <a href="catalog/README.md"><img width="49%" src="figures/catalog.svg" alt="Explore all 240 algorithms"></a>
  <a href="https://github.com/Investments-RO/hmm/archive/refs/heads/main.zip"><img width="49%" src="figures/download.svg" alt="Download the full study as a ZIP file"></a>
</p>

<p align="center">
  <a href="MARKETS.md">Seven market replays</a>　 / 　<a href="data/README.md">Price data</a>　 / 　<a href="study/README.md">Methods &amp; code</a>　 / 　<a href="results/README.md">Results</a>　 / 　<a href="https://marianvasile.com/">Marian Vasile ↗</a>
</p>

# Can yesterday’s market tell us what comes next?

Imagine two trading days that close at the same price. On the first, the market barely moves. On the second, it drops sharply and recovers. Would you give tomorrow’s price the same range of likely outcomes in both cases?

We compared **240 algorithms and three baselines** to find out when recognizing a market regime makes forecasts more accurate. We measured how well each method predicted returns and volatility, how quickly it processed new observations, and how its ranking changed across markets.

> **Three results worth knowing**
>
> **ETF study** · A simple Gaussian HMM reduced forecast error by **1.224%**. Binomial MSM followed at **1.115%**. The gap was too narrow to establish a reliable winner.
>
> **US100** · ECM placed first with **2.766%** lower forecast error. The Gaussian HMM ranked 20th.
>
> **Six additional markets** · Binomial MSM led on US30, GER40 and WTI. It had the highest equal-weight mean reduction across the six at **3.541%**.

For the interactive edition, extract the download and open [index.html](index.html) in a browser. The [complete catalog](catalog/README.md) and all figures are also readable directly on GitHub.

## 01　A simple model sets the pace

A regime is a period in which the market behaves in a recognizable way. A Gaussian hidden Markov model, or HMM, tracks the likelihood of three volatility levels. Binomial MSM allows fast and slow sources of volatility to change at different rates. Both use information available at the time of each forecast.

![Top six single-series regime models plus CFCP and iHMM. The Gaussian HMM leads at 1.224%, followed by binomial MSM at 1.115%.](figures/ranking.svg)

**Reading the numbers** · The continuous ranked probability score (CRPS) measures the error of a forecast that assigns probabilities to a range of outcomes. We report how much each model reduces that error compared with pooling the available history. A score of +1% means 1% less error. Negative scores mean larger errors. The experiment measures forecast quality and makes no estimate of trading profit.

| Method | What it looks for | Rank of 128 | Score |
|:--|:--|--:|--:|
| [Gaussian HMM](catalog/baselines.md#method-243) | Which of three volatility states best fits the current move | 1 | +1.224% |
| [Binomial MSM](catalog/markov.md#method-009) | Short and persistent volatility shocks at different time scales | 2 | +1.115% |
| [DP-GP](catalog/distributions.md#method-165) | A familiar shape in the recent price path | 3 | +0.950% |
| [CFCP](catalog/clustering.md#method-131) | A cluster that already contains similar market conditions | 11 | +0.704% |
| [iHMM](catalog/markov.md#method-001) | The return of a known state or the emergence of a new one | 98 | −0.141% |

**How did iHMM compare?** The Gaussian HMM beat our iHMM adaptation on all eight held-out instruments by an average of 1.365 percentage points. CFCP beat iHMM on seven, but its confidence intervals included zero. [See the paired estimates](results/ihmm_pair.json).

## 02　The average hides a split

![CRPS reduction for five models across eight instruments. The Gaussian HMM beats pooled history on all eight.](figures/etf.svg)

The Gaussian HMM beat the pooled baseline on **eight out of eight** instruments. In a direct comparison, binomial MSM won **five out of eight**. The Gaussian HMM’s larger gains on HYG, FXC and FXA were enough to put it ahead on average.

<details>
<summary><strong>See what each ticker tracks and compare both scores</strong></summary>

| Ticker and source | Exposure | Gaussian HMM | Binomial MSM |
|:--|:--|--:|--:|
| [EWU](https://www.ishares.com/us/products/239690/ishares-msci-united-kingdom-etf) | UK equities | +1.471% | +1.711% |
| [EWZ](https://www.ishares.com/us/products/239612/EWZ) | Brazilian equities | +0.643% | +1.407% |
| [HYG](https://www.ishares.com/us/products/239565/HYG) | High-yield corporate bonds | +3.809% | +1.619% |
| [TIP](https://www.ishares.com/us/products/239467/ishares-tips-bond-etf) | Inflation-protected US Treasuries | +0.762% | +0.936% |
| [FXC](https://www.invesco.com/us/en/financial-products/etfs/invesco-currencyshares-canadian-dollar-trust.html) | Canadian dollar | +0.764% | +0.571% |
| [FXA](https://www.invesco.com/us/en/financial-products/etfs/invesco-currencyshares-australian-dollar-trust.html) | Australian dollar | +0.590% | −0.807% |
| [DBA](https://www.invesco.com/us/en/financial-products/etfs/invesco-db-agriculture-fund.html) | Agricultural commodities | +0.723% | +2.430% |
| [CPER](https://www.uscfinvestments.com/cper) | Copper | +1.030% | +1.051% |

HYG is a high-yield bond ETF. FXA is an exchange-traded currency trust tracking the Australian dollar. The study uses “ETF” as a short label for this group of US-listed exchange-traded instruments.

</details>

## 03　How stable is first place?

![Omitting HYG or FXA moves binomial MSM into first place. The Gaussian HMM leads in the other six scenarios.](figures/sensitivity.svg)

We took each instrument out of the average in turn while holding the selected settings fixed. Removing either **[HYG](https://www.ishares.com/us/products/239565/HYG)** or **[FXA](https://www.invesco.com/us/en/financial-products/etfs/invesco-currencyshares-australian-dollar-trust.html)** changes the leader. We kept all eight in the main ranking because choosing what to exclude after seeing the scores would bias the comparison.

The lead of **0.109 percentage points** has a simultaneous 95% confidence interval of **−0.737 to +0.956** with 32-day average blocks and **−0.649 to +0.867** with 64-day blocks. Both include zero. [Explore the uncertainty estimates](results/etf_statistics.json).

## 04　Speed changes the trade-off

![The Gaussian HMM processed 16.41 million observations per second, compared with 2.32 million for MSM.](figures/speed.svg)

The Gaussian HMM processed about **7.1 times as many observations per second** as binomial MSM on the full history. In a separate timing run on SPY, 99% of its updates finished within 100 nanoseconds. These measurements cover model inference and exclude disk access, scoring and order execution. Results depend on hardware and implementation.

## 05　A break in the data or a return to a familiar state?

A change detector starts a fresh segment. A regime model can also recognize conditions it last saw six months ago. We rank those tasks separately.

![Top five single-series change detectors. KCP leads at 0.626%, followed by BNDM at 0.617% and E-Divisive at 0.564%.](figures/detectors.svg)

[KCP](catalog/segmentation.md#method-237) leads the single-series detectors, followed by [BNDM](catalog/segmentation.md#method-208) and [E-Divisive](catalog/segmentation.md#method-223). We can count market alarms. Without independently labeled breaks, we cannot tell which alarms were false or calculate a market F1 score.

| ETF track | Candidates | First place | Score | Obs/s |
|:--|--:|:--|--:|--:|
| [Single-series regimes](catalog/README.md#track-1) | 125 | [Gaussian HMM](catalog/baselines.md#method-243) · baseline | **+1.224%** | 16,412,556 |
| [Single-series changes](catalog/README.md#track-2) | 57 | [KCP](catalog/segmentation.md#method-237) | **+0.626%** | 351,947 |
| [Synchronized regimes](catalog/README.md#track-3) | 42 | [Gaussian HMM](catalog/baselines.md#method-243) · baseline | **+1.100%** | 16,368,137 |
| [Synchronized changes](catalog/README.md#track-4) | 15 | [Spectral detector by Bao et al.](catalog/detection.md#method-197) | **+0.867%** | 2,866,044 |
| [Event-time regimes](catalog/README.md#track-5) | 1 | [Markov-Modulated Hawkes Process](catalog/markov.md#method-028) | **+0.467%** | 8,594,941 |

Three baselines appear in each regime track, producing 249 ranked entries from 240 candidates. The event-time track has just one candidate and three baselines.

## 06　Does the leader change on US100?

![On US100, ECM ranks first, MASA second and binomial MSM third. CFCP ranks 124th.](figures/us100.svg)

[ECM](catalog/clustering.md#method-137) checks whether new observations fit inside an existing cluster. It ranked first on US100, tenth on US500 and twelfth on US30. The US100 history ends on October 9, 2026. We kept the ETF configurations fixed for every market replay.

## 07　One model wins three of six more markets

![Binomial MSM leads on US30, GER40 and WTI. Factorial HMM leads on US500, FEAC-Stream on gold and the Gaussian HMM on EURUSD.](figures/markets.svg)

| Market | Regime leader | Score | 5 min | 1 hour | Daily | Obs/s |
|:--|:--|--:|--:|--:|--:|--:|
| [US100](results/us100.csv) | [ECM](catalog/clustering.md#method-137) | **+2.766%** | +4.708% | +0.508% | +3.082% | 4,108,853 |
| [US500](results/us500.csv) | [Factorial HMM](catalog/markov.md#method-011) | **+4.021%** | +4.711% | +3.585% | +3.767% | 16,725,357 |
| [US30](results/us30.csv) | [Binomial MSM](catalog/markov.md#method-009) | **+2.300%** | +5.002% | +1.914% | −0.017% | 2,422,722 |
| [GER40](results/ger40.csv) | [Binomial MSM](catalog/markov.md#method-009) | **+3.092%** | +4.993% | +2.776% | +1.507% | 2,263,426 |
| [XAUUSD](results/xauusd.csv) | [FEAC-Stream](catalog/clustering.md#method-130) | **+5.544%** | +3.385% | +4.201% | +9.048% | 2,107,242 |
| [EURUSD](results/eurusd.csv) | [Gaussian HMM](catalog/baselines.md#method-243) | **+3.650%** | +2.937% | +0.577% | +7.435% | 16,391,458 |
| [WTI](results/wti.csv) | [Binomial MSM](catalog/markov.md#method-009) | **+5.072%** | +5.284% | +6.197% | +3.737% | 2,366,589 |

The six additional series run through December 10, 2026. We used the US cash-equity session for all seven replays, including gold, currencies, German equities and oil. These results cover that part of the day. **[See all five tracks in each market](MARKETS.md)**.

## Find a method

Each profile explains the idea, what it can pick up in financial data, how we implemented it, its limitations and its results. Every candidate links to a research source and the implementation used here.

| ID | Family | Profiles |
|:--|:--|--:|
| 001–030 | [Markov models and latent dynamics](catalog/markov.md) | 30 |
| 031–052 | [Thresholds, memory and transitions](catalog/thresholds.md) | 22 |
| 053–070 | [Market regimes and jump models](catalog/jumps.md) | 18 |
| 071–092 | [Temporal segmentation and sequence patterns](catalog/sequences.md) | 22 |
| 093–110 | [Recurrence and dynamic networks](catalog/networks.md) | 18 |
| 111–140 | [Incremental clustering](catalog/clustering.md) | 30 |
| 141–150 | [Self-organization and prototypes](catalog/prototypes.md) | 10 |
| 151–168 | [Distributions, curves and time series shapes](catalog/distributions.md) | 18 |
| 169–205 | [Online change detection](catalog/detection.md) | 37 |
| 206–240 | [Distribution shifts and segmentation](catalog/segmentation.md) | 35 |
| 241–243 | [Reference models](catalog/baselines.md) | 3 |

## How the comparison works

1. **Build history** · Observations from January 3, 2023 through May 14, 2025 establish the initial history at five-minute, hourly and daily frequencies.
2. **Select settings** · From May 15, 2025 through February 26, 2026, we compare 720 candidate configurations over four windows on 16 instruments.
3. **Score forecasts** · From February 27 through December 11, 2026, we evaluate eight held-out instruments. Each of the 144 combinations of instrument, frequency, horizon (1, 5 or 20 observations) and target gets equal weight.
4. **Quantify uncertainty** · We draw 10,000 calendar resamples for each of two average block lengths. The evaluation period was examined during development. Independent confirmation requires fresh data.

The results apply to the online adaptations in this repository. Implementations by the original authors or in a live system can differ.

**[Download the price data](data/README.md)** · [Individual checks](results/individual.html) · [C++ and Python](study/README.md) · [Figures](figures/) · [Earlier mixed-data study](archive/README.md)

Investments-RO　 / 　Quantitative Research　 / 　December 14, 2026　 / 　[marianvasile.com](https://marianvasile.com/)
