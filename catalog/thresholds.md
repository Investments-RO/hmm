# Thresholds, memory and transitions

[Study](../README.md) · [All rankings](README.md) · [Market replays](../MARKETS.md) · [Methodology](../study/README.md)

How much of the past still matters? These models use thresholds, elapsed time or previous states to predict transitions.

The score measures how much the method reduced forecast error (CRPS) relative to pooled history. The count out of eight shows how many instruments improved. Speed covers the full input history. Each profile describes our adaptation. The linked paper identifies the original idea.

[SETAR](#method-031) · [Hysteretic AR](#method-032) · [GMAR](#method-033) · [MS with Score-Driven Transitions](#method-034) · [MS with Endogenous Switching](#method-035) · [NHHM with External Predictors](#method-036) · [Regime-Switching Dynamic Correlation](#method-037) · [MS R-Vine](#method-038) · [Markov-Switching Factor Model](#method-039) · [Coupled HMM](#method-040) · [Hidden Markov Nonlinear ICA](#method-041) · [Bayesian Higher-Order HMM](#method-042) · [Variable-Length HMM](#method-043) · [Block-Diagonal iHMM](#method-044) · [Reversible iHMM](#method-045) · [Harmonic HMM](#method-046) · [GP-HSMM](#method-047) · [Functional HSMM](#method-048) · [Bayesian Nonparametric Dynamical Clustering](#method-049) · [Cloned HMM](#method-050) · [CSSR](#method-051) · [Bayesian Structural Inference](#method-052)

## Method 031

### SETAR

The algorithm compares 11 thresholds for a past return and selects the pair of linear rules with the best recent prediction record. The labels can reveal a change in behavior once an earlier move crosses a particular level, even when overall volatility changes little.

**Implementation** · Two autoregressive regimes share a threshold selected online from discounted squared prediction errors at a lag of 1, 2 or 4 steps.

**Limitation** · The threshold comes from a fixed grid, and each branch uses a single lag.

Single-series regimes · **112 of 128** · **−0.393%** · 1/8 positive · 9,476,763 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | −0.352% | −0.268% | +0.064% | +0.024% | −0.269% | +0.028% | +0.116% |

[Research paper](<https://doi.org/10.1111/j.2517-6161.1980.tb01126.x>) · [Source code](../study/latent.hpp) · [ETF ranking](README.md#track-1)

## Method 032

### Hysteretic AR

Two thresholds define a band where the previous state remains in force, and prediction errors guide the choice of its midpoint. When the market hovers near a boundary, a switch back to the earlier regime may require a larger move in the opposite direction.

**Implementation** · Paired autoregressions track separate switching rules for each candidate band and select the center online.

**Limitation** · The grid contains 11 centers and three preset half-widths.

Single-series regimes · **114 of 128** · **−0.399%** · 1/8 positive · 9,538,480 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | −0.050% | +0.063% | +0.206% | −0.102% | −0.878% | +0.609% | +0.064% |

[Research paper](<https://doi.org/10.1093/biomet/asv017>) · [Source code](../study/latent.hpp) · [ETF ranking](README.md#track-1)

## Method 033

### GMAR

The model compares three linear relationships between successive returns, giving each more weight when the previous return is typical of that relationship. An unusually large move can shift the balance toward a different regime before the next return enters the calculation.

**Implementation** · The Gaussian AR(1) mixture weights components by their stationary marginal densities at the previous observation.

**Limitation** · Coefficients update recursively, and the absolute slope cannot exceed 0.995.

Single-series regimes · **31 of 128** · **+0.467%** · 7/8 positive · 6,783,160 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | +1.373% | +1.792% | +1.059% | +1.548% | +0.545% | +1.021% | +1.215% |

[Research paper](<https://doi.org/10.1111/jtsa.12108>) · [Source code](../study/latent.hpp) · [ETF ranking](README.md#track-1)

## Method 034

### MS with Score-Driven Transitions

After each observation, the model adjusts the probability of staying in each regime according to how well it explained the latest return. Repeated surprises can erode confidence in the current regime even if no individual move crosses a fixed threshold.

**Implementation** · The predictive log-likelihood score updates logistic persistence probabilities alongside recursive autoregressions.

**Limitation** · Only persistence adapts, and the remaining probability is split equally between the other two modes.

Single-series regimes · **17 of 128** · **+0.633%** · 7/8 positive · 7,172,352 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | +2.004% | +2.377% | +1.120% | +2.326% | +1.381% | +2.098% | +2.440% |

[Research paper](<https://doi.org/10.1111/jtsa.12211>) · [Source code](../study/latent.hpp) · [ETF ranking](README.md#track-1)

## Method 035

### MS with Endogenous Switching

The filter compares two volatility levels and allows the shock driving the return to be correlated with the shock behind a regime change. A gain and a loss of equal size can imply different probabilities of switching from a quiet market to a turbulent one.

**Implementation** · A binary switching model uses correlated Gaussian shocks and conditional probabilities from the normal distribution.

**Limitation** · The two variances are fixed, with three candidate values for shock correlation.

Single-series regimes · **39 of 128** · **+0.394%** · 5/8 positive · 9,633,591 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | +1.899% | +2.377% | +1.445% | +1.692% | +1.490% | +1.803% | +1.654% |

[Research paper](<https://www.sciencedirect.com/science/article/pii/S0304407607002126>) · [Source code](../study/latent.hpp) · [ETF ranking](README.md#track-1)

## Method 036

### NHHM with External Predictors

The previous return on one instrument helps explain another instrument’s return, while a third series influences how likely each regime is to persist. The relationship can become less stable even when the estimated return stays close to its previous level.

**Implementation** · A Gaussian regression uses one lagged external predictor, and logistic transition probabilities depend on another lagged series.

**Limitation** · Each regime has one scalar regression, and only the probability of persistence varies.

Synchronized regimes · **4 of 45** · **+0.608%** · 6/8 positive · 6,900,923 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Synchronized | +1.974% | +2.439% | +1.407% | +2.206% | +1.279% | +1.883% | +2.521% |

[Research paper](<https://arxiv.org/abs/2011.03741>) · [Source code](../study/latent.hpp) · [ETF ranking](README.md#track-3)

## Method 037

### Regime-Switching Dynamic Correlation

The model estimates volatility separately for each instrument, then tracks how the three returns move together after adjusting for their individual volatility. A broad increase in the size of market swings can be distinguished from closer alignment in their direction.

**Implementation** · Marginal GARCH variance estimates feed state-specific correlations updated with posterior regime weights.

**Limitation** · Regimes share the marginal variances, and correlation updates are rejected when the determinant falls too low.

Synchronized regimes · **37 of 45** · **−0.160%** · 3/8 positive · 8,366,095 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Synchronized | −0.123% | +0.058% | −0.001% | −0.837% | −0.289% | −0.668% | −0.433% |

[Research paper](<https://www.sciencedirect.com/science/article/pii/S0304407605000187>) · [Source code](../study/latent.hpp) · [ETF ranking](README.md#track-3)

## Method 038

### MS R-Vine

Each regime takes a different instrument as its reference and estimates the relationship between the other two after accounting for that instrument. A link between two markets may remain strong even after their shared response to a third market has been taken into account.

**Implementation** · A three-variable Gaussian vine uses a regime-specific root and recursively updated conditional correlations.

**Limitation** · Only Gaussian copulas and three fixed channel orderings are available.

Synchronized regimes · **36 of 45** · **−0.153%** · 3/8 positive · 7,427,794 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Synchronized | −0.029% | −0.126% | −0.881% | −0.939% | +1.423% | −0.432% | −0.890% |

[Research paper](<https://arxiv.org/abs/1604.05598>) · [Source code](../study/latent.hpp) · [ETF ranking](README.md#track-3)

## Method 039

### Markov-Switching Factor Model

A single hidden factor explains part of the movement across three instruments, and the model learns how strongly each responds in each regime. The labels can distinguish broad moves in the same direction from periods when one instrument moves against the other two.

**Implementation** · A Gaussian factor model updates regime-specific loadings with the gradient of the marginal log likelihood.

**Limitation** · Each regime has one factor and a fixed isotropic noise variance of 0.6.

Synchronized regimes · **35 of 45** · **−0.134%** · 4/8 positive · 7,952,107 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Synchronized | +1.435% | +1.629% | +1.185% | +1.366% | −0.118% | +0.673% | +2.923% |

[Research paper](<https://arxiv.org/abs/2210.09828>) · [Source code](../study/latent.hpp) · [ETF ranking](README.md#track-3)

## Method 040

### Coupled HMM

Each instrument has two possible states, and its chance of switching depends on the previous states of all three instruments. The eight joint configurations can track an episode that begins with volatility in one market and gradually reaches the others.

**Implementation** · Three binary chains use coupled logistic transitions and a joint filter over all eight configurations.

**Limitation** · The coupling strengths are fixed and symmetric, with two states per chain.

Synchronized regimes · **7 of 45** · **+0.467%** · 6/8 positive · 1,791,019 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Synchronized | +2.221% | +2.891% | +2.118% | +2.385% | +1.350% | +1.962% | +2.172% |

[Research paper](<https://arxiv.org/abs/2004.14700>) · [Source code](../study/latent.hpp) · [ETF ranking](README.md#track-3)

## Method 041

### Hidden Markov Nonlinear ICA

The model compresses extreme moves and learns how to combine three series into components that behave independently within each regime. One underlying source of variation can stand out even when the raw returns appear to move almost in lockstep.

**Implementation** · A fixed inverse hyperbolic sine transformation precedes natural-gradient updates to a demixing matrix and state-specific source distributions.

**Limitation** · The nonlinear transformation is preset, and all regimes share the demixing matrix.

Synchronized regimes · **13 of 45** · **+0.209%** · 6/8 positive · 3,908,865 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Synchronized | +1.470% | +1.846% | −0.117% | +0.236% | −0.833% | +0.541% | +0.692% |

[Research paper](<https://arxiv.org/abs/2006.12107>) · [Source code](../study/latent.hpp) · [ETF ranking](README.md#track-3)

## Method 042

### Bayesian Higher-Order HMM

The filter tracks every pair of successive states and updates how often each pair leads to one of three volatility regimes. A quiet spell just after a shock can have a different chance of continuing from a quiet spell that has already lasted some time.

**Implementation** · A full second-order transition tensor uses lag-specific Dirichlet regularization and fractional posterior counts.

**Limitation** · The order stays fixed at two, and the model updates soft counts sequentially.

Single-series regimes · **12 of 128** · **+0.672%** · 8/8 positive · 6,544,285 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | +1.994% | +2.261% | +1.370% | +1.952% | +1.237% | +1.360% | +1.484% |

[Research paper](<https://arxiv.org/abs/1805.12201>) · [Source code](../study/latent.hpp) · [ETF ranking](README.md#track-1)

## Method 043

### Variable-Length HMM

The model starts with the latest state and looks back up to four states when longer patterns occur often enough to change the estimated probabilities. Repeated alternation between calm and turbulence can carry more information than a single episode ending in the same state.

**Implementation** · A penalized Kullback–Leibler divergence criterion extends the context along the filtered sequence of dominant states.

**Limitation** · The sequential search stops at the first rejected context.

Single-series regimes · **108 of 128** · **−0.320%** · 4/8 positive · 8,480,817 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | +0.858% | +1.785% | +0.975% | +1.889% | +4.070% | −0.010% | +1.544% |

[Research paper](<https://arxiv.org/abs/1109.0392>) · [Source code](../study/latent.hpp) · [ETF ranking](README.md#track-1)

## Method 044

### Block-Diagonal iHMM

The model assigns new states to groups as it discovers them and gives transitions within a group more weight at the outset. Individual labels still distinguish subtle shifts between related regimes, including repeated visits to the same market configuration.

**Implementation** · A sequential HDP boosts prior transition mass inside each block and reports the individual state.

**Limitation** · Block assignments are made once on the sampled path and are never revised retrospectively.

Single-series regimes · **101 of 128** · **−0.150%** · 3/8 positive · 6,321,717 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | +0.417% | +0.608% | +0.291% | +0.186% | −0.056% | −0.390% | +0.315% |

[Research paper](<https://proceedings.mlr.press/v5/stepleton09a.html>) · [Source code](../study/latent.hpp) · [ETF ranking](README.md#track-1)

## Method 045

### Reversible iHMM

The model represents regimes as nodes in a network and strengthens the connection in both directions whenever it observes a switch. Frequent transitions from calm to turbulence also inform the estimated route back, even if the market has made fewer return trips.

**Implementation** · The approximation uses a symmetric graph with shared edge counts and gamma pseudocounts, allowing up to 48 states.

**Limitation** · Symmetric counts approximate the reversible process on a bounded set of states.

Single-series regimes · **84 of 128** · **−0.016%** · 3/8 positive · 3,313,141 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | +0.253% | +0.347% | +0.064% | +0.283% | +0.156% | +0.113% | +0.303% |

[Research paper](<https://konstantinapalla.netlify.app/resources/SHGP/ghmm.pdf>) · [Source code](../study/latent.hpp) · [ETF ranking](README.md#track-1)

## Method 046

### Harmonic HMM

The filter compares cycles lasting 8, 24 and 72 observations and gradually adjusts the amplitude and phase of each cycle. The label identifies the rhythm that best describes recent movements, with its duration in clock time determined by the sampling interval.

**Implementation** · A three-frequency HMM updates sine and cosine coefficients recursively using filtered regime probabilities.

**Limitation** · The three periods are fixed in observation units.

Single-series regimes · **25 of 128** · **+0.529%** · 8/8 positive · 12,264,771 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | +2.024% | +2.731% | +1.700% | +1.706% | +1.411% | +0.121% | +1.362% |

[Research paper](<https://pmc.ncbi.nlm.nih.gov/articles/PMC7611772/>) · [Source code](../study/latent.hpp) · [ETF ranking](README.md#track-1)

## Method 047

### GP-HSMM

The model learns a smooth curve for each regime and estimates where the latest observation falls within an episode lasting up to 24 steps. The same move can take on a different meaning near the start, middle or end of an episode.

**Implementation** · A rank-three Gaussian process uses radial basis functions, a discrete Weibull exit hazard and the most probable phase for learning.

**Limitation** · Three basis functions approximate the process, and episodes last no more than 24 steps.

Single-series regimes · **45 of 128** · **+0.333%** · 6/8 positive · 691,814 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | +1.097% | +1.504% | +1.010% | +1.251% | +0.743% | +1.400% | +1.091% |

[Research paper](<https://doi.org/10.3389/fnbot.2017.00067>) · [Source code](../study/latent.hpp) · [ETF ranking](README.md#track-1)

## Method 048

### Functional HSMM

The algorithm summarizes the level and shape of each completed block of 4, 6 or 8 observations and tracks how long the regime lasts. Two periods with similar cumulative returns can receive different labels if the largest moves occur at opposite ends of the window.

**Implementation** · The filter uses three discrete cosine coefficients per completed window and discretized Weibull durations.

**Limitation** · Each block retains only three coefficients, and durations are capped at 24 blocks.

Single-series regimes · **35 of 128** · **+0.428%** · 5/8 positive · 4,036,909 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | +1.002% | +1.691% | +1.191% | +1.780% | +0.564% | +2.781% | +1.180% |

[Research paper](<https://arxiv.org/abs/2611.26838>) · [Source code](../study/latent.hpp) · [ETF ranking](README.md#track-1)

## Method 049

### Bayesian Nonparametric Dynamical Clustering

The model summarizes each completed window by its level and oscillation, then compares three possible alignments before choosing a familiar regime or opening a new one. A recurring pattern can retain its label when its peak arrives one observation earlier or later.

**Implementation** · A dynamic HDP uses three Fourier coefficients, autoregressive amplitude estimates and a weighted sum over three discrete alignments.

**Limitation** · Prediction averages over alignments, but learning retains only the most probable one.

Single-series regimes · **91 of 128** · **−0.043%** · 3/8 positive · 2,857,902 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | +0.561% | +1.214% | +0.527% | +1.001% | −0.497% | +0.302% | +0.869% |

[Research paper](<https://arxiv.org/abs/2510.06919>) · [Source code](../study/latent.hpp) · [ETF ranking](README.md#track-1)

## Method 050

### Cloned HMM

The filter sorts standardized returns into three categories and gives each category two possible underlying states, distinguished by the sequence of observations. A gain after several losses can receive a different label from an equally large gain that continues a rally.

**Implementation** · Six hidden states emit three deterministic symbols, with two clones per symbol and fractional updates to transition counts.

**Limitation** · Two symmetric thresholds and the number of clones are fixed in advance.

Single-series regimes · **34 of 128** · **+0.449%** · 7/8 positive · 14,854,209 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | +1.192% | +1.242% | +0.610% | +1.391% | +0.313% | +1.061% | +0.739% |

[Research paper](<https://arxiv.org/abs/1905.00507>) · [Source code](../study/latent.hpp) · [ETF ranking](README.md#track-1)

## Method 051

### CSSR

Every 32 observations, the model groups recent sequences of above-average and below-average returns according to what tended to happen next. Different market patterns can share a regime label when they lead to similar distributions of subsequent moves.

**Implementation** · The algorithm compares symbol proportions in binary suffixes and splits classes by their successor states.

**Limitation** · It uses at most six binary observations of history and rebuilds the partition every 32 steps.

Single-series regimes · **122 of 128** · **−0.913%** · 1/8 positive · 11,473,789 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | −0.331% | −0.290% | −0.183% | +0.077% | +1.343% | −0.062% | +0.712% |

[Research paper](<https://mlanthology.org/uai/2004/shalizi2004uai-blind/>) · [Source code](../study/latent.hpp) · [ETF ranking](README.md#track-1)

## Method 052

### Bayesian Structural Inference

The filter compares a single-state rule with 16 two-state rules, updating the evidence for each as returns fall above or below their running mean. The label identifies both the favored rule and its current state, so a newly recurring pattern can change either part.

**Implementation** · The filter accumulates beta-Bernoulli evidence for binary unifilar automata and selects the highest-scoring topology online.

**Limitation** · The candidate set contains 17 rules, all initialized in state zero.

Single-series regimes · **124 of 128** · **−1.082%** · 1/8 positive · 5,584,323 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | +0.883% | −1.949% | −1.834% | −0.225% | −2.617% | 0.000% | +0.628% |

[Research paper](<https://arxiv.org/abs/1309.1392>) · [Source code](../study/latent.hpp) · [ETF ranking](README.md#track-1)
