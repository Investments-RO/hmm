# Distribution shifts and segmentation

[Study](../README.md) · [All rankings](README.md) · [Market replays](../MARKETS.md) · [Methodology](../study/README.md)

Where does the history so far split into distinct segments? Each method reports a break when it has enough information to identify it.

The score measures how much the method reduced forecast error (CRPS) relative to pooled history. The count out of eight shows how many instruments improved. Speed covers the full input history. Each profile describes our adaptation. The linked paper identifies the original idea.

[ChangeFinder](#method-206) · [kdqTree](#method-207) · [BNDM](#method-208) · [CSDDM](#method-209) · [D3](#method-210) · [EDFS](#method-211) · [IBDD](#method-212) · [NN-DVI](#method-213) · [OCDD](#method-214) · [SPLL](#method-215) · [UCDD](#method-216) · [WATCH](#method-217) · [SWCPD](#method-218) · [BinSeg](#method-219) · [PELT](#method-220) · [BottomUp](#method-221) · [Window](#method-222) · [E-Divisive](#method-223) · [GGS](#method-224) · [IGTS](#method-225) · [ClaSP](#method-226) · [TIRE](#method-227) · [TS-CP²](#method-228) · [ESPRESSO](#method-229) · [WBS](#method-230) · [NPID](#method-231) · [NOT](#method-232) · [SMUCE](#method-233) · [Fused Lasso](#method-234) · [Changeforest](#method-235) · [Inspect](#method-236) · [KCP](#method-237) · [CPOP](#method-238) · [iCID](#method-239) · [tGLAD](#method-240)

## Method 206

### ChangeFinder

One model estimates the next return from the previous one, and a second model tracks how predictable the first model’s smoothed errors remain. An unexpected rise in these errors may signal a shift from a relatively regular market to a less predictable one.

**Implementation** · ChangeFinder passes exponentially smoothed prediction losses from one first-order autoregressive model to a second, then smooths the second model’s losses.

**Limitation** · Both stages use order one, a forgetting rate of 0.04 and a smoothing weight of 0.4.

Single-series changes · **39 of 57** · **+0.121%** · 3/8 positive · 24,628,021 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | −0.637% | +0.811% | +0.713% | +0.871% | +5.610% | +1.702% | +6.162% |

[Research paper](<https://fchavelli.github.io/tsseg/detectors/changefinder_online.html>) · [Source code](../study/detectors.hpp) · [ETF ranking](README.md#track-2)

## Method 207

### kdqTree

The method divides combinations of returns into regions based on the first 32 observations and compares how often each region appears in the next 32. A previously rare region can become common as relationships between assets change.

**Implementation** · A kdqTree of depth four measures symmetric Kullback-Leibler divergence across leaf counts and compares it with an empirical threshold.

**Limitation** · The tree stops at four levels, and the divergence score scales with the observation count.

Synchronized changes · **15 of 15** · **−0.105%** · 4/8 positive · 2,681,100 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Synchronized | −0.172% | +0.543% | +0.307% | +0.208% | +6.599% | −0.913% | +5.249% |

[Research paper](<https://cse.hkust.edu.hk/~yike/datadiff/datadiff.pdf>) · [Source code](../study/detectors.hpp) · [ETF ranking](README.md#track-4)

## Method 208

### BNDM

The algorithm divides the range of returns into progressively finer intervals and asks whether one distribution or two separate distributions explain the data better. A change confined to a narrow range of losses can stand out even if the average barely moves.

**Implementation** · BNDM uses a four-level Pólya tree with standard normal quantile boundaries and a beta-binomial marginal likelihood ratio.

**Limitation** · The partition boundaries remain fixed at normal quantiles, and the tree has only four levels of splits.

Single-series changes · **2 of 57** · **+0.617%** · 7/8 positive · 4,237,950 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | +0.353% | +0.785% | +0.630% | +0.268% | +0.979% | +0.498% | +1.923% |

[Research paper](<https://link.springer.com/article/10.1007/s41060-024-00620-y>) · [Source code](../study/detectors.hpp) · [ETF ranking](README.md#track-2)

## Method 209

### CSDDM

The detector separates joint moves in three instruments into two groups and compares return distributions along up to two main directions within each group. An alert can reflect a shift in the extremes of just one pattern of co-movement.

**Implementation** · CSDDM fits two centroids on the first principal component and applies a within-group Anderson-Darling statistic weighted by the multiplicity of tied values.

**Limitation** · The method retains at most two principal components and skips groups with fewer than three observations in either sample.

Synchronized changes · **11 of 15** · **−0.007%** · 4/8 positive · 1,340,019 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Synchronized | −0.326% | +0.903% | +0.475% | +0.440% | +3.888% | +0.629% | +4.926% |

[Research paper](<https://link.springer.com/article/10.1007/s41060-024-00620-y>) · [Source code](../study/detectors.hpp) · [ETF ranking](README.md#track-4)

## Method 210

### D3

A classifier learns to rank returns by which period they came from, then measures how well it separates observations left out of training. If recent returns consistently fall on one side of earlier values, the market may be undergoing a level shift.

**Implementation** · D3 uses a univariate linear classifier and estimates the area under the ROC curve by two-fold cross-validation.

**Limitation** · The two folds alternate observations in time, and the classifier uses only one variable.

Single-series changes · **18 of 57** · **+0.328%** · 6/8 positive · 12,283,171 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | −0.119% | +0.538% | +0.178% | +0.330% | +1.315% | +0.723% | +2.247% |

[Research paper](<https://link.springer.com/article/10.1007/s41060-024-00620-y>) · [Source code](../study/detectors.hpp) · [ETF ranking](README.md#track-2)

## Method 211

### EDFS

The detector draws four subsets of the three instruments and checks whether a majority in any one subset shows a change in distribution. An alert can highlight a shift confined to part of the market under observation.

**Implementation** · EDFS runs Kolmogorov-Smirnov tests on each channel, takes a majority vote within each random subset and triggers if any subset votes for change.

**Limitation** · The random subsets can repeat, and all votes use a common threshold.

Synchronized changes · **8 of 15** · **+0.377%** · 5/8 positive · 1,389,585 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Synchronized | +0.183% | +1.310% | +0.919% | +1.208% | +5.927% | +1.235% | +5.205% |

[Research paper](<https://link.springer.com/article/10.1007/s41060-024-00620-y>) · [Source code](../study/detectors.hpp) · [ETF ranking](README.md#track-4)

## Method 212

### IBDD

The detector compares differences between two consecutive blocks of 32 returns with those produced by 16 random reorderings of the first block. An unusually close or distant match between periods can highlight a change in the sequence of market moves.

**Implementation** · This adaptation compares squared Euclidean distances between ordered 32-point vectors against distances from 16 permutations of the reference block.

**Limitation** · It works with a single ordered series and measures deviations on both sides of the reference distance.

Single-series changes · **52 of 57** · **−0.052%** · 3/8 positive · 5,042,603 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | −0.818% | +0.097% | +0.070% | +0.665% | +7.531% | +2.520% | +6.369% |

[Research paper](<https://link.springer.com/article/10.1007/s41060-024-00620-y>) · [Source code](../study/detectors.hpp) · [ETF ranking](README.md#track-2)

## Method 213

### NN-DVI

For each return, the method checks which period its four closest matches come from and compares the imbalance with 16 random reshuffles of the time labels. When neighbors mostly come from the same period, recent returns may occupy a different part of the distribution.

**Implementation** · This adaptation measures local sample imbalance on a four-neighbor graph and standardizes the result using 16 label permutations.

**Limitation** · The reference mean and variance come from just 16 permutations. The search order breaks partial ties among neighbors.

Single-series changes · **8 of 57** · **+0.471%** · 7/8 positive · 846,265 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | +0.017% | +0.357% | +0.809% | +1.109% | +3.550% | +0.584% | +4.326% |

[Research paper](<https://link.springer.com/article/10.1007/s41060-024-00620-y>) · [Source code](../study/detectors.hpp) · [ETF ranking](README.md#track-2)

## Method 214

### OCDD

The detector learns which returns are typical from 32 reference observations and then counts how many of the latest 16 fall outside that range. A high rejection rate may signal market behavior that the reference period rarely exhibited.

**Implementation** · OCDD fits a one-class support vector machine with a Gaussian kernel by dual optimization and monitors the fraction of recent observations it rejects.

**Limitation** · The classifier uses 32 training observations and at most 56 dual updates.

Single-series changes · **9 of 57** · **+0.467%** · 5/8 positive · 671,046 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | +0.254% | +0.697% | +0.460% | +0.650% | +1.405% | +0.400% | +0.744% |

[Research paper](<https://link.springer.com/article/10.1007/s41060-024-00620-y>) · [Source code](../study/detectors.hpp) · [ETF ranking](README.md#track-2)

## Method 215

### SPLL

The first 40 returns define two groups with a common spread, and the method measures how well that model explains the next 24 observations. If many recent returns look unlikely under both groups, the market distribution may have changed shape.

**Implementation** · SPLL fits a two-component Gaussian mixture with shared variance and standardizes the negative log-likelihood score against the reference sample.

**Limitation** · Estimation stops after five iterations on 40 observations, and the shared variance has a floor of 0.01.

Single-series changes · **57 of 57** · **−0.240%** · 1/8 positive · 1,929,356 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | −1.436% | −0.979% | +0.413% | +0.862% | +8.919% | +2.350% | +6.639% |

[Research paper](<https://link.springer.com/article/10.1007/s41060-024-00620-y>) · [Source code](../study/detectors.hpp) · [ETF ranking](README.md#track-2)

## Method 216

### UCDD

The detector groups six-return sequences into two clusters and counts how many distinct nearest neighbors across the boundary it finds in each period. A switch from regular oscillations to abrupt moves can change the number of patterns connecting the two groups.

**Implementation** · This adaptation uses two centroids, sets of nearest neighbors across the cluster boundary and a two-sided beta test with a uniform prior.

**Limitation** · The method uses fixed six-point sequences and retains the smaller probability from the two directions across the boundary.

Single-series changes · **29 of 57** · **+0.264%** · 6/8 positive · 1,204,157 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | −0.108% | +0.491% | +0.347% | +0.774% | +3.324% | +0.776% | +5.554% |

[Research paper](<https://link.springer.com/article/10.1007/s41060-024-00620-y>) · [Source code](../study/detectors.hpp) · [ETF ranking](README.md#track-2)

## Method 217

### WATCH

The algorithm finds the best overall match between four new observations and the 16 combinations of returns held in the reference sample. An alert means the new observations need larger adjustments to match the reference than its own historical blocks typically require.

**Implementation** · WATCH computes exact optimal transport with Euclidean distance between four reference blocks and a new batch of four observations.

**Limitation** · After an alarm, four complete new blocks are needed to rebuild the reference.

Synchronized changes · **9 of 15** · **+0.368%** · 3/8 positive · 220,918 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Synchronized | +0.946% | +0.770% | −0.319% | +0.273% | +4.150% | +1.300% | +5.289% |

[Research paper](<https://arxiv.org/abs/2201.07125>) · [Source code](../study/detectors.hpp) · [ETF ranking](README.md#track-4)

## Method 218

### SWCPD

The method views joint returns from six random directions and compares the ordered values in two consecutive periods of 16 observations each. The distance is judged against its own history, so a signal reflects a shift unusual for that combination of instruments.

**Implementation** · Sliced Wasserstein distance uses six random projections and an adaptive threshold based on the historical 95th percentile.

**Limitation** · After at least eight evaluations, the detector estimates the percentile from the lower order statistic of up to 32 past scores.

Synchronized changes · **4 of 15** · **+0.642%** · 5/8 positive · 2,756,079 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Synchronized | −1.477% | +0.351% | +0.104% | +1.431% | +8.037% | +1.953% | +6.240% |

[Research paper](<https://arxiv.org/abs/2609.24278>) · [Source code](../study/detectors.hpp) · [ETF ranking](README.md#track-4)

## Method 219

### BinSeg

The detector looks for the point where dividing recent history in two reduces the squared deviations from each period’s mean the most. A clear split suggests returns have moved from clustering around one level to clustering around another.

**Implementation** · Gaussian binary segmentation flags the first accepted split in a rolling history of at most 64 observations.

**Limitation** · The method stops at the first accepted split and reports the alarm when detected, without recursive segmentation or backdating.

Single-series changes · **47 of 57** · **+0.049%** · 2/8 positive · 15,402,461 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | −0.520% | −0.019% | −0.299% | −0.801% | +1.932% | +0.952% | +2.593% |

[Research paper](<https://arxiv.org/html/2611.03039v1#S4.SS1>) · [Source code](../study/detectors.hpp) · [ETF ranking](README.md#track-2)

## Method 220

### PELT

The algorithm searches for periods with separate means, charging a cost for each additional break and dropping candidates that can no longer be optimal. A short episode between two quieter stretches may stand out through the boundaries on either side of it.

**Implementation** · PELT minimizes the sum of squared residuals plus a fixed penalty per change, pruning candidate split points during dynamic programming.

**Limitation** · The search covers at most 64 observations, and a segment can consist of a single observation.

Single-series changes · **11 of 57** · **+0.416%** · 3/8 positive · 577,591 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | −1.628% | −0.038% | −0.430% | −0.312% | +1.580% | +2.581% | +1.651% |

[Research paper](<https://arxiv.org/html/2611.03039v1#S4.SS1>) · [Source code](../study/detectors.hpp) · [ETF ranking](README.md#track-2)

## Method 221

### BottomUp

Starting with pairs of observations, the algorithm repeatedly joins the neighboring segments whose means can be combined at the smallest increase in error. A boundary that survives these merges can indicate two periods with substantially different average returns.

**Implementation** · Bottom-up segmentation starts with two-point blocks and merges the adjacent pair with the smallest increase in squared error.

**Limitation** · The initial grouping is fixed. An alert indicates a surviving boundary without assigning a retrospective date to it.

Single-series changes · **49 of 57** · **+0.031%** · 3/8 positive · 1,032,558 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | −0.705% | +0.323% | −0.424% | −0.457% | +1.460% | +1.631% | +2.246% |

[Research paper](<https://arxiv.org/html/2611.03039v1#S4.SS1>) · [Source code](../study/detectors.hpp) · [ETF ranking](README.md#track-2)

## Method 222

### Window

The detector compares the last eight returns with the preceding 16 and measures how much the fit improves when each period has its own mean. A move sustained across several recent observations can stand out against the previous pace of the market.

**Implementation** · The score is the reduction in the sum of squared errors when a 24-point window is split into blocks of 16 and eight.

**Limitation** · The split is always eight observations from the end of the window, and the contrast targets changes in the mean.

Single-series changes · **17 of 57** · **+0.335%** · 7/8 positive · 33,685,381 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | −0.103% | +0.404% | +0.045% | +0.945% | +6.142% | +0.906% | +4.622% |

[Research paper](<https://arxiv.org/html/2611.03039v1#S4.SS1>) · [Source code](../study/detectors.hpp) · [ETF ranking](README.md#track-2)

## Method 223

### E-Divisive

The algorithm looks for a split where absolute differences between returns from opposite periods are large relative to differences within each period. A change in volatility or in the frequency of extreme returns can trigger an alert even when the averages are similar.

**Implementation** · This adaptation maximizes an unbiased energy statistic for the first split, requiring at least five observations per side and checking a validation threshold every four steps.

**Limitation** · The detector searches for one split using absolute distances and an empirical cutoff in place of a permutation test.

Single-series changes · **3 of 57** · **+0.564%** · 5/8 positive · 1,075,171 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | −2.420% | −0.531% | +0.271% | +0.899% | +7.392% | +0.646% | +5.399% |

[Research paper](<https://arxiv.org/abs/1306.4933>) · [Source code](../study/detectors.hpp) · [ETF ranking](README.md#track-2)

## Method 224

### GGS

At each possible break, the detector measures how much better two models with separate means and spreads explain the observations than a single model. A period of small, balanced moves may give way to a more volatile stretch dominated by losses.

**Implementation** · Greedy Gaussian segmentation scores the first break by the gain in Gaussian log-likelihood with regularized variance estimates.

**Limitation** · The implementation considers one change in mean or variance in the available history, without further refinement.

Single-series changes · **19 of 57** · **+0.311%** · 5/8 positive · 4,119,203 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | −0.645% | +0.040% | −0.205% | +0.334% | +4.906% | +1.422% | +4.183% |

[Research paper](<https://arxiv.org/abs/1610.07435>) · [Source code](../study/detectors.hpp) · [ETF ranking](README.md#track-2)

## Method 225

### IGTS

The detector looks for the point where the share of total movement attributable to each of three instruments changes most. An asset that begins to account for a growing fraction of the group’s fluctuations can trigger an alert.

**Implementation** · IGTS searches for the first split that maximizes information gain over the positive magnitudes of three return series.

**Limitation** · The comparison is based on relative magnitudes. Proportional changes across all three channels can go undetected.

Synchronized changes · **13 of 15** · **−0.047%** · 5/8 positive · 869,232 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Synchronized | 0.000% | 0.000% | −0.058% | +0.961% | +8.490% | +2.123% | +5.417% |

[Research paper](<https://arxiv.org/html/2611.03039v1#S4.SS1>) · [Source code](../study/detectors.hpp) · [ETF ranking](README.md#track-4)

## Method 226

### ClaSP

The algorithm compares each six-return sequence with three similar patterns and looks for the boundary that best distinguishes observations from both periods. A change in the order of gains and losses can be visible even when the size of the moves barely changes.

**Implementation** · ClaSP constructs a macro F1 classification profile using three nearest neighbors and locally standardized six-point subsequences, updated every four steps.

**Limitation** · The profile covers 40 subsequences and searches only split positions 8 through 34.

Single-series changes · **37 of 57** · **+0.169%** · 5/8 positive · 289,603 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | −0.133% | +0.210% | −0.652% | +0.186% | +4.161% | +0.686% | +5.397% |

[Research paper](<https://arxiv.org/abs/2207.13987>) · [Source code](../study/detectors.hpp) · [ETF ranking](README.md#track-2)

## Method 227

### TIRE

Two small networks learn to summarize the order of returns and the frequencies of oscillations, then compare two blocks of eight observations. A shift in rhythm, such as slow swings giving way to quick reversals, can change these summaries.

**Implementation** · TIRE trains separate time-domain and frequency-domain autoencoders during warm-up, penalizing variation in selected features between adjacent windows.

**Limitation** · Training ends after initialization. The distance uses only two components from each learned representation.

Single-series changes · **13 of 57** · **+0.392%** · 5/8 positive · 978,785 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | −0.465% | −0.147% | −0.211% | −0.601% | +1.752% | +2.787% | +1.872% |

[Research paper](<https://arxiv.org/abs/2008.09524>) · [Source code](../study/detectors.hpp) · [ETF ranking](README.md#track-2)

## Method 228

### TS-CP²

Four filters learn what neighboring sequences have in common, and the detector compares the patterns they extract from the latest two blocks of eight returns. A sudden loss of similarity can suggest that recent moves have broken with the previous market rhythm.

**Implementation** · This compact TS-CP² implementation trains four dilated causal filters with an InfoNCE contrastive objective and scores cosine dissimilarity.

**Limitation** · Training consists of 32 iterations on the initial history. Each decision compares just two blocks.

Single-series changes · **22 of 57** · **+0.303%** · 5/8 positive · 1,507,125 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | +0.023% | +0.104% | −0.068% | +0.397% | +2.881% | +2.548% | +3.898% |

[Research paper](<https://arxiv.org/abs/2011.14097>) · [Source code](../study/detectors.hpp) · [ETF ranking](README.md#track-2)

## Method 229

### ESPRESSO

The detector links short sequences to similar earlier ones and looks for a boundary with few crossing links and clear differences in the frequencies of four return categories. A simultaneous shift in short patterns and the share of losses can stand out.

**Implementation** · This adaptation combines weighted chains of up to two backward links with a reduction in discrete entropy across a candidate split.

**Limitation** · The chains stop after two links, and the four categories used for entropy have fixed boundaries.

Single-series changes · **25 of 57** · **+0.299%** · 5/8 positive · 474,692 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | −0.207% | −0.324% | −0.382% | +0.763% | +7.509% | +3.120% | +4.520% |

[Research paper](<https://arxiv.org/abs/2008.03230>) · [Source code](../study/detectors.hpp) · [ETF ranking](README.md#track-2)

## Method 230

### WBS

The detector draws 20 random intervals from recent history, finds the clearest mean shift within each and retains the strongest result. A local episode can stand out even if its unusual returns barely register in the average for the whole period.

**Implementation** · Wild binary segmentation uses the maximum Gaussian mean contrast over 20 randomly sampled intervals to identify a first break.

**Limitation** · The search stops after the first change and does not recurse into the resulting segments.

Single-series changes · **55 of 57** · **−0.096%** · 2/8 positive · 2,099,173 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | −1.526% | +0.152% | −0.352% | −0.669% | +1.745% | +2.912% | +1.677% |

[Research paper](<https://arxiv.org/abs/1411.0858>) · [Source code](../study/detectors.hpp) · [ETF ranking](README.md#track-2)

## Method 231

### NPID

The algorithm extends its window backward and compares the proportions of returns below different thresholds on either side of each candidate split. It can reveal that moderate losses have become less frequent while large losses have become more common.

**Implementation** · NPID averages squared, standardized CUSUM contrasts over the empirical distribution within progressively longer backward intervals.

**Limitation** · Window lengths start at 12 and increase by eight up to a maximum of 60 observations.

Single-series changes · **42 of 57** · **+0.070%** · 4/8 positive · 209,350 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | −0.738% | +0.320% | +0.383% | +1.267% | +9.484% | +2.311% | +6.459% |

[Research paper](<https://arxiv.org/abs/2504.21379>) · [Source code](../study/detectors.hpp) · [ETF ranking](README.md#track-2)

## Method 232

### NOT

Of 20 randomly chosen intervals, the method keeps the shortest one where a change in dispersion around the reference level exceeds the threshold. A local burst of volatility can stand out from the fluctuations on either side of it.

**Implementation** · Narrowest-over-threshold detection searches 20 random intervals for a variance change around a fixed mean and selects the shortest qualifying interval.

**Limitation** · Standardization fixes the mean, and the implementation returns a binary alert without reconstructing the segments.

Single-series changes · **16 of 57** · **+0.351%** · 3/8 positive · 924,712 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | −0.899% | +0.211% | +0.146% | +0.366% | +4.561% | +1.950% | +3.998% |

[Research paper](<https://arxiv.org/abs/1609.00293>) · [Source code](../study/detectors.hpp) · [ETF ranking](README.md#track-2)

## Method 233

### SMUCE

The detector checks whether one mean could explain observations over many different interval lengths within the limits allowed at each scale. A recent episode can conflict with the longer history strongly enough to trigger an alert even when the exact break remains uncertain.

**Implementation** · Gaussian SMUCE checks whether any constant level satisfies all the multiscale constraints over the available observations.

**Limitation** · The implementation checks whether a constant level is feasible and stops short of reconstructing a full step function.

Single-series changes · **40 of 57** · **+0.104%** · 5/8 positive · 560,116 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | −1.154% | +0.146% | −0.003% | +0.135% | +4.235% | +0.719% | +3.451% |

[Research paper](<https://arxiv.org/abs/1301.7212>) · [Source code](../study/detectors.hpp) · [ETF ranking](README.md#track-2)

## Method 234

### Fused Lasso

The method fits a sequence of levels to returns, penalizes differences between neighboring values and checks the jumps that survive smoothing. A distinct transition between two average return levels can emerge from the smaller fluctuations surrounding it.

**Implementation** · A one-dimensional fused lasso solver uses dual coordinate updates for up to 32 passes over the data.

**Limitation** · The solver may stop before convergence. Each side of a jump must contain at least three observations.

Single-series changes · **38 of 57** · **+0.134%** · 4/8 positive · 367,947 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | −1.480% | −0.040% | −0.295% | −0.017% | +3.367% | +0.787% | +3.689% |

[Research paper](<https://arxiv.org/abs/1401.5408>) · [Source code](../study/detectors.hpp) · [ETF ranking](README.md#track-2)

## Method 235

### Changeforest

Ten decision trees try to distinguish returns before and after a possible break, with each tree evaluated on observations left out of its training sample. A clear separation can indicate that gains or losses within particular ranges have become more frequent.

**Implementation** · This adaptation uses ten randomized depth-two trees and evaluates logistic likelihood gains using out-of-bag predictions.

**Limitation** · The search uses a limited grid of splits. Observations without an out-of-bag vote do not contribute to the score.

Single-series changes · **27 of 57** · **+0.277%** · 4/8 positive · 40,506 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | −0.272% | +0.589% | +0.136% | +0.962% | +8.369% | +0.569% | +6.098% |

[Research paper](<https://arxiv.org/abs/2205.04997>) · [Source code](../study/detectors.hpp) · [ETF ranking](README.md#track-2)

## Method 236

### Inspect

The algorithm shrinks small differences between period means and seeks the combination of instruments that makes a shift most apparent. It can highlight a move driven by a few assets when the others show little common direction.

**Implementation** · Inspect applies soft thresholding to the multivariate CUSUM matrix and projects the original contrasts onto the leading left singular vector of the thresholded matrix.

**Limitation** · The soft threshold is 1.3. The direction and the projected statistics are estimated from the same multivariate history.

Synchronized changes · **12 of 15** · **−0.020%** · 5/8 positive · 4,412,445 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Synchronized | −0.017% | −0.174% | +0.038% | −0.649% | +1.539% | +2.636% | +2.375% |

[Research paper](<https://arxiv.org/abs/1606.06246>) · [Source code](../study/detectors.hpp) · [ETF ranking](README.md#track-4)

## Method 237

### KCP

The method measures similarity between pairs of returns and finds the best division of up to 64 recent observations, charging a cost for each break. An alert can reflect several periods with different distributions even when the average return changes little.

**Implementation** · Kernel change point detection uses dynamic programming with a Gaussian kernel and signals when the optimal penalized segmentation costs less than a single segment.

**Limitation** · The bandwidth is fixed. The detector considers at most 64 observations and updates every four steps.

Single-series changes · **1 of 57** · **+0.626%** · 6/8 positive · 351,947 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | −0.773% | −0.613% | −0.249% | +0.848% | +8.736% | +1.421% | +7.057% |

[Research paper](<https://arxiv.org/abs/1612.04740>) · [Source code](../study/detectors.hpp) · [ETF ranking](README.md#track-2)

## Method 238

### CPOP

The detector compares a straight line fitted to recent returns with two connected segments that can have different slopes. A change in slope can signal that returns are rising or falling at a different pace, even without an abrupt jump in level.

**Implementation** · This adaptation fits a continuous piecewise linear regression with one possible slope change and searches the eligible interior knots.

**Limitation** · Each side must contain at least three observations, with the knot counted on the left. Only one change in slope is considered.

Single-series changes · **51 of 57** · **−0.002%** · 5/8 positive · 4,106,992 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | −1.915% | −0.565% | −0.596% | −0.017% | +4.863% | +1.051% | +4.250% |

[Research paper](<https://arxiv.org/abs/1701.01672>) · [Source code](../study/detectors.hpp) · [ETF ranking](README.md#track-2)

## Method 239

### iCID

Twelve random partitions built from earlier returns define local regions, and the method compares how frequently the latest two blocks of 12 observations visit them. A shift in where market moves cluster relative to earlier levels can produce an alert.

**Implementation** · iCID uses 12 random isolation partitions and measures cosine similarity between the regional frequency profiles of two 12-point blocks.

**Limitation** · Each partition uses four centers sampled with replacement. If both representations are empty, the detector assigns a change score of zero.

Single-series changes · **12 of 57** · **+0.398%** · 6/8 positive · 809,828 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | +0.153% | +0.728% | +0.453% | +1.098% | +4.207% | +1.035% | +4.400% |

[Research paper](<https://arxiv.org/abs/2212.14630>) · [Source code](../study/detectors.hpp) · [ETF ranking](README.md#track-2)

## Method 240

### tGLAD

Over three consecutive periods, the detector estimates the link between each pair of instruments after accounting for the third, then compares how much those links change. An alert may occur when two assets begin to move together more closely than the third asset can explain.

**Implementation** · This adaptation estimates three partial correlation graphs using six proximal updates with a covariance-dependent step size. It takes the absolute difference between consecutive squared graph distances.

**Limitation** · The implementation uses a fixed optimization procedure without a trained uGLAD network. It measures changes in the size of the shifts between graphs.

Synchronized changes · **6 of 15** · **+0.490%** · 6/8 positive · 4,366,416 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Synchronized | 0.000% | 0.000% | +0.231% | −0.131% | +2.038% | +0.123% | −0.105% |

[Research paper](<https://arxiv.org/abs/2303.11647>) · [Source code](../study/detectors.hpp) · [ETF ranking](README.md#track-4)
