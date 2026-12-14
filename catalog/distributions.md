# Distributions, curves and time series shapes

[Study](../README.md) · [All rankings](README.md) · [Market replays](../MARKETS.md) · [Methodology](../study/README.md)

Periods with similar averages can carry different risks. These methods compare the distribution of movements or the path between them.

The score measures how much the method reduced forecast error (CRPS) relative to pooled history. The count out of eight shows how many instruments improved. Speed covers the full input history. Each profile describes our adaptation. The linked paper identifies the original idea.

[R-Clustering](#method-151) · [DTCR](#method-152) · [DTCC](#method-153) · [CRLI](#method-154) · [RDDC](#method-155) · [VaDE](#method-156) · [USSL](#method-157) · [KASBA](#method-158) · [TADPole](#method-159) · [Matrix Profile Communities](#method-160) · [Fuzzy Short Time Series](#method-161) · [ARMA Mixtures, Xiong and Yeung](#method-162) · [Random-Effects Regressions, Gaffney and Smyth](#method-163) · [Multivariate Clustering by Dynamics](#method-164) · [DP-GP for Structured Time Series](#method-165) · [Bayesian Hierarchical Time Series Clustering](#method-166) · [Online Clustering of Processes](#method-167) · [Catch22Clusterer](#method-168)

## Method 151

### R-Clustering

Twelve random filters scan each sequence at two spacings, and the algorithm groups windows by how often the responses exceed each filter’s threshold. It can distinguish periods of concentrated jumps from those in which moves are spread more evenly over time.

**Implementation** · The reduced model aggregates the proportions of positive responses from 12 random convolutional filters.

**Limitation** · The 12 responses collapse into four coordinates without a principal component analysis step.

Single-series regimes · **82 of 128** · **−0.012%** · 3/8 positive · 2,718,787 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | −0.002% | +0.617% | +0.061% | +0.203% | −0.593% | +0.409% | +0.633% |

[Research paper](<https://link.springer.com/article/10.1007/s10618-024-01018-x>) · [Source code](../study/clusters.hpp) · [ETF ranking](README.md#track-1)

## Method 152

### DTCR

A network compresses each sequence, tries to reconstruct it and learns to tell whether its observations have been shuffled while updating the groups. The same set of returns can describe different regimes when it forms a steady acceleration or a sequence of alternating moves.

**Implementation** · Compact DTCR combines a simple recurrent encoder, reconstruction, order discrimination and incremental center updates.

**Limitation** · The recurrent representation has four dimensions, and the cluster centers update one window at a time.

Single-series regimes · **81 of 128** · **−0.007%** · 4/8 positive · 652,234 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | +0.752% | +1.373% | +0.668% | +0.597% | −0.120% | +0.110% | +0.618% |

[Research paper](<https://proceedings.neurips.cc/paper/2019/hash/1359aa933b48b754a2f54adb688bfa77-Abstract.html>) · [Source code](../study/clusters.hpp) · [ETF ranking](README.md#track-1)

## Method 153

### DTCC

The method learns to reconstruct each sequence while comparing a slightly altered copy with the original, earlier windows and the profiles of existing groups. Small variations on the same pattern can share a regime even when their amplitudes differ.

**Implementation** · Compact DTCC combines reconstruction with contrastive learning across augmented windows and cluster prototypes.

**Limitation** · The contrastive update uses at most three historical negative examples and four prototypes.

Single-series regimes · **99 of 128** · **−0.141%** · 3/8 positive · 552,673 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | +0.346% | +0.716% | +0.224% | +0.257% | −0.262% | −0.261% | +0.569% |

[Research paper](<https://arxiv.org/abs/2212.14366>) · [Source code](../study/clusters.hpp) · [ETF ranking](README.md#track-1)

## Method 154

### CRLI

The model combines three synchronized series, hides one segment of the complete data and learns to restore it while a second model tries to identify the replacement. A label can reflect a shared pattern that remains recognizable when part of the sequence is hidden.

**Implementation** · This compact version averages scaled channels and uses single-segment masking, adversarial imputation, reconstruction and incremental clustering on complete inputs.

**Limitation** · The first channel uses the initial scale, the other two use window-specific scales, and averaging compresses channel differences.

Synchronized regimes · **33 of 45** · **−0.061%** · 2/8 positive · 616,625 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Synchronized | −0.121% | −0.173% | −0.133% | +0.171% | +1.535% | +0.013% | +0.869% |

[Research paper](<https://cdn.aaai.org/ojs/17070/17070-13-20564-1-2-20210518.pdf>) · [Source code](../study/clusters.hpp) · [ETF ranking](README.md#track-3)

## Method 155

### RDDC

A recurrent network summarizes ordered moves and compares the distributions of four groups over the last eight windows, adjusting the classifier to reduce overlap. A run of moderate moves can earn a distinct label if its structure differs from that of recent episodes.

**Implementation** · The adaptation computes Cauchy–Schwarz divergence over eight recurrent representations and updates the latest output.

**Limitation** · The gradient treats earlier representations and pairwise affinities as fixed.

Single-series regimes · **117 of 128** · **−0.469%** · 3/8 positive · 396,973 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | −0.442% | +0.299% | +0.307% | −0.111% | −1.622% | +0.134% | −0.491% |

[Research paper](<https://arxiv.org/abs/1811.12050>) · [Source code](../study/clusters.hpp) · [ETF ranking](README.md#track-1)

## Method 156

### VaDE

The algorithm describes a window with a few values and an estimate of uncertainty, then assesses how well it fits each of four distributions. A transition period can share features with several regimes even though the model reports a single label.

**Implementation** · VaDE uses a tanh encoder, diagonal variances, latent sampling and an online Gaussian mixture.

**Limitation** · The four mixture components have diagonal covariance, and the encoder shares one log-variance vector across inputs.

Single-series regimes · **78 of 128** · **+0.001%** · 6/8 positive · 2,394,663 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | +0.276% | +0.457% | +0.366% | +0.221% | +0.290% | +0.164% | −1.161% |

[Research paper](<https://arxiv.org/abs/1611.05148>) · [Source code](../study/clusters.hpp) · [ETF ranking](README.md#track-1)

## Method 157

### USSL

The method learns four short patterns, finds the closest match for each within the current window and adjusts the patterns to capture different shapes. A jump followed by a reversal can help identify a regime wherever it occurs in the sequence.

**Implementation** · This adaptation learns four subsequences using provisional cluster labels and a penalty that encourages diversity.

**Limitation** · The implementation uses its own provisional labels and omits the spectral clustering stage.

Single-series regimes · **46 of 128** · **+0.329%** · 7/8 positive · 1,810,381 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | +0.135% | +0.362% | −0.168% | +0.363% | +0.377% | +1.009% | +0.722% |

[Research paper](<https://researchers.mq.edu.au/en/publications/salient-subsequence-learning-for-time-series-clustering/>) · [Source code](../study/clusters.hpp) · [ETF ranking](README.md#track-1)

## Method 158

### KASBA

The algorithm scores the cost of moving, splitting or merging values and nudges the selected profile toward the average of the aligned observations. A large swing and a similar move unfolding in several smaller stages can belong to the same group.

**Implementation** · This online adaptation uses Move-Split-Merge (MSM) distance and a randomized step in the direction of the aligned mean.

**Limitation** · The stochastic update follows the sign of the difference and does not compute an exact MSM barycenter.

Single-series regimes · **92 of 128** · **−0.054%** · 2/8 positive · 332,530 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | −0.064% | −0.069% | −0.087% | +0.393% | +0.027% | +0.017% | +0.083% |

[Research paper](<https://arxiv.org/abs/2411.17838>) · [Source code](../study/clusters.hpp) · [ETF ranking](README.md#track-1)

## Method 159

### TADPole

In a rolling archive of 16 windows, the method looks for examples with many close neighbors that remain well separated from other concentrations after time alignment. Several recurring shapes can emerge from recent fluctuations, including patterns that unfold at different speeds.

**Implementation** · This adaptation estimates density from squared DTW costs and applies an endpoint distance bound when assigning windows between updates.

**Limitation** · The archive keeps every fourth window up to 16, and endpoint filtering applies only between updates.

Single-series regimes · **56 of 128** · **+0.224%** · 5/8 positive · 587,402 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | +0.638% | +0.185% | +0.083% | +0.428% | +2.348% | +0.324% | +2.818% |

[Research paper](<https://www.cs.ucr.edu/~nbegu001/TADPoleDMKD/>) · [Source code](../study/clusters.hpp) · [ETF ranking](README.md#track-1)

## Method 160

### Matrix Profile Communities

The method finds the closest three-segment matches in both directions between two windows, then groups strongly connected examples in a network. Periods can share a label when they contain similar local moves even if the overall sequence differs.

**Implementation** · A bidirectional matrix profile compares three-segment subsequences, and modularity guides the search for communities.

**Limitation** · The graph starts from three nearest neighbors in a rolling archive of 16 windows and uses four optimization passes.

Single-series regimes · **76 of 128** · **+0.035%** · 5/8 positive · 491,475 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | +0.201% | +0.178% | +0.130% | +0.230% | +0.828% | +0.548% | +1.875% |

[Research paper](<https://www.sciencedirect.com/science/article/pii/S1474034622002294>) · [Source code](../study/clusters.hpp) · [ETF ranking](README.md#track-1)

## Method 161

### Fuzzy Short Time Series

The model compares the slopes between eight equally spaced segments and weights each profile according to how closely it matches the sequence of slopes. Periods with different average returns can belong together when the changes in those returns follow a similar rhythm.

**Implementation** · FSTS uses fuzzy membership with an exponent of two on slopes between eight segments.

**Limitation** · The segments are equally spaced, and the model keeps up to four centers.

Single-series regimes · **74 of 128** · **+0.049%** · 4/8 positive · 3,911,491 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | −0.454% | −0.156% | −0.049% | +0.048% | +0.100% | +0.182% | −0.003% |

[Research paper](<https://www.sciencedirect.com/science/article/pii/S0165011404004579>) · [Source code](../study/clusters.hpp) · [ETF ranking](README.md#track-1)

## Method 162

### ARMA Mixtures, Xiong and Yeung

Each of four models explains the current return through the previous value and the most recent prediction error, with weights that reflect the fit to the latest sequence. Periods when shocks persist can stand apart from those when their effects fade quickly.

**Implementation** · The ARMA(1,1) mixture uses conditional likelihood and a weighted recursive gradient update.

**Limitation** · The previous observation and error start at zero in each window, and the coefficients stay within fixed bounds.

Single-series regimes · **13 of 128** · **+0.663%** · 7/8 positive · 4,738,491 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | +0.073% | +1.907% | +1.231% | +1.580% | +1.213% | +2.746% | +1.039% |

[Research paper](<https://www.sciencedirect.com/science/article/pii/S0031320304000585>) · [Source code](../study/clusters.hpp) · [ETF ranking](README.md#track-1)

## Method 163

### Random-Effects Regressions, Gaffney and Smyth

The model groups windows around a shared linear path while allowing each sequence to depart from the group’s starting level and slope. Two accelerations of different strengths can represent variations on the same market dynamic.

**Implementation** · The implementation analytically integrates random intercepts and slopes in a mixture of linear regressions.

**Limitation** · The mixture has four components, with intercept and slope variances fixed at 0.15 and 0.075 respectively.

Single-series regimes · **58 of 128** · **+0.204%** · 6/8 positive · 3,171,285 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | +0.099% | +0.667% | +0.778% | +0.898% | +1.905% | −0.173% | +0.727% |

[Research paper](<https://proceedings.mlr.press/r4/gaffney03a.html>) · [Source code](../study/clusters.hpp) · [ETF ranking](README.md#track-1)

## Method 164

### Multivariate Clustering by Dynamics

For each of three assets, the algorithm divides returns into three levels, counts the transitions between them and compares the combined frequencies with learned profiles. Periods when moves tend to continue can look different from periods with frequent reversals.

**Implementation** · MBCD updates Dirichlet transition counts sequentially for three levels on each of up to three channels.

**Limitation** · Each channel contributes separate transitions, and the first 12 windows initialize the four groups in turn.

Synchronized regimes · **40 of 45** · **−0.358%** · 4/8 positive · 1,186,594 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Synchronized | −0.266% | −0.099% | +0.264% | +0.356% | +0.206% | −0.093% | −0.155% |

[Research paper](<https://cdn.aaai.org/AAAI/2000/AAAI00-097.pdf>) · [Source code](../study/clusters.hpp) · [ETF ranking](README.md#track-3)

## Method 165

### DP-GP for Structured Time Series

The algorithm decomposes paths into fluctuations at different frequencies and weighs the evidence for a familiar curve against the case for a new group. Brief departures from a recurring shape can remain part of the same regime.

**Implementation** · A Dirichlet process mixture of Gaussian processes uses a fixed spectral kernel and sequential maximum a posteriori assignment.

**Limitation** · The kernel spectrum and noise level stay fixed, and each window joins one of at most 16 components.

Single-series regimes · **3 of 128** · **+0.950%** · 8/8 positive · 786,822 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | +1.058% | +1.462% | +0.933% | +1.949% | +1.762% | +1.589% | +1.301% |

[Research paper](<https://pubmed.ncbi.nlm.nih.gov/26353249/>) · [Source code](../study/clusters.hpp) · [ETF ranking](README.md#track-1)

## Method 166

### Bayesian Hierarchical Time Series Clustering

For each new window, the model compares the evidence for a shared trajectory with an existing group against the evidence for starting a separate branch. Similar moves can reinforce an established profile, while a different path can form a distinct category.

**Implementation** · Incremental Bayesian hierarchical clustering attaches each new leaf according to the probability of a merger.

**Limitation** · Only the current leaf is attached, and the model leaves the earlier hierarchy in place.

Single-series regimes · **94 of 128** · **−0.080%** · 3/8 positive · 610,423 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | +0.267% | −0.809% | −0.239% | +0.795% | +0.430% | +1.794% | +1.850% |

[Research paper](<https://pubmed.ncbi.nlm.nih.gov/23565168/>) · [Source code](../study/clusters.hpp) · [ETF ranking](README.md#track-1)

## Method 167

### Online Clustering of Processes

The method encodes returns at two levels of detail and compares the frequencies of single values and consecutive pairs with stored profiles. Periods with similar shares of gains and losses can differ in how frequently the direction changes.

**Implementation** · Online clustering uses a distributional distance over one- and two-observation blocks at two levels of discretization.

**Limitation** · The distance excludes longer blocks, and the model has at most four centers.

Single-series regimes · **88 of 128** · **−0.038%** · 4/8 positive · 2,974,775 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | −0.396% | +0.016% | −0.323% | +0.372% | −0.727% | −0.340% | +0.001% |

[Research paper](<https://proceedings.mlr.press/v22/khaleghi12.html>) · [Source code](../study/clusters.hpp) · [ETF ranking](README.md#track-1)

## Method 168

### Catch22Clusterer

The model groups windows using 22 simplified measures of the distribution, rhythm and dependence of returns, with two measures inactive in eight-point windows. Periods with similar volatility can differ in the timing of oscillations and the distribution of extreme moves.

**Implementation** · This Catch22 adaptation uses simplified estimators and assigns each window to an incrementally updated center.

**Limitation** · Eight observations provide only two scales, so both fluctuation features remain zero at that length.

Single-series regimes · **102 of 128** · **−0.161%** · 3/8 positive · 134,033 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | −0.606% | +0.291% | −0.380% | −0.069% | +0.337% | −0.182% | −0.412% |

[Research paper](<https://www.aeon-toolkit.org/en/stable/api_reference/clustering.html>) · [Source code](../study/clusters.hpp) · [ETF ranking](README.md#track-1)
