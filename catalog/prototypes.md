# Self-organization and prototypes

[Study](../README.md) · [All rankings](README.md) · [Market replays](../MARKETS.md) · [Methodology](../study/README.md)

How many examples do we need to describe a market? Representative patterns adapt as more data arrives.

The score measures how much the method reduced forecast error (CRPS) relative to pooled history. The count out of eight shows how many instruments improved. Speed covers the full input history. Each profile describes our adaptation. The linked paper identifies the original idea.

[Growing Neural Gas](#method-141) · [Grow When Required](#method-142) · [Fuzzy ART](#method-143) · [TopoART](#method-144) · [SOMTimeS](#method-145) · [GHSORM](#method-146) · [Neural Gas](#method-147) · [Gaussian ART](#method-148) · [SOINN](#method-149) · [SECLEDS](#method-150)

## Method 141

### Growing Neural Gas

The network tracks each reference point’s accumulated error and periodically adds a point between the worst represented area and one of its neighbors when space permits. A region containing very different bouts of volatility can gradually acquire several distinct states.

**Implementation** · The model inserts nodes according to accumulated error and returns the winning node’s label.

**Limitation** · A label identifies one node in a network of at most 16 nodes.

Single-series regimes · **113 of 128** · **−0.396%** · 2/8 positive · 2,778,291 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | −0.604% | +0.803% | −0.309% | −0.672% | +2.346% | +1.188% | +2.599% |

[Research paper](<https://proceedings.neurips.cc/paper_files/paper/1994/file/d56b9fc4b0f1be8871f5e1c40c0067e7-Paper.pdf>) · [Source code](../study/clusters.hpp) · [ETF ranking](README.md#track-1)

## Method 142

### Grow When Required

The method adds a reference point when a window differs substantially from its closest match and that match has already adapted to many examples. An unusual move may earn a separate label once the usual patterns have become familiar.

**Implementation** · This implementation checks both activation and habituation before adding a node, with a limit of 16 nodes.

**Limitation** · Once the network is full, only existing prototypes continue to adapt.

Single-series regimes · **111 of 128** · **−0.382%** · 5/8 positive · 3,334,727 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | +0.044% | −0.407% | −0.131% | +0.151% | +3.129% | +1.554% | +2.780% |

[Research paper](<https://www.sciencedirect.com/science/article/pii/S0893608002000783>) · [Source code](../study/clusters.hpp) · [ETF ranking](README.md#track-1)

## Method 143

### Fuzzy ART

The algorithm keeps a range of observed values for each feature and checks whether accepting another window would stretch those ranges too far. A rise in volatility can define a new category even when the average direction of returns changes little.

**Implementation** · Fuzzy ART uses complement coding and fast learning to update category bounds.

**Limitation** · The model has 16 slots and a vigilance threshold of 0.72 on features compressed by the hyperbolic tangent.

Single-series regimes · **6 of 128** · **+0.757%** · 7/8 positive · 3,686,794 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | +0.810% | +2.431% | +0.888% | +1.797% | +1.917% | +2.433% | +1.923% |

[Research paper](<https://www.sciencedirect.com/science/article/pii/089360809190056B>) · [Source code](../study/clusters.hpp) · [ETF ranking](README.md#track-1)

## Method 144

### TopoART

The method forms categories at two levels of detail and links those that match the same observation, moving to finer distinctions after several examples accumulate. A volatile period can acquire a more detailed description as variations on the same pattern recur.

**Implementation** · Two vigilance levels control category selection, and the model connects the top two matching categories at each level.

**Limitation** · The finer level activates after three observations in a coarse category, and links are regrouped every 16 steps.

Single-series regimes · **44 of 128** · **+0.347%** · 5/8 positive · 2,038,212 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | −0.345% | +0.094% | −0.068% | +0.088% | −0.942% | +0.326% | −0.609% |

[Research paper](<https://pub.uni-bielefeld.de/download/1925596/2499061/tscherepanow.marko2010TopoART-ICANN.pdf>) · [Source code](../study/clusters.hpp) · [ETF ranking](README.md#track-1)

## Method 145

### SOMTimeS

On a map of four positions, the model finds the closest profile after flexibly aligning sequences, then adjusts nearby positions as well. A fast pullback and a slower one can activate neighboring regions of the map.

**Implementation** · Dynamic time warping (DTW) compares eight segments on a two-by-two self-organizing map.

**Limitation** · DTW selects the winning node, while updates use the original segment positions without realignment.

Single-series regimes · **97 of 128** · **−0.134%** · 2/8 positive · 2,619,226 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | −0.378% | −0.394% | −0.089% | −0.008% | −0.378% | −0.160% | −0.062% |

[Research paper](<https://link.springer.com/article/10.1007/s10618-023-00979-9>) · [Source code](../study/clusters.hpp) · [ETF ranking](README.md#track-1)

## Method 146

### GHSORM

The network hides a random part of each sequence, learns to reconstruct it and divides profiles into finer categories where errors remain high. Periods initially grouped together can separate into more specific patterns, such as regular oscillations and isolated shocks.

**Implementation** · This reduced version combines a masked autoencoder with an adaptive two-level map.

**Limitation** · The autoencoder has four hidden dimensions, and the map grows across two levels.

Single-series regimes · **72 of 128** · **+0.102%** · 5/8 positive · 3,708,885 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | −0.346% | −0.207% | −0.119% | +0.136% | +0.712% | +0.555% | +0.003% |

[Research paper](<https://www.sciencedirect.com/science/article/pii/S0020025523007065>) · [Source code](../study/clusters.hpp) · [ETF ranking](README.md#track-1)

## Method 147

### Neural Gas

The method ranks four reference points by distance from the current window and moves all of them toward it, with smaller steps for more distant points. A gradual change in volatility can shift several market profiles at the same time.

**Implementation** · Four nodes update continuously with weights that decrease exponentially by distance rank.

**Limitation** · The node count and maximum learning rate stay fixed, and equal distances receive equal ranks.

Single-series regimes · **119 of 128** · **−0.673%** · 2/8 positive · 4,689,468 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | −0.400% | +0.499% | −0.313% | +0.947% | −0.290% | +0.201% | +0.806% |

[Research paper](<https://pubmed.ncbi.nlm.nih.gov/18267757/>) · [Source code](../study/clusters.hpp) · [ETF ranking](README.md#track-1)

## Method 148

### Gaussian ART

The method estimates the mean and spread of each feature within a category and checks whether a new observation fits that profile. A modest move in a usually stable feature can matter more than a large swing in an unpredictable one.

**Implementation** · Gaussian ART uses diagonal covariance estimates and a Mahalanobis distance threshold to assess category fit.

**Limitation** · The vigilance threshold is fixed on the compressed features, and the covariance model omits cross-feature terms.

Single-series regimes · **123 of 128** · **−0.916%** · 3/8 positive · 2,458,469 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | +0.226% | +1.181% | +0.273% | +1.106% | +0.147% | −0.660% | +1.822% |

[Research paper](<https://pubmed.ncbi.nlm.nih.gov/18244462/>) · [Source code](../study/clusters.hpp) · [ETF ranking](README.md#track-1)

## Method 149

### SOINN

The network compares a window with its two closest reference points, adjusts thresholds to local neighborhoods and can replace its weakest point when all 16 slots are full. An unusual combination of volatility and consecutive moves can receive a new identity.

**Implementation** · The single-layer adaptation returns node labels, applies a squared-distance floor of 0.06 and replaces the least supported node at capacity.

**Limitation** · The network has one layer and at most 16 nodes, each with its own label.

Single-series regimes · **57 of 128** · **+0.221%** · 5/8 positive · 2,799,911 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | +0.227% | +0.722% | −0.016% | −0.105% | −0.221% | +1.682% | −0.029% |

[Research paper](<https://haselab.info/soinn-e/>) · [Source code](../study/clusters.hpp) · [ETF ranking](README.md#track-1)

## Method 150

### SECLEDS

Each state keeps three observed windows as examples, tracks how closely each matches recent observations and replaces less representative examples. An irregular episode can match several concrete versions of the same regime.

**Implementation** · The implementation uses three medoids per state, decaying votes and Euclidean distance.

**Limitation** · Four states each retain only three representative windows.

Single-series regimes · **120 of 128** · **−0.719%** · 2/8 positive · 5,468,993 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | −0.386% | +0.060% | −0.115% | +0.154% | +0.856% | +0.239% | +0.539% |

[Research paper](<https://arxiv.org/abs/2206.12190>) · [Source code](../study/clusters.hpp) · [ETF ranking](README.md#track-1)
