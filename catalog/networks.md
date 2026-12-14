# Recurrence and dynamic networks

[Study](../README.md) · [All rankings](README.md) · [Market replays](../MARKETS.md) · [Methodology](../study/README.md)

Which parts of history resemble each other? Connections between observations reveal clusters and returns to familiar behavior.

The score measures how much the method reduced forecast error (CRPS) relative to pooled history. The count out of eight shows how many instruments improved. Speed covers the full input history. Each profile describes our adaptation. The linked paper identifies the original idea.

[Recurrence Grammar](#method-093) · [Recurrence Networks, Vega et al.](#method-094) · [Wasserstein Segmentation, Gentile et al.](#method-095) · [Multidimensional HFS](#method-096) · [Topological K-Means for Heavy-Tailed Returns](#method-097) · [Momentum and Risk States, Oliva and Tinjala](#method-098) · [FEM-BV-VAR](#method-099) · [G-PCCA](#method-100) · [BACE](#method-101) · [VAMPnets](#method-102) · [Temporal Graphs, Masuda and Holme](#method-103) · [Graphs and Random Walks, Blašković et al.](#method-104) · [Modal Networks, Kirkley et al.](#method-105) · [Attributed Graphs, Zhao and Yu](#method-106) · [LEiDA](#method-107) · [Dynamic Connectivity, Allen et al.](#method-108) · [Microstates, Pascual-Marqui et al.](#method-109) · [AAHC](#method-110)

## Method 093

### Recurrence Grammar

The method links similar fragments in the first 64 observations, gives connected examples a common symbol and matches each new fragment to its closest example. When a symbol reappears, it points to a return pattern that occurred near the beginning of the series.

**Implementation** · This recurrence grammar uses transitive symbol replacement on 56 reference points, followed by nearest-neighbor assignment.

**Limitation** · The first 64 observations supply the 56 anchors that define all subsequent regions.

Single-series regimes · **7 of 128** · **+0.748%** · 8/8 positive · 8,920,313 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | +0.667% | +1.372% | +0.895% | +1.134% | +0.091% | +1.535% | +0.399% |

[Research paper](<https://doi.org/10.1103/PhysRevLett.110.154101>) · [Source code](../study/networks.hpp) · [ETF ranking](README.md#track-1)

## Method 094

### Recurrence Networks, Vega et al.

The algorithm chooses a time lag, builds a network of similar observations from the start of the series and looks for tightly linked groups. New windows can belong to the same group even when they resemble different examples within it.

**Implementation** · Entropy selects the lag, an empirical threshold defines connections and Markov expansion and inflation identify communities.

**Limitation** · The clustering algorithm runs six iterations on the initial graph.

Single-series regimes · **10 of 128** · **+0.719%** · 7/8 positive · 4,517,581 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | +0.905% | +1.489% | +0.798% | +0.952% | −0.056% | +1.579% | +0.514% |

[Research paper](<https://arxiv.org/abs/1404.7807>) · [Source code](../study/networks.hpp) · [ETF ranking](README.md#track-1)

## Method 095

### Wasserstein Segmentation, Gentile et al.

The method sorts returns in adjacent windows, measures the average gap between matching ranks and looks for the first decline after a pronounced peak in that gap. The more recent distribution helps identify the type of episode that has just emerged.

**Implementation** · This version detects local peaks in the first Wasserstein distance (W1) and clusters quantiles from the recent window when a peak is confirmed.

**Limitation** · Confirmation requires the next observation.

Single-series regimes · **125 of 128** · **−1.089%** · 1/8 positive · 2,610,104 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | −0.074% | +1.526% | +0.539% | +0.188% | +0.196% | +0.070% | +1.334% |

[Research paper](<https://arxiv.org/abs/2603.01989>) · [Source code](../study/networks.hpp) · [ETF ranking](README.md#track-1)

## Method 096

### Multidimensional HFS

Across three assets, the algorithm tracks the time between extreme gains or losses and how often the combined size of their moves exceeds a threshold. The timing of these events can distinguish isolated shocks from a rapid succession of large moves.

**Implementation** · The reduced HFS model estimates geometric event rates with exponential forgetting and clusters the updated rates online.

**Limitation** · The method recognizes seven predefined event types.

Synchronized regimes · **45 of 45** · **−1.005%** · 2/8 positive · 10,185,172 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Synchronized | +1.239% | +0.164% | −0.031% | +1.556% | +1.398% | +0.169% | −0.321% |

[Research paper](<https://arxiv.org/abs/2103.04615>) · [Source code](../study/networks.hpp) · [ETF ranking](README.md#track-3)

## Method 097

### Topological K-Means for Heavy-Tailed Returns

The method treats each sequence of three returns as a point and finds the shortest set of links that connects all recent points. An unusually long link can reveal a sequence of market moves unlike the rest of the window.

**Implementation** · The implementation uses zero-dimensional persistence on lagged points, the L2 norm of the persistence landscape and logarithmic summaries of link lengths.

**Limitation** · Only connected components enter the calculation, with loops and cavities excluded.

Single-series regimes · **50 of 128** · **+0.299%** · 6/8 positive · 4,821,637 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | +1.217% | +1.466% | +0.607% | +1.893% | +0.545% | +2.615% | +1.943% |

[Research paper](<https://www.mdpi.com/2227-7390/14/7/1098>) · [Source code](../study/networks.hpp) · [ETF ranking](README.md#track-1)

## Method 098

### Momentum and Risk States, Oliva and Tinjala

The model tracks direction and variability over three horizons, giving recent returns more weight and accounting for how often one pattern has followed another. A brief acceleration can look different from a move visible across all three horizons.

**Implementation** · Exponentially weighted momentum and risk measures feed an online clustering model with a transition score between prototypes.

**Limitation** · The three exponential horizons are fixed.

Single-series regimes · **105 of 128** · **−0.217%** · 5/8 positive · 9,504,402 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | +0.738% | +3.695% | +1.851% | +1.582% | −0.314% | +0.313% | +1.517% |

[Research paper](<https://arxiv.org/abs/2510.00953>) · [Source code](../study/networks.hpp) · [ETF ranking](README.md#track-1)

## Method 099

### FEM-BV-VAR

Three models estimate current moves across assets from their previous returns, and the algorithm balances each model’s error against the cost of switching regimes. A label can highlight periods when moves in one asset tend to precede moves in another.

**Implementation** · This approximation uses three online first-order vector autoregressions and a Lagrange penalty on the total variation of discrete assignments.

**Limitation** · The models use one lag, and each configuration fixes the switching penalty.

Synchronized regimes · **27 of 45** · **+0.024%** · 4/8 positive · 29,980,598 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Synchronized | −0.089% | +0.097% | +0.168% | −0.060% | −0.081% | +0.043% | −0.094% |

[Research paper](<https://journals.ametsoc.org/view/journals/atsc/78/5/JAS-D-20-0282.1.xml>) · [Source code](../study/networks.hpp) · [ETF ranking](README.md#track-3)

## Method 100

### G-PCCA

The method turns the smoothed directions of three series into eight possible combinations and uses early transitions to find three families with similar dynamics. A change of direction in one asset can leave the regime intact when the wider pattern remains familiar.

**Implementation** · This reduced G-PCCA implementation uses orthogonal iteration on eight sign states, a maximum-area triangle and barycentric membership weights.

**Limitation** · The approximation uses 25 iterations and the first 64 observations.

Synchronized regimes · **17 of 45** · **+0.144%** · 4/8 positive · 47,821,969 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Synchronized | −0.263% | +0.200% | −0.048% | +0.041% | −0.300% | +0.632% | −0.236% |

[Research paper](<https://pubmed.ncbi.nlm.nih.gov/31067901/>) · [Source code](../study/networks.hpp) · [ETF ranking](README.md#track-3)

## Method 101

### BACE

The model starts with eight combinations of asset directions and repeatedly merges those with similar destinations, accounting for how many transitions it has observed. Two different configurations can represent the same phase of the market if similar moves tend to follow them.

**Implementation** · The implementation merges sign states using divergence between transition distributions weighted by transition counts from the initial window.

**Limitation** · The eight initial states reduce to three groups.

Synchronized regimes · **19 of 45** · **+0.135%** · 4/8 positive · 46,188,693 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Synchronized | −0.260% | +0.283% | +0.319% | +0.148% | −0.115% | +0.539% | −0.204% |

[Research paper](<https://pmc.ncbi.nlm.nih.gov/articles/PMC3477182/>) · [Source code](../study/networks.hpp) · [ETF ranking](README.md#track-3)

## Method 102

### VAMPnets

A neural network learns from pairs of observations a fixed distance apart in the first 64 time steps, then assigns weights to three possible states. The dominant state can reflect relationships among assets that persist from one observation to the next.

**Implementation** · A shared softmax layer with three outputs optimizes a regularized VAMP-2 objective.

**Limitation** · Training uses one layer and only the first 64 observations.

Synchronized regimes · **23 of 45** · **+0.060%** · 5/8 positive · 16,375,696 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Synchronized | −0.276% | +0.288% | +0.310% | +0.337% | −0.379% | +0.608% | −0.157% |

[Research paper](<https://www.nature.com/articles/s41467-017-02388-1>) · [Source code](../study/networks.hpp) · [ETF ranking](README.md#track-3)

## Method 103

### Temporal Graphs, Masuda and Holme

At each step, the three pairwise correlations between assets form a network that the method compares with 32 examples grouped at the start of the series. A period when only two assets move together can look distinct from one when all three move in sync.

**Implementation** · Average-linkage clustering uses Euclidean distances between the correlation weights of 32 initial graphs.

**Limitation** · New graphs inherit the label of their nearest initial example.

Synchronized regimes · **15 of 45** · **+0.172%** · 5/8 positive · 10,221,684 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Synchronized | −0.283% | +0.862% | +0.468% | −0.255% | +0.793% | +1.255% | +0.890% |

[Research paper](<https://pmc.ncbi.nlm.nih.gov/articles/PMC6349888/>) · [Source code](../study/networks.hpp) · [ETF ranking](README.md#track-3)

## Method 104

### Graphs and Random Walks, Blašković et al.

The method turns correlations into transition probabilities and compares the destinations reachable in two steps from each point in the network. Two assets can appear indirectly connected through their separate relationships with a third asset.

**Implementation** · The model clusters network snapshots using distances between the distributions of two-step random walks.

**Limitation** · Each graph contains three nodes, and each walk takes two steps.

Synchronized regimes · **22 of 45** · **+0.086%** · 4/8 positive · 7,213,494 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Synchronized | −0.304% | +0.796% | +0.449% | −0.423% | +0.111% | +0.980% | +1.372% |

[Research paper](<https://arxiv.org/abs/2412.12187>) · [Source code](../study/networks.hpp) · [ETF ranking](README.md#track-3)

## Method 105

### Modal Networks, Kirkley et al.

The algorithm keeps links above a correlation threshold and periodically selects the set of representative networks that describes the observed history most concisely. A rare configuration can remain a variation of a familiar network until it appears often enough to stand on its own.

**Implementation** · The model searches all sets of three-node network patterns and scores the coding cost of binary edge errors over the available history.

**Limitation** · After initialization, the representative networks change only at scheduled updates.

Synchronized regimes · **42 of 45** · **−0.705%** · 1/8 positive · 9,708,680 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Synchronized | 0.000% | 0.000% | 0.000% | 0.000% | +0.685% | +0.537% | −0.482% |

[Research paper](<https://www.nature.com/articles/s42005-023-01270-5>) · [Source code](../study/networks.hpp) · [ETF ranking](README.md#track-3)

## Method 106

### Attributed Graphs, Zhao and Yu

Each observation combines three correlations with three measures of movement size, and the model gives greater weight to features that vary less around their learned profiles. Two periods with equally synchronized assets can receive different labels when the intensity of the moves changes.

**Implementation** · This adaptation combines correlation edges and amplitude attributes in a distance weighted by within-group dispersion.

**Limitation** · The six features receive individual weights, with no cross-feature covariance terms.

Synchronized regimes · **41 of 45** · **−0.485%** · 4/8 positive · 10,349,976 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Synchronized | +0.684% | +2.071% | +0.786% | +1.011% | +0.786% | +0.561% | +1.433% |

[Research paper](<https://arxiv.org/abs/1301.6780>) · [Source code](../study/networks.hpp) · [ETF ranking](README.md#track-3)

## Method 107

### LEiDA

The model estimates the phase of each asset’s oscillations with a short delay and extracts the direction that best captures synchrony across the three series. It can distinguish periods when all assets move together from those when one moves in opposition.

**Implementation** · A delayed finite impulse response Hilbert transform produces a phase synchrony matrix of rank at most two, whose leading eigenvector feeds the clustering step.

**Limitation** · The transform introduces a delay of three, five or seven observations.

Synchronized regimes · **29 of 45** · **−0.014%** · 3/8 positive · 7,738,268 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Synchronized | −0.191% | +0.035% | +0.067% | +0.122% | +0.163% | +0.026% | +0.422% |

[Research paper](<https://www.nature.com/articles/s41598-017-05425-7>) · [Source code](../study/networks.hpp) · [ETF ranking](README.md#track-3)

## Method 108

### Dynamic Connectivity, Allen et al.

Using the first 64 observations, the model separates the three assets’ moves into components that are as independent as possible, then groups their recent correlations. A temporary link between usually distinct sources of variation can mark a separate episode.

**Implementation** · Natural-gradient independent component analysis fits the initial transformation, followed by online clustering of exponentially weighted component correlations.

**Limitation** · The transformation that separates the components stays fixed after initialization.

Synchronized regimes · **38 of 45** · **−0.186%** · 2/8 positive · 16,656,087 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Synchronized | −0.350% | +0.881% | −0.131% | −0.056% | −0.242% | +2.376% | −0.267% |

[Research paper](<https://pmc.ncbi.nlm.nih.gov/articles/PMC3920766/>) · [Source code](../study/networks.hpp) · [ETF ranking](README.md#track-3)

## Method 109

### Microstates, Pascual-Marqui et al.

The method removes the average move across three assets and learns recurring relative patterns, treating a profile and its mirror image as equivalent. One asset breaking away from the other two can define the same state whether it rises or falls.

**Implementation** · Polarity-invariant k-means estimates cluster centers from the leading directions of the initial snapshots.

**Limitation** · Training uses 32 snapshots and at most five prototypes.

Synchronized regimes · **18 of 45** · **+0.137%** · 4/8 positive · 37,119,432 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Synchronized | −0.414% | −0.213% | −0.135% | −0.152% | −0.182% | +1.006% | −0.233% |

[Research paper](<https://pubmed.ncbi.nlm.nih.gov/7622149/>) · [Source code](../study/networks.hpp) · [ETF ranking](README.md#track-3)

## Method 110

### AAHC

The model starts with 32 snapshots of relative asset moves, repeatedly dissolves the group that explains the least variation and reassigns its examples individually. The remaining profiles provide reference points for interpreting differences in behavior among the three assets.

**Implementation** · Atomize and agglomerate hierarchical clustering removes the cluster with the lowest explained variance and reallocates each member to its closest active profile.

**Limitation** · The clustering stage uses 32 initial snapshots.

Synchronized regimes · **16 of 45** · **+0.149%** · 4/8 positive · 21,214,839 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Synchronized | −0.460% | −0.213% | −0.228% | −0.177% | −0.216% | +1.142% | −0.130% |

[Research paper](<https://pmc.ncbi.nlm.nih.gov/articles/PMC6119811/>) · [Source code](../study/networks.hpp) · [ETF ranking](README.md#track-3)
