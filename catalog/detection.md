# Online change detection

[Study](../README.md) · [All rankings](README.md) · [Market replays](../MARKETS.md) · [Methodology](../study/README.md)

When does the evidence justify raising an alarm? Each detector processes the information available at the time of its decision.

The score measures how much the method reduced forecast error (CRPS) relative to pooled history. The count out of eight shows how many instruments improved. Speed covers the full input history. Each profile describes our adaptation. The linked paper identifies the original idea.

[BOCPD](#method-169) · [Signature MMD by Issa and Horvath](#method-170) · [Shewhart](#method-171) · [CUSUM](#method-172) · [EWMA](#method-173) · [Shiryaev-Roberts](#method-174) · [FMA](#method-175) · [ADWIN](#method-176) · [KSWIN](#method-177) · [FOCuS](#method-178) · [OCD](#method-179) · [Gösmann, Stoehr, Heiny and Dette](#method-180) · [QT-EWMA](#method-181) · [NEWMA](#method-182) · [MMDEW](#method-183) · [Online RFF-MMD](#method-184) · [Scan B](#method-185) · [Online Kernel CUSUM](#method-186) · [Sequential k-NN](#method-187) · [NOUGAT](#method-188) · [Incremental LSDD](#method-189) · [DAWIDD](#method-190) · [PCA-CD](#method-191) · [HDDDM](#method-192) · [ClaSS](#method-193) · [FLOSS](#method-194) · [SCUSUM](#method-195) · [Subspace-CUSUM](#method-196) · [Spectral detector by Bao et al.](#method-197) · [Backward Confidence Sequences](#method-198) · [Mixture e-detector](#method-199) · [Inductive Conformal Martingales](#method-200) · [Contrastive detector by Goldman et al.](#method-201) · [NN-CUSUM](#method-202) · [PL-CUSUM](#method-203) · [Predictive Rank Martingale](#method-204) · [MOUSSE with sequential detection](#method-205)

## Method 169

### BOCPD

With each new return, the detector updates the probability that a change occurred within the last five observations. After a quiet stretch, several unusual returns in a row may suggest the market has entered a different regime.

**Implementation** · Bayesian online change point detection uses a Student’s t predictive distribution, a normal-inverse-gamma prior and a constant change probability of 0.005 per step.

**Limitation** · Run lengths of 64 or more share one bucket. The detector waits for 12 updates before checking the combined probability of run lengths one through five.

Single-series changes · **31 of 57** · **+0.252%** · 4/8 positive · 948,401 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | −0.633% | +0.825% | +0.281% | +1.388% | +7.275% | +0.582% | +5.037% |

[Research paper](<https://arxiv.org/abs/0710.3742>) · [Source code](../study/detectors.hpp) · [ETF ranking](README.md#track-2)

## Method 170

### Signature MMD by Issa and Horvath

The detector records the order and size of moves in eight-point paths, then compares the latest three paths with the previous five. Periods with similar cumulative returns can differ in how gains and losses unfold over time.

**Implementation** · A linear kernel measures maximum mean discrepancy (MMD) between time and value path signatures through order two, augmented with selected third-order integrals.

**Limitation** · Each path covers eight observations, and the representation retains only some third-order terms.

Single-series changes · **6 of 57** · **+0.482%** · 5/8 positive · 6,659,597 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | −0.143% | +0.482% | +0.097% | +0.280% | +6.558% | +2.622% | +5.194% |

[Research paper](<https://arxiv.org/abs/2306.15835>) · [Source code](../study/detectors.hpp) · [ETF ranking](README.md#track-2)

## Method 171

### Shewhart

The detector compares each return with upper and lower limits set at equal distances from the reference mean. One unusually large move can trigger an alert, even if the market immediately settles back into its usual range.

**Implementation** · A two-sided Shewhart chart applies fixed control limits to standardized observations within each monitoring period.

**Limitation** · After an alarm, the detector estimates the new reference mean and scale from just 16 observations.

Single-series changes · **34 of 57** · **+0.238%** · 5/8 positive · 67,659,439 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | −1.747% | −0.841% | −0.043% | +1.107% | +9.466% | +1.577% | +7.337% |

[Research paper](<https://www.itl.nist.gov/div898/handbook/mpc/section2/mpc221.htm>) · [Source code](../study/detectors.hpp) · [ETF ranking](README.md#track-2)

## Method 172

### CUSUM

Two running totals track upward and downward departures from the mean, allowing for a small amount of ordinary variation at each step. A string of modest gains can stand out even when no individual return looks unusual.

**Implementation** · Two one-sided Gaussian CUSUM statistics accumulate standardized deviations in opposite directions and reset to zero whenever their totals turn negative.

**Limitation** · The target shift is fixed at one standard deviation in every configuration.

Single-series changes · **45 of 57** · **+0.060%** · 3/8 positive · 66,620,136 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | −1.686% | −0.858% | +0.010% | +1.054% | +7.930% | +0.330% | +7.187% |

[Research paper](<https://www.itl.nist.gov/div898/handbook/pmc/section3/pmc323.htm>) · [Source code](../study/detectors.hpp) · [ETF ranking](README.md#track-2)

## Method 173

### EWMA

At each step, the running average moves one fifth of the way toward the latest observation and triggers an alert if it crosses either limit. This smoothing can reveal a gradual shift in average returns amid frequent reversals.

**Implementation** · A two-sided exponentially weighted moving average gives the current standardized observation a weight of 0.20.

**Limitation** · All configurations use the same smoothing rate, so only the alarm threshold changes.

Single-series changes · **46 of 57** · **+0.050%** · 3/8 positive · 64,779,450 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | −1.826% | −0.706% | −0.074% | +1.057% | +9.639% | +0.305% | +6.937% |

[Research paper](<https://itl.nist.gov/div898/software/dataplot/refman1/auxillar/ewma.htm>) · [Source code](../study/detectors.hpp) · [ETF ranking](README.md#track-2)

## Method 174

### Shiryaev-Roberts

Two scores track how strongly successive observations support an upward or downward shift of one standard deviation from the reference mean. Several returns pointing in the same direction can reveal a shift even when its starting point is unclear.

**Implementation** · The two-sided Gaussian implementation updates separate likelihood ratios for shifts of plus and minus one standard deviation and monitors the larger score.

**Limitation** · Both running scores are capped at 10⁸⁰, well above the alarm thresholds.

Single-series changes · **54 of 57** · **−0.065%** · 4/8 positive · 35,145,454 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | −1.686% | −0.858% | +0.009% | +0.797% | +9.616% | +0.560% | +7.187% |

[Research paper](<https://cran.r-project.org/web/packages/RegimeChange/readme/README.html>) · [Source code](../study/detectors.hpp) · [ETF ranking](README.md#track-2)

## Method 175

### FMA

The detector adds the last eight returns and compares their sum with the expected total for that period, allowing for the usual variability. A short run of moves in one direction can stand out until those observations leave the window.

**Implementation** · A two-sided Gaussian moving sum monitors the deviation of eight consecutive observations from their expected total.

**Limitation** · The window always spans eight observations, which limits how long a brief event affects the score.

Single-series changes · **56 of 57** · **−0.159%** · 4/8 positive · 67,787,833 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | −1.341% | −0.706% | −0.081% | +0.785% | +9.610% | +0.347% | +7.038% |

[Research paper](<https://arxiv.org/abs/2210.17342>) · [Source code](../study/detectors.hpp) · [ETF ranking](README.md#track-2)

## Method 176

### ADWIN

The detector compares the means of two parts of a moving window and retains the recent part when their difference crosses a statistical threshold. After a level shift, the reference history can shrink to reflect new market conditions more quickly.

**Implementation** · This adaptation maps up to 64 values into the unit interval and retains the first significant recent segment, with at least six observations on either side of the split.

**Limitation** · The search starts with the shortest eligible recent segment and caps the threshold multiplier at 1.10. No alerts occurred in the full market replay. A separate review of 92,378,046 candidate splits found a peak of 90.46% of the most permissive threshold on five-minute DBA data. The original thresholds were kept.

Single-series changes · **50 of 57** · **0.000%** · 0/8 positive · 1,215,360 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | 0.000% | 0.000% | 0.000% | 0.000% | 0.000% | 0.000% | 0.000% |

[Research paper](<https://doi.org/10.1137/1.9781611972771.42>) · [Source code](../study/detectors.hpp) · [ETF ranking](README.md#track-2)

## Method 177

### KSWIN

Every other step, the detector compares the latest 16 returns with 16 values drawn at random from the preceding 48. An alert may indicate that moderate losses have become more frequent, even if large moves remain rare.

**Implementation** · A two-sample Kolmogorov-Smirnov statistic compares the recent window with a reference sample drawn without replacement.

**Limitation** · Each evaluation uses one random reference sample, so the result can vary across runs.

Single-series changes · **14 of 57** · **+0.377%** · 5/8 positive · 2,578,790 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | −0.032% | +0.452% | +0.504% | +0.814% | +6.928% | +1.781% | +5.789% |

[Research paper](<https://ugurdar.github.io/datadriftR/reference/KSWIN.html>) · [Source code](../study/detectors.hpp) · [ETF ranking](README.md#track-2)

## Method 178

### FOCuS

The algorithm keeps only the points in the cumulative return history that could still mark the start of the strongest departure from the mean. A sudden jump and a slower drift can emerge over different periods without a preset window length.

**Implementation** · Gaussian FOCuS maintains two convex hulls of cumulative sums to search for positive and negative shifts of unknown size.

**Limitation** · The baseline mean stays fixed between recalibrations.

Single-series changes · **53 of 57** · **−0.060%** · 4/8 positive · 11,576,298 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | −1.286% | +0.242% | +0.214% | +0.912% | +8.342% | +0.562% | +7.775% |

[Research paper](<https://arxiv.org/abs/2110.08205>) · [Source code](../study/detectors.hpp) · [ETF ranking](README.md#track-2)

## Method 179

### OCD

For each of three instruments, the detector tracks eight possible shifts in the mean and measures how far the other instruments move over the same intervals. An alert can reflect a move concentrated in one asset or a shift across the group.

**Implementation** · OCD combines a likelihood score for each coordinate with the summed squared deviations of the remaining coordinates over the same period.

**Limitation** · The grid of eight shifts is fixed, and the cross-coordinate score includes every other channel.

Synchronized changes · **5 of 15** · **+0.538%** · 6/8 positive · 6,511,576 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Synchronized | −0.954% | −0.646% | −0.259% | +0.308% | +3.455% | +2.472% | +3.086% |

[Research paper](<https://academic.oup.com/jrsssb/article/84/1/234/7056123>) · [Source code](../study/detectors.hpp) · [ETF ranking](README.md#track-4)

## Method 180

### Gösmann, Stoehr, Heiny and Dette

The method tracks cumulative departures from each instrument’s earlier average and adjusts for relationships between observations close together in time. A sustained drift can stand out against the market’s usual pattern of short runs and reversals.

**Implementation** · This 64-point adaptation measures the range of cumulative deviations scaled by elapsed time and uses a Bartlett variance estimate with three lags.

**Limitation** · The variance estimate has a floor of 0.2. The largest score across channels determines the alert.

Synchronized changes · **10 of 15** · **+0.200%** · 3/8 positive · 1,532,821 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Synchronized | −0.234% | +0.642% | +0.297% | +0.666% | +5.103% | +2.009% | +5.605% |

[Research paper](<https://arxiv.org/abs/2006.00636>) · [Source code](../study/detectors.hpp) · [ETF ranking](README.md#track-4)

## Method 181

### QT-EWMA

The detector divides joint returns on three instruments into eight regions and tracks how often new observations fall in each one. An alert may indicate that the assets are moving together in combinations rarely seen during the reference period.

**Implementation** · A randomized QuantTree defines eight cells. Exponentially smoothed cell frequencies feed a Pearson distance score with a fixed threshold.

**Limitation** · Ties at the seven partition boundaries can leave cells unevenly populated or empty.

Synchronized changes · **3 of 15** · **+0.671%** · 7/8 positive · 16,737,470 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Synchronized | −0.280% | +0.641% | +0.429% | +1.055% | +6.389% | +2.160% | +5.521% |

[Research paper](<https://arxiv.org/abs/2208.14801>) · [Source code](../study/detectors.hpp) · [ETF ranking](README.md#track-4)

## Method 182

### NEWMA

Two moving averages track the same 12 transformations of returns, one responding quickly to new data and the other retaining more history. The gap can widen when small fluctuations give way to larger moves in both directions.

**Implementation** · NEWMA compares two exponentially weighted averages of 12 random Fourier features, with update weights of 0.25 and 0.03.

**Limitation** · Twelve cosine functions approximate the kernel, and the two update rates stay fixed.

Single-series changes · **10 of 57** · **+0.423%** · 5/8 positive · 6,540,142 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | −0.678% | −0.020% | +0.187% | +0.717% | +7.640% | +1.563% | +5.085% |

[Research paper](<https://arxiv.org/abs/1805.08061>) · [Source code](../study/detectors.hpp) · [ETF ranking](README.md#track-2)

## Method 183

### MMDEW

The detector keeps recent observations in small blocks, combines older blocks and looks for the boundary where the distributions differ most. Over a long history, it can highlight a shift in the balance between small fluctuations and large market moves.

**Implementation** · This adaptation maximizes weighted squared MMD across exponentially sized blocks using a kernel of rank at most seven built from radial basis functions.

**Limitation** · Only block boundaries with at least 12 earlier and four later observations qualify. The history restarts after an alarm.

Single-series changes · **26 of 57** · **+0.280%** · 5/8 positive · 6,281,906 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | +0.391% | +0.735% | +0.267% | +0.642% | +9.213% | +0.858% | +7.351% |

[Research paper](<https://arxiv.org/abs/2205.12706>) · [Source code](../study/detectors.hpp) · [ETF ranking](README.md#track-2)

## Method 184

### Online RFF-MMD

The algorithm summarizes returns with 12 random transformations and compares the periods on either side of selected points in the history. A change in the frequency of extreme moves may become apparent even when average returns remain stable.

**Implementation** · Online MMD uses 12 random Fourier features and stores candidate split points at powers-of-two intervals, so storage grows logarithmically with the series length.

**Limitation** · The detector evaluates only the retained split points and approximates the kernel with a finite set of features.

Single-series changes · **30 of 57** · **+0.262%** · 6/8 positive · 4,392,015 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | −0.113% | +0.027% | −0.012% | +0.571% | +8.301% | +0.775% | +6.795% |

[Research paper](<https://arxiv.org/abs/2505.17789>) · [Source code](../study/detectors.hpp) · [ETF ranking](README.md#track-2)

## Method 185

### Scan B

The detector compares the latest eight returns with seven earlier blocks, measuring how closely returns resemble one another within and across blocks. A brief cluster of losses can stand out against the pattern of the preceding 56 observations.

**Implementation** · Scan B averages Gaussian kernel comparisons between the current eight-point block and seven equally sized reference blocks.

**Limitation** · The kernel bandwidth is fixed, and the detector evaluates one new block every eight observations.

Single-series changes · **23 of 57** · **+0.300%** · 5/8 positive · 2,765,218 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | −0.060% | +0.415% | +0.294% | +0.639% | +2.488% | +0.432% | +0.458% |

[Research paper](<https://arxiv.org/abs/1507.01279>) · [Source code](../study/detectors.hpp) · [ETF ranking](README.md#track-2)

## Method 186

### Online Kernel CUSUM

Every four observations, the algorithm compares recent and historical returns over eight window lengths and keeps the largest difference after adjusting for duration. The same detector can pick up a brief burst of volatility or a more gradual change.

**Implementation** · This adaptation maximizes a scaled, unbiased estimate of squared MMD over eight block sizes using a rolling reference sample.

**Limitation** · When the block size does not divide 64 evenly, some observations between the reference blocks and the current block go unused.

Single-series changes · **28 of 57** · **+0.272%** · 3/8 positive · 98,733 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | −0.077% | +0.350% | +0.275% | +0.602% | +6.428% | +0.414% | +1.807% |

[Research paper](<https://arxiv.org/abs/2211.15070>) · [Source code](../study/detectors.hpp) · [ETF ranking](README.md#track-2)

## Method 187

### Sequential k-NN

Each of the latest 32 returns is linked to its three closest matches, and the detector looks for a time boundary crossed by unusually few links. Such a boundary can emerge when recent returns begin to cluster around different values.

**Implementation** · A directed three-neighbor graph measures the shortfall in links between periods relative to the expected count under no change, with updates every four observations.

**Limitation** · The score divides the shortfall by the square root of the expected count and uses an empirical threshold.

Single-series changes · **20 of 57** · **+0.308%** · 6/8 positive · 431,985 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | +0.134% | −0.034% | +0.074% | +0.479% | +8.641% | +2.802% | +7.243% |

[Research paper](<https://arxiv.org/abs/1604.03611>) · [Source code](../study/detectors.hpp) · [ETF ranking](README.md#track-2)

## Method 188

### NOUGAT

The method tracks how returns cluster around seven reference levels and updates the differences between two consecutive windows of 16 observations. A shift can become visible as small moves near zero give way to larger fluctuations.

**Implementation** · NOUGAT uses seven fixed Gaussian basis functions and updates its density comparison by gradient descent on two adjacent 16-point windows.

**Limitation** · The model takes one gradient step per observation and keeps the seven centers fixed.

Single-series changes · **21 of 57** · **+0.303%** · 6/8 positive · 8,403,281 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | +0.201% | +0.548% | +0.268% | +0.830% | +5.048% | +0.443% | +3.324% |

[Research paper](<https://arxiv.org/abs/2002.02704>) · [Source code](../study/detectors.hpp) · [ETF ranking](README.md#track-2)

## Method 189

### Incremental LSDD

The detector adjusts seven overlapping curves with each observation to estimate directly how the distribution of returns differs between two recent periods. It can reveal a redistribution of gains and losses across several levels even when they still balance on average.

**Implementation** · Incremental least-squares density difference estimation uses seven Gaussian basis functions, their integrated Gram matrix and one gradient update per observation.

**Limitation** · The approximation uses two windows of 16 observations and a fixed set of seven basis functions.

Single-series changes · **24 of 57** · **+0.299%** · 5/8 positive · 3,925,639 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | −0.698% | +0.083% | −0.167% | +0.438% | +7.255% | +2.873% | +7.219% |

[Research paper](<https://ieeexplore.ieee.org/abstract/document/7890493>) · [Source code](../study/detectors.hpp) · [ETF ranking](README.md#track-2)

## Method 190

### DAWIDD

Over the latest 32 observations, the detector measures whether similar returns also tend to occur close together in time. Losses clustered near the start of the window and gains near the end can signal a change in the timing of market moves.

**Implementation** · DAWIDD uses a Gaussian kernel dependence statistic (HSIC) between value and time every four steps, with a threshold chosen during validation.

**Limitation** · The statistic uses a 32-point sample and an empirical threshold without online permutation tests.

Single-series changes · **33 of 57** · **+0.249%** · 5/8 positive · 1,655,808 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | −0.057% | +0.511% | +0.084% | +0.663% | +0.938% | +0.490% | +0.985% |

[Research paper](<https://proceedings.mlr.press/v119/hinder20a.html>) · [Source code](../study/detectors.hpp) · [ETF ranking](README.md#track-2)

## Method 191

### PCA-CD

The method finds the combination of three instruments that varied most during the reference period and tracks the distribution of moves along that direction. Repeated departures can signal a change in the size or frequency of moves shared by the group.

**Implementation** · PCA-CD compares eight-bin histograms along the first principal component using Hellinger distance and accumulates positive deviations every eight observations.

**Limitation** · Only one component is retained. The algorithm estimates its direction by repeatedly squaring the covariance matrix.

Synchronized changes · **7 of 15** · **+0.401%** · 6/8 positive · 10,474,783 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Synchronized | −0.545% | +0.613% | +0.401% | +0.741% | +5.284% | +0.966% | +1.436% |

[Research paper](<https://repository.kaust.edu.sa/bitstreams/ea0d1437-05ac-47ec-a121-919c2cb3ba1b/download>) · [Source code](../study/detectors.hpp) · [ETF ranking](README.md#track-4)

## Method 192

### HDDDM

The detector groups returns into eight ranges and measures how unusual the difference between two consecutive 32-point histograms has become. A market dominated by small moves may begin alternating more frequently between large gains and losses.

**Implementation** · HDDDM tracks Hellinger distance between rolling histograms and standardizes deviations using an exponentially updated mean and variance.

**Limitation** · The threshold applies to the absolute standardized deviation, so unusually small as well as unusually large distances can trigger an alert.

Single-series changes · **4 of 57** · **+0.533%** · 6/8 positive · 36,366,174 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | +0.025% | +0.278% | +0.217% | +0.287% | +1.312% | +1.517% | +1.798% |

[Research paper](<https://users.rowan.edu/~polikar/RESEARCH/PUBLICATIONS/cidue11.pdf>) · [Source code](../study/detectors.hpp) · [ETF ranking](README.md#track-2)

## Method 193

### ClaSS

Each sequence of four returns is compared with three similar sequences whose votes indicate how clearly two periods can be separated. A switch from alternating gains and losses to runs in one direction can change the shape of these short patterns.

**Implementation** · This adaptation scores 36 four-point subsequences by balanced classification accuracy every four observations. Each query has three neighbors that do not overlap it.

**Limitation** · Each subsequence is standardized separately. The three neighbors may overlap one another.

Single-series changes · **5 of 57** · **+0.512%** · 6/8 positive · 380,246 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | −0.453% | +0.602% | +0.333% | +0.655% | +3.286% | +0.830% | +2.309% |

[Research paper](<https://arxiv.org/abs/2310.20431>) · [Source code](../study/detectors.hpp) · [ETF ranking](README.md#track-2)

## Method 194

### FLOSS

For each five-point sequence, the detector finds its closest earlier match and counts how many of these links cross each possible boundary. A drop in links across a boundary can suggest that familiar market patterns have given way to new ones.

**Implementation** · A backward matrix profile covers 40 subsequences. Every four observations, FLOSS subtracts the five unavoidable crossings and normalizes the remaining count by its expectation over eligible predecessors.

**Limitation** · Only interior boundaries with a positive expected number of optional crossings contribute to the score.

Single-series changes · **7 of 57** · **+0.479%** · 5/8 positive · 1,191,994 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | −1.170% | +0.326% | +0.330% | +1.662% | +7.072% | +1.505% | +3.731% |

[Research paper](<https://www.cs.ucr.edu/~eamonn/FLOSS/>) · [Source code](../study/detectors.hpp) · [ETF ranking](README.md#track-2)

## Method 195

### SCUSUM

The detector compares the reference model with two alternatives in which volatility doubles or halves, accumulating evidence for each separately. An extended lull can trigger an alert just as a spell of unusually large market moves can.

**Implementation** · Two CUSUM statistics accumulate differences in Hyvärinen scores between a standard Gaussian model and Gaussian alternatives with standard deviations of 2 and 0.5.

**Limitation** · The detector gives the lower-volatility alternative a weight of 0.25 when accumulating evidence.

Single-series changes · **32 of 57** · **+0.249%** · 5/8 positive · 51,151,713 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | +0.160% | −0.076% | −0.076% | +0.397% | +5.114% | +2.396% | +4.756% |

[Research paper](<https://proceedings.mlr.press/v206/wu23b/wu23b.pdf>) · [Source code](../study/detectors.hpp) · [ETF ranking](README.md#track-2)

## Method 196

### Subspace-CUSUM

The detector uses the last eight observations to identify the main direction of joint variation and checks how closely the preceding move aligns with it. The signal can highlight stronger co-movement across assets, with an eight-step delay relative to the move being assessed.

**Implementation** · Subspace-CUSUM accumulates squared projections onto the leading covariance direction, estimated from the eight observations available after the point being scored.

**Limitation** · The score has a built-in delay of eight steps and tracks a single direction.

Synchronized changes · **14 of 15** · **−0.100%** · 3/8 positive · 4,446,785 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Synchronized | −0.119% | −0.032% | −0.013% | +0.627% | +6.821% | +1.035% | +2.548% |

[Research paper](<https://doi.org/10.1080/07474946.2020.1823191>) · [Source code](../study/detectors.hpp) · [ETF ranking](README.md#track-4)

## Method 197

### Spectral detector by Bao et al.

The algorithm compares two 32-point periods in both directions, taking account of each instrument’s volatility and its relationships with the others. A change in how assets move together can register even when their average returns remain stable.

**Implementation** · This adaptation sums the traces of Fisher matrices formed in both directions from regularized covariance estimates and applies an empirical threshold.

**Limitation** · The comparison uses two fixed blocks of 32 observations and a diagonal regularization term of 0.05.

Synchronized changes · **1 of 15** · **+0.867%** · 6/8 positive · 2,866,044 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Synchronized | −1.460% | −0.150% | −0.246% | +0.503% | +5.162% | +2.787% | +3.769% |

[Research paper](<https://arxiv.org/abs/2601.22602>) · [Source code](../study/detectors.hpp) · [ETF ranking](README.md#track-4)

## Method 198

### Backward Confidence Sequences

At each candidate split, the detector checks whether the estimates built forward from the past and backward from the present still allow a common mean. If no level fits both periods, returns may have shifted into a different range.

**Implementation** · The method compares cumulative intersections of forward and backward Gaussian confidence intervals at matching split points within the latest 64 observations.

**Limitation** · The confidence bounds assume a Gaussian model and apply only to the current 64-point window.

Single-series changes · **43 of 57** · **+0.065%** · 4/8 positive · 1,132,526 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | −1.565% | −0.014% | −0.469% | −0.144% | +1.953% | +3.186% | +2.851% |

[Research paper](<https://arxiv.org/abs/2302.02544>) · [Source code](../study/detectors.hpp) · [ETF ranking](README.md#track-2)

## Method 199

### Mixture e-detector

Eight scenarios cover shifts of different sizes in either direction, combining evidence across possible starting times for a change. An alert may follow a single pronounced departure or a series of smaller moves pointing in the same direction.

**Implementation** · The detector averages eight Gaussian likelihood-ratio processes with equal weights, adding a new starting point at each update.

**Limitation** · The grid contains four sizes per direction. Recalibration and numerical caps limit the theoretical interpretation of the resulting e-value.

Single-series changes · **44 of 57** · **+0.062%** · 4/8 positive · 17,913,108 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | −1.184% | +0.249% | +0.320% | +1.122% | +8.579% | +2.009% | +7.370% |

[Research paper](<https://arxiv.org/abs/2203.03532>) · [Source code](../study/detectors.hpp) · [ETF ranking](README.md#track-2)

## Method 200

### Inductive Conformal Martingales

The detector ranks each absolute deviation against 64 reference values and combines four ways of weighting rare observations. A run of returns near the extremes of the historical distribution can flag a change in observed market risk.

**Implementation** · This inductive conformal adaptation randomizes ties in absolute-deviation ranks, combines four power betting functions and applies an empirical threshold.

**Limitation** · Reusing the calibration sample and estimating the scale from data do not by themselves guarantee the martingale property over the full stream.

Single-series changes · **48 of 57** · **+0.043%** · 3/8 positive · 12,507,476 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | 0.000% | −0.009% | 0.000% | −0.005% | +0.555% | 0.000% | 0.000% |

[Research paper](<https://proceedings.mlr.press/v60/volkhonskiy17a.html>) · [Source code](../study/detectors.hpp) · [ETF ranking](README.md#track-2)

## Method 201

### Contrastive detector by Goldman et al.

The algorithm considers four possible split points and uses the level and size of each return to estimate which period it belongs to. A clear separation can reflect a change in the direction of returns, their magnitude or both.

**Implementation** · Every four observations, a regularized logistic model measures the contrast across four candidate boundaries using features of return level and magnitude.

**Limitation** · Each fit uses five regularized Newton steps on three features and 32 observations.

Single-series changes · **41 of 57** · **+0.103%** · 5/8 positive · 126,765 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | −0.655% | +0.424% | +0.441% | +0.639% | +4.214% | +2.939% | +7.175% |

[Research paper](<https://arxiv.org/abs/2206.10143>) · [Source code](../study/detectors.hpp) · [ETF ranking](README.md#track-2)

## Method 202

### NN-CUSUM

A six-neuron network learns to tell older returns from recent ones, and the detector accumulates score differences on observations set aside for evaluation. The signal can capture combinations of gains and losses that a single average would obscure.

**Implementation** · NN-CUSUM uses six tanh units and a logistic objective to distinguish two time periods. It scores held-out observations every eight steps.

**Limitation** · The small network is retrained from scratch in four passes at each evaluation.

Single-series changes · **36 of 57** · **+0.175%** · 4/8 positive · 534,815 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | −0.017% | +0.512% | +0.137% | +0.234% | +1.114% | −0.009% | +0.185% |

[Research paper](<https://arxiv.org/abs/2210.17312>) · [Source code](../study/detectors.hpp) · [ETF ranking](README.md#track-2)

## Method 203

### PL-CUSUM

The detector plots consecutive pairs of returns as points and tracks how they form groups at three different connection distances. A change in the links between points can reveal that large moves are being followed by quick reversals more often.

**Implementation** · This degree-zero PL-CUSUM adaptation uses connected components and the first two spectral moments at three radii, with no labeled training data.

**Limitation** · The features capture only connectivity and two spectral moments. The reference stays fixed after warm-up.

Single-series changes · **15 of 57** · **+0.374%** · 5/8 positive · 1,900,429 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | −0.495% | −0.292% | −0.023% | −0.038% | +6.775% | +2.547% | +2.453% |

[Research paper](<https://arxiv.org/abs/2607.08635>) · [Source code](../study/detectors.hpp) · [ETF ranking](README.md#track-2)

## Method 204

### Predictive Rank Martingale

The method ranks each return against a fixed sample and tracks whether new ranks tend to favor one side of the distribution or its extremes. The results can highlight a tilt toward losses or a rise in large moves in either direction.

**Implementation** · A Pólya predictive distribution updates the expected ranks, and four betting functions track changes in location and spread.

**Limitation** · The reference sample stays fixed at 64 observations within each monitoring period, with only four betting functions.

Single-series changes · **35 of 57** · **+0.226%** · 4/8 positive · 6,029,410 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | −0.201% | −0.440% | +0.010% | −0.005% | +2.703% | +2.775% | 0.000% |

[Research paper](<https://arxiv.org/abs/2609.00536>) · [Source code](../study/detectors.hpp) · [ETF ranking](README.md#track-2)

## Method 205

### MOUSSE with sequential detection

The algorithm learns three local directions of joint market movement and measures how far each new combination of returns lies from the closest one. A sustained departure can suggest that a familiar relationship between instruments is weakening.

**Implementation** · This adaptation fits three local rank-one subspaces at two scales to complete data and evaluates a generalized likelihood ratio on residuals every four observations.

**Limitation** · The implementation requires complete observations, represents each local pattern by a line and monitors only increases in residual size.

Synchronized changes · **2 of 15** · **+0.839%** · 6/8 positive · 3,432,556 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Synchronized | −1.513% | −0.064% | +0.060% | +1.543% | +5.106% | +2.164% | +4.436% |

[Research paper](<https://arxiv.org/abs/1208.5062>) · [Source code](../study/detectors.hpp) · [ETF ranking](README.md#track-4)
