# Reference models

[Study](../README.md) · [All rankings](README.md) · [Market replays](../MARKETS.md) · [Methodology](../study/README.md)

How much does complexity add? Three baselines range from one permanent state to three fixed volatility regimes in a Gaussian HMM.

The score measures how much the method reduced forecast error (CRPS) relative to pooled history. The count out of eight shows how many instruments improved. Speed covers the full input history. Each baseline appears in three distinct regime tracks.

[Single State](#method-241) · [Volatility Terciles](#method-242) · [Gaussian HMM](#method-243)

## Method 241

### Single State

This baseline assigns every observation the same label from the beginning of the series to the end. It shows what happens when the full market history is pooled without dividing it into distinct episodes.

**Implementation** · The classifier emits state zero at every step.

**Limitation** · A constant label cannot identify changes or recurring regimes.

Single-series regimes · **79 of 128** · **0.000%** · 0/8 positive · 326,918,271 obs/s

Synchronized regimes · **28 of 45** · **0.000%** · 0/8 positive · 285,980,026 obs/s

Event-time regimes · **4 of 4** · **0.000%** · 0/8 positive · 332,346,081 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | 0.000% | 0.000% | 0.000% | 0.000% | 0.000% | 0.000% | 0.000% |
| Synchronized | 0.000% | 0.000% | 0.000% | 0.000% | 0.000% | 0.000% | 0.000% |
| Event time | 0.000% | 0.000% | 0.000% | 0.000% | 0.000% | 0.000% | 0.000% |

[Source code](../study/benchmark.cpp) · [ETF ranking](README.md#track-1)

## Method 242

### Volatility Terciles

This baseline ranks the standard deviation of the latest 20 observations against earlier readings and assigns it to the lower, middle or upper third. A period can look volatile relative to recent history even when the absolute size of market moves remains modest.

**Implementation** · The classifier compares a rolling 20-observation standard deviation with two empirical tercile cutoffs calculated before adding the current reading.

**Limitation** · The reference window holds at most 1,024 previous volatility readings and uses the first series only.

Single-series regimes · **83 of 128** · **−0.014%** · 4/8 positive · 4,689,714 obs/s

Synchronized regimes · **32 of 45** · **−0.060%** · 3/8 positive · 4,695,440 obs/s

Event-time regimes · **2 of 4** · **+0.250%** · 6/8 positive · 6,041,671 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | +1.608% | +1.915% | +0.995% | +1.896% | +2.120% | +2.632% | +0.735% |
| Synchronized | +1.629% | +1.905% | +0.996% | +1.916% | +2.121% | +2.613% | +0.742% |
| Event time | −0.466% | +0.200% | +0.532% | +0.198% | +0.050% | +0.236% | +0.021% |

[Source code](../study/benchmark.cpp) · [ETF ranking](README.md#track-1)

## Method 243

### Gaussian HMM

The first 64 observations set the scale, then the model weighs three volatility levels while favoring persistence in the current state. This baseline shows how the previous regime can affect whether a new move looks quiet, moderate or unusually large.

**Implementation** · A forward filter uses zero-mean Gaussian emissions with standard deviations of 0.45, 1 and 2.2 times the initial root mean square and a 96% probability of staying in each state.

**Limitation** · Transition probabilities and volatility multipliers are fixed, and the filter uses only the first series.

Single-series regimes · **1 of 128** · **+1.224%** · 8/8 positive · 16,412,556 obs/s

Synchronized regimes · **1 of 45** · **+1.100%** · 7/8 positive · 16,368,137 obs/s

Event-time regimes · **3 of 4** · **+0.153%** · 8/8 positive · 17,300,381 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | +1.779% | +2.143% | +1.224% | +2.571% | +3.731% | +3.650% | +2.968% |
| Synchronized | +1.808% | +2.159% | +1.216% | +2.686% | +3.727% | +3.560% | +3.670% |
| Event time | +0.437% | +0.211% | +0.433% | −0.186% | +0.322% | +0.176% | +0.051% |

[Source code](../study/benchmark.cpp) · [ETF ranking](README.md#track-1)
