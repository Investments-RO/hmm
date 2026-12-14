# Temporal segmentation and sequence patterns

[Study](../README.md) · [All rankings](README.md) · [Market replays](../MARKETS.md) · [Methodology](../study/README.md)

A sequence of moves can reveal patterns that a single observation misses. These methods look for recurring shapes and breaks in the sequence.

The score measures how much the method reduced forecast error (CRPS) relative to pooled history. The count out of eight shows how many instruments improved. Speed covers the full input history. Each profile describes our adaptation. The linked paper identifies the original idea.

[StreamScope](#method-071) · [OrbitMap](#method-072) · [RegimeCast](#method-073) · [Memory for Recurring Clusters, Namitha et al.](#method-074) · [TICC](#method-075) · [MASA](#method-076) · [AutoPlait](#method-077) · [CLaP](#method-078) · [Hidalgo](#method-079) · [Time2State](#method-080) · [E2USD](#method-081) · [StreamStory](#method-082) · [Sequential Subspace Clustering](#method-083) · [Deep Temporal Clustering](#method-084) · [SOM-VAE](#method-085) · [T-DPSOM](#method-086) · [iERAL](#method-087) · [k-Shape](#method-088) · [K-Spectral Centroid](#method-089) · [Unsupervised Shapelets](#method-090) · [DTW Barycenter Clustering](#method-091) · [Global Alignment Kernel Clustering](#method-092)

## Method 071

### StreamScope

For each window of returns, StreamScope weighs how well a familiar model explains the data against the cost of adding a new one. A burst of large moves can take the same label as an earlier episode if the two follow a similar pattern.

**Implementation** · This version compares Gaussian hidden Markov models with one or two states using an approximate minimum description length (MDL) score.

**Limitation** · The library holds 16 models, and model selection relies on an approximate coding cost.

Single-series regimes · **28 of 128** · **+0.489%** · 6/8 positive · 1,783,691 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | +0.124% | +1.692% | −0.770% | +0.537% | +0.546% | −1.328% | +3.357% |

[Research paper](<https://www.dm.sanken.osaka-u.ac.jp/~yasushi/publications/streamscope.pdf>) · [Source code](../study/temporal.hpp) · [ETF ranking](README.md#track-1)

## Method 072

### OrbitMap

OrbitMap learns how returns change with the previous two values and records the points where one pattern gives way to another. The way a jump begins can help identify a familiar sequence of swings that follows it.

**Implementation** · The implementation fits quadratic equations to changes in returns and stores pairs of lagged observations at transitions.

**Limitation** · Each fit uses eight aggregated values.

Single-series regimes · **95 of 128** · **−0.085%** · 4/8 positive · 2,556,876 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | −0.481% | +0.610% | −0.534% | +0.909% | −0.735% | −0.717% | +1.901% |

[Research paper](<https://www.dm.sanken.osaka-u.ac.jp/~yasuko/PUBLICATIONS/kdd19-orbitmap.pdf>) · [Source code](../study/temporal.hpp) · [ETF ranking](README.md#track-1)

## Method 073

### RegimeCast

Several models describe changes in returns at once, with weights that reflect both their recent errors and the support they have accumulated. During a transition, a shift in the largest weight can reveal which pattern now best describes the market.

**Implementation** · A single layer of quadratic models uses prediction errors to update the switching weights.

**Limitation** · All regimes share one library of quadratic models.

Single-series regimes · **118 of 128** · **−0.506%** · 1/8 positive · 2,333,345 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | −0.123% | −1.730% | −0.609% | −0.661% | +2.218% | −1.477% | +0.315% |

[Research paper](<https://www.dm.sanken.osaka-u.ac.jp/~yasushi/publications/regimecast.pdf>) · [Source code](../study/temporal.hpp) · [ETF ranking](README.md#track-1)

## Method 074

### Memory for Recurring Clusters, Namitha et al.

The algorithm remembers how returns fall into eight ranges and checks whether recent windows also fit the clusters associated with earlier periods. It can recognize a return to quiet trading after a stretch of unusually large moves.

**Implementation** · The adaptation combines Hellinger distances between stored histograms with incrementally updated cluster centers.

**Limitation** · Memory is limited to 16 profiles with eight bins per histogram.

Single-series regimes · **54 of 128** · **+0.248%** · 4/8 positive · 5,257,122 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | +2.233% | +1.270% | +0.312% | +1.770% | +2.413% | +1.633% | +1.786% |

[Research paper](<https://link.springer.com/article/10.1186/s40537-020-00354-1>) · [Source code](../study/temporal.hpp) · [ETF ranking](README.md#track-1)

## Method 075

### TICC

TICC estimates the relationships among four consecutive returns and assigns a cost to switching from one pattern of dependence to another. Periods with similar volatility can receive different labels when moves tend to continue in one period and reverse in the other.

**Implementation** · An online update fits a Toeplitz precision matrix across four observations using proximal steps and reports the final state of the Viterbi path.

**Limitation** · The precision matrix updates every eight assignments to a state, with earlier labels left in place.

Single-series regimes · **20 of 128** · **+0.594%** · 6/8 positive · 5,339,511 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | +2.245% | +2.729% | +1.713% | +2.094% | +3.264% | +1.762% | +3.314% |

[Research paper](<https://arxiv.org/abs/1706.03161>) · [Source code](../study/temporal.hpp) · [ETF ranking](README.md#track-1)

## Method 076

### MASA

The model counts recurring sequences of three states and reduces the cost of a transition when it appears unusually often in the same context. A brief bout of volatility can take on a different meaning when it forms part of a familiar sequence.

**Implementation** · This adaptation adjusts TICC transition costs using the frequency of recurring three-state patterns.

**Limitation** · Each pattern spans exactly three consecutive states.

Single-series regimes · **24 of 128** · **+0.541%** · 6/8 positive · 5,006,514 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | +2.579% | +2.849% | +1.945% | +1.742% | +2.868% | +1.552% | +3.746% |

[Research paper](<https://arxiv.org/abs/1809.01819>) · [Source code](../study/temporal.hpp) · [ETF ranking](README.md#track-1)

## Method 077

### AutoPlait

AutoPlait compares the cost of describing an entire window with one model against the cost of splitting it into two parts. A split can indicate where recent returns began to resemble a different regime seen earlier.

**Implementation** · This version applies minimum description length segmentation to a bounded window of past observations.

**Limitation** · Each window allows one new split at a discrete set of candidate positions.

Single-series regimes · **51 of 128** · **+0.294%** · 7/8 positive · 1,018,499 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | +0.939% | +2.304% | +1.000% | +1.200% | +2.204% | +0.901% | +3.068% |

[Research paper](<https://www.dm.sanken.osaka-u.ac.jp/~yasuko/PUBLICATIONS/sigmod14-autoplait.pdf>) · [Source code](../study/temporal.hpp) · [ETF ranking](README.md#track-1)

## Method 078

### CLaP

The method looks for a divide between short fragments, then checks how easily a classifier confuses the new fragments with stored examples. Periods far apart can share a label when they contain similar sequences of three returns.

**Implementation** · This adaptation tests local splits and merges segments using one-nearest-neighbor classification errors, leaving prior labels unchanged.

**Limitation** · Each segment retains up to 12 examples, and eight-point windows allow adjacent fragments as neighbors.

Single-series regimes · **128 of 128** · **−3.549%** · 0/8 positive · 1,648,217 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | −3.979% | −1.083% | −0.257% | −0.029% | −2.852% | −1.451% | −0.620% |

[Research paper](<https://arxiv.org/abs/2504.01783>) · [Source code](../study/temporal.hpp) · [ETF ranking](README.md#track-1)

## Method 079

### Hidalgo

Hidalgo compares the distances to the two closest windows and uses nearby labels to estimate how many independent features describe local variation. A period driven mainly by volatility can look different from one in which several features vary together.

**Implementation** · The online estimator uses a Pareto mixture for the ratio of the first two neighbor distances and incorporates local label agreement.

**Limitation** · The mixture has four components and a rolling memory of 48 windows.

Single-series regimes · **103 of 128** · **−0.164%** · 2/8 positive · 1,892,007 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | −0.476% | −0.335% | −0.179% | −0.177% | −0.663% | +0.573% | +0.262% |

[Research paper](<https://pmc.ncbi.nlm.nih.gov/articles/PMC7536196/>) · [Source code](../study/temporal.hpp) · [ETF ranking](README.md#track-1)

## Method 080

### Time2State

A small neural network compresses three synchronized series, draws neighboring windows closer together and contrasts them with older observations. A vote across the four most recent windows can soften the effect of a single unusual move on the label.

**Implementation** · The compact recurrent encoder learns local stability through contrastive updates and assigns states by a vote using only current and past windows.

**Limitation** · The encoder combines the three series into one curve.

Synchronized regimes · **39 of 45** · **−0.347%** · 2/8 positive · 818,857 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Synchronized | −0.926% | −0.599% | −0.103% | +0.081% | +1.370% | +0.130% | +0.458% |

[Research paper](<https://github.com/Lab-ANT/Time2State>) · [Source code](../study/temporal.hpp) · [ETF ranking](README.md#track-3)

## Method 081

### E2USD

The network combines local trends and deviations with information about the rhythm of fluctuations across three aggregated series, keeping similar examples close together. It can distinguish regular oscillations from moves of comparable size that occur in a less orderly sequence.

**Implementation** · The implementation combines time and frequency views through an eight-point discrete Fourier transform and excludes similar windows from the negative examples.

**Limitation** · The frequency representation contains eight values.

Synchronized regimes · **30 of 45** · **−0.035%** · 2/8 positive · 667,127 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Synchronized | −0.202% | −0.130% | −0.015% | +0.052% | +0.338% | +0.003% | +0.063% |

[Research paper](<https://arxiv.org/abs/2402.14041>) · [Source code](../study/temporal.hpp) · [ETF ranking](README.md#track-3)

## Method 082

### StreamStory

StreamStory first groups similar windows across three series, then combines nearby groups and examines how long each lasts and where it leads. A short-lived configuration can become part of the regime that most often follows it.

**Implementation** · The implementation builds an average-linkage hierarchy (UPGMA) over microstates and aggregates their transition rates.

**Limitation** · The hierarchy updates every 32 observations.

Synchronized regimes · **34 of 45** · **−0.091%** · 4/8 positive · 1,803,864 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Synchronized | −2.767% | +0.676% | +0.122% | +1.974% | +3.881% | −1.075% | +3.260% |

[Research paper](<https://ieeexplore.ieee.org/document/8340877>) · [Source code](../study/temporal.hpp) · [ETF ranking](README.md#track-3)

## Method 083

### Sequential Subspace Clustering

The algorithm learns four basic shapes and describes each window as a simple combination of them, favoring combinations close to those used recently. A gradual change in the shape of returns can stand apart from a brief deviation within the same period.

**Implementation** · An online dictionary encodes successive windows with a penalty for departing from the recent average of the codes.

**Limitation** · The dictionary contains four elements, with four coding updates per window.

Single-series regimes · **87 of 128** · **−0.025%** · 2/8 positive · 3,618,420 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | +0.015% | +1.101% | +0.213% | +0.541% | −0.787% | −0.018% | +0.151% |

[Research paper](<https://pubmed.ncbi.nlm.nih.gov/29757734/>) · [Source code](../study/temporal.hpp) · [ETF ranking](README.md#track-1)

## Method 084

### Deep Temporal Clustering

A neural network learns to reconstruct each sequence from a compact description while refining four groups and reinforcing clearer assignments. Windows with similar average returns may differ in the order in which gains and losses occur.

**Implementation** · The compact DTC model combines a recurrent autoencoder, Student’s t membership weights and an increasingly focused target for the KL divergence objective.

**Limitation** · The recurrent autoencoder compresses each window to four dimensions.

Single-series regimes · **104 of 128** · **−0.205%** · 2/8 positive · 1,005,546 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | −0.768% | +0.621% | +0.017% | +0.008% | −0.104% | −0.283% | −0.540% |

[Research paper](<https://arxiv.org/abs/1802.01059>) · [Source code](../study/temporal.hpp) · [ETF ranking](README.md#track-1)

## Method 085

### SOM-VAE

The network reconstructs each sequence from both a continuous description and a point on a small map, while learning how often states follow one another. A similar move can receive different labels depending on the regime that preceded it.

**Implementation** · This implementation uses two reconstruction paths, a self-organizing map and adaptive Markov transition weights.

**Limitation** · The map has just four cells in a two-by-two grid.

Single-series regimes · **126 of 128** · **−1.335%** · 4/8 positive · 981,544 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | 0.000% | 0.000% | −0.003% | −4.007% | +0.043% | −0.380% | 0.000% |

[Research paper](<https://arxiv.org/abs/1806.02199>) · [Source code](../study/temporal.hpp) · [ETF ranking](README.md#track-1)

## Method 086

### T-DPSOM

The model spreads each window’s weight across four positions on a map and uses its memory of earlier windows to estimate the current pattern. A single dominant position suggests a clearer pattern than a close split between neighboring positions.

**Implementation** · The compact version combines a probabilistic two-by-two map, a variational encoder and a gated recurrent predictor.

**Limitation** · The recurrent predictor looks one step ahead.

Single-series regimes · **107 of 128** · **−0.273%** · 2/8 positive · 777,024 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | −0.877% | +0.213% | +0.091% | −0.017% | −0.186% | −0.716% | −0.451% |

[Research paper](<https://arxiv.org/abs/1910.01590>) · [Source code](../study/temporal.hpp) · [ETF ranking](README.md#track-1)

## Method 087

### iERAL

Each stored pattern has a range of acceptable values for each of eight segments, and the algorithm tries small time shifts before creating a new group. The same succession of jumps can be recognized even when it begins slightly earlier or later.

**Implementation** · The implementation shifts each curve as a whole, estimates a dispersion band for each segment and periodically merges similar profiles.

**Limitation** · It keeps up to 16 prototypes and allows shifts of at most two positions.

Single-series regimes · **52 of 128** · **+0.263%** · 6/8 positive · 519,366 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | −0.085% | +0.806% | +0.552% | +0.269% | +1.478% | −0.206% | +1.785% |

[Research paper](<https://link.springer.com/article/10.1007/s12530-025-09713-w>) · [Source code](../study/temporal.hpp) · [ETF ranking](README.md#track-1)

## Method 088

### k-Shape

The method removes each sequence’s mean, normalizes its amplitude and finds the time shift that best matches the characteristic shape of a group. Two rebounds of different sizes can belong together when they share the same shape and direction.

**Implementation** · Online k-Shape uses normalized cross-correlation and power iteration to update the leading eigenvector of each cluster.

**Limitation** · Three iterations approximate the leading direction at each update.

Single-series regimes · **80 of 128** · **−0.003%** · 3/8 positive · 1,351,721 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | −0.209% | −0.074% | −0.238% | −0.284% | −0.220% | +0.281% | +0.037% |

[Research paper](<https://www.paparrizos.org/papers/PaparrizosSIGMOD15.pdf>) · [Source code](../study/temporal.hpp) · [ETF ranking](README.md#track-1)

## Method 089

### K-Spectral Centroid

The model tries different time shifts and scales each sequence to fit the direction that best represents the aligned examples in its group. A rise followed by a pullback and its mirror image can share a label when the swings have similar proportions.

**Implementation** · The online estimator aligns eight segments, optimizes the scale factor and updates the dominant spectral direction.

**Limitation** · Each curve has eight aggregated values, and the spectral update uses three iterations.

Single-series regimes · **77 of 128** · **+0.017%** · 4/8 positive · 692,997 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | +0.180% | −3.759% | −0.044% | −0.244% | −1.850% | −1.869% | −0.372% |

[Research paper](<https://snap.stanford.edu/data/ksc.html>) · [Source code](../study/temporal.hpp) · [ETF ranking](README.md#track-1)

## Method 090

### Unsupervised Shapelets

The model searches 16 consecutive windows for up to four distinct three-point fragments that separate examples, repeating the search until a valid split appears. A brief pullback can link several episodes even when it occurs at a different point in each window.

**Implementation** · This U-Shapelets adaptation clusters windows by their minimum distance to each selected fragment.

**Limitation** · The method returns no label until it finds a valid split, and it retains at most four three-point patterns.

Single-series regimes · **85 of 128** · **−0.019%** · 4/8 positive · 2,743,648 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | −0.384% | −0.402% | −0.276% | −0.116% | +0.031% | +0.436% | −0.074% |

[Research paper](<https://ieeexplore.ieee.org/abstract/document/6413851/>) · [Source code](../study/temporal.hpp) · [ETF ranking](README.md#track-1)

## Method 091

### DTW Barycenter Clustering

The method stretches or compresses time locally to align each sequence with a profile, then updates each point according to how many observations matched it. A sharp decline and a slower slide can belong to the same family of moves.

**Implementation** · Online DTW barycenter averaging (DBA) updates the selected center after each window using the alignment path.

**Limitation** · The accumulated weight at each coordinate is capped at 120.

Single-series regimes · **63 of 128** · **+0.174%** · 7/8 positive · 1,174,441 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | +0.311% | +0.784% | +0.608% | +1.045% | +0.718% | +0.428% | +0.319% |

[Research paper](<https://tslearn.readthedocs.io/en/stable/user_guide/clustering.html>) · [Source code](../study/temporal.hpp) · [ETF ranking](README.md#track-1)

## Method 092

### Global Alignment Kernel Clustering

The algorithm combines several possible alignments between two sequences and compares the result with up to three examples from each group. Repeated market swings can remain recognizable even when several different alignments look equally plausible.

**Implementation** · Kernel k-means uses a normalized global alignment kernel with a lookup table for local similarities.

**Limitation** · Each group retains three reference windows, and local similarity values are discretized.

Single-series regimes · **66 of 128** · **+0.145%** · 3/8 positive · 867,085 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | +0.025% | −1.597% | −0.008% | +0.462% | −4.878% | −0.539% | +0.948% |

[Research paper](<https://tslearn.readthedocs.io/en/stable/user_guide/clustering.html>) · [Source code](../study/temporal.hpp) · [ETF ranking](README.md#track-1)
