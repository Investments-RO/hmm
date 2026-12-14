# Market regimes and jump models

[Study](../README.md) · [All rankings](README.md) · [Market replays](../MARKETS.md) · [Methodology](../study/README.md)

Is a sudden move enough to switch regimes? The cost of changing state can separate a brief shock from a persistent shift.

The score measures how much the method reduced forecast error (CRPS) relative to pooled history. The count out of eight shows how many instruments improved. Speed covers the full input history. Each profile describes our adaptation. The linked paper identifies the original idea.

[Greedy Online Classification, Nystrup et al.](#method-053) · [Discrete Jump Model](#method-054) · [Sparse Jump Model](#method-055) · [Continuous Jump Model](#method-056) · [Fuzzy Jump Model](#method-057) · [Structural Volatility Regimes, Prakash et al.](#method-058) · [Intraday Signatures, Hendricks et al.](#method-059) · [Asynchronous Market Configurations, Hendricks et al.](#method-060) · [Wasserstein k-Means](#method-061) · [Sliced Wasserstein k-Means](#method-062) · [Path Signatures, Bilokon et al.](#method-063) · [VLSTAR for Realized Covariances](#method-064) · [Hierarchical Clustering of Realized Covariances](#method-065) · [Correlation States, Münnix et al.](#method-066) · [Residual Correlations, Heckens et al.](#method-067) · [ICC, Procacci and Aste](#method-068) · [Probabilistic Classification of Periods in Large Panels](#method-069) · [Efficient Frontier Coefficient States](#method-070)

## Method 053

### Greedy Online Classification, Nystrup et al.

The model compares five recent return features with three initial profiles and adds a fixed cost for leaving the previous state. A small fluctuation may leave the label unchanged, while a large shift in direction or volatility can outweigh the switching cost.

**Implementation** · A greedy rule minimizes the current feature distance plus a fixed penalty for changing states.

**Limitation** · The decision uses only the current cost and three centers fitted to the first 64 observations.

Single-series regimes · **29 of 128** · **+0.470%** · 6/8 positive · 9,918,697 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | +1.548% | +3.671% | +1.800% | +1.800% | +4.773% | +2.379% | +3.772% |

[Research paper](<https://doi.org/10.3905/jfds.2020.2.3.025>) · [Source code](../study/market.hpp) · [ETF ranking](README.md#track-1)

## Method 054

### Discrete Jump Model

The algorithm tracks the lowest cumulative cost of reaching each of three regimes, accounting for both past errors and state changes. Several moderate deviations can add up to a regime shift even when no single observation stands out.

**Implementation** · Dynamic programming updates the minimum path cost for each endpoint using centers fitted during initialization.

**Limitation** · The model reports the optimal endpoint at each step and leaves earlier labels unchanged.

Single-series regimes · **36 of 128** · **+0.427%** · 6/8 positive · 8,205,049 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | +1.211% | +3.067% | +0.071% | +2.066% | +4.779% | +1.392% | +3.077% |

[Research paper](<https://arxiv.org/abs/2402.05272>) · [Source code](../study/market.hpp) · [ETF ranking](README.md#track-1)

## Method 055

### Sparse Jump Model

The model weighs five return features by how well they separate the initial profiles and then looks for the least costly sequence of regimes. If downside moves separate those profiles clearly, their size can matter more to the classification than the average return.

**Implementation** · An initial between-center separation score sets sparse feature weights before dynamic programming estimates the state path.

**Limitation** · Feature weights remain fixed after initialization, with no joint reoptimization of weights and regimes.

Single-series regimes · **75 of 128** · **+0.039%** · 6/8 positive · 7,768,958 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | +0.449% | +2.423% | +0.129% | +2.225% | +2.417% | +1.217% | +3.032% |

[Research paper](<https://www.sciencedirect.com/science/article/pii/S0957417421009647>) · [Source code](../study/market.hpp) · [ETF ranking](README.md#track-1)

## Method 056

### Continuous Jump Model

The model compares three distinct profiles and three equal blends, penalizing large changes in their weights between successive observations. A market can pass through an intermediate mix even though the final label shows a single dominant profile.

**Implementation** · The implementation discretizes the probability simplex at six points and penalizes squared total variation between successive allocations.

**Limitation** · Only vertices and edge midpoints are available, and ties go to the first maximum.

Single-series regimes · **30 of 128** · **+0.467%** · 6/8 positive · 7,661,426 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | +1.295% | +2.906% | +0.212% | +2.386% | +4.870% | +1.362% | +3.027% |

[Research paper](<https://collaborate.princeton.edu/en/publications/identifying-patterns-in-financial-markets-extending-the-statistic/>) · [Source code](../study/market.hpp) · [ETF ranking](README.md#track-1)

## Method 057

### Fuzzy Jump Model

Each new observation receives a weight for each of three profiles based on its current distance and its previous membership weights. A gradual shift between two types of market activity can appear as a single switch when the leading weight changes hands.

**Implementation** · A recursive fuzzy update combines inverse distances with penalties that depend on the previous membership vector.

**Limitation** · The model performs one membership update per observation.

Single-series regimes · **5 of 128** · **+0.808%** · 7/8 positive · 9,031,459 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | +1.219% | +3.165% | +1.938% | +2.205% | +4.751% | +2.400% | +3.106% |

[Research paper](<https://arxiv.org/abs/2509.26029>) · [Source code](../study/market.hpp) · [ETF ranking](README.md#track-1)

## Method 058

### Structural Volatility Regimes, Prakash et al.

The algorithm compares the size of fluctuations in two consecutive blocks and reassesses the regime only when the change is large enough. A transition from quiet trading to wide swings may first become visible when the next block closes.

**Implementation** · The adaptation compares block sums of squared deviations on a logarithmic scale and selects among three volatility profiles.

**Limitation** · After initialization, only block boundaries can trigger a new label, and the threshold stays fixed.

Single-series regimes · **93 of 128** · **−0.075%** · 4/8 positive · 11,406,033 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | −0.475% | +0.967% | +0.786% | +1.689% | +3.228% | +1.641% | +1.195% |

[Research paper](<https://arxiv.org/abs/2004.09963>) · [Source code](../study/market.hpp) · [ETF ranking](README.md#track-1)

## Method 059

### Intraday Signatures, Hendricks et al.

The model groups synchronized windows by the average return and volatility of each instrument and the correlations between the three instruments. Two periods with similar volatility can differ sharply if prices move together in one and in opposite directions in the other.

**Implementation** · The signature combines three pairwise correlations, three means and three standard deviations for hierarchical clustering.

**Limitation** · The study uses aggregated returns without order book observations.

Synchronized regimes · **5 of 45** · **+0.559%** · 8/8 positive · 4,316,233 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Synchronized | −0.046% | +2.015% | +0.627% | −0.028% | +0.729% | +0.893% | −0.213% |

[Research paper](<https://doi.org/10.1080/14697688.2016.1171378>) · [Source code](../study/market.hpp) · [ETF ranking](README.md#track-3)

## Method 060

### Asynchronous Market Configurations, Hendricks et al.

The algorithm compares oscillations at three frequencies and asks whether the instruments fit best as separate markets, a pair and an outlier, or one group. The label can pick out two instruments moving in step while a third follows a different pattern.

**Implementation** · The adaptation evaluates likelihood scores for partitions of three instruments using Fourier correlations at three frequencies.

**Limitation** · The inputs are synchronized, and the grouping criterion treats negative correlations as zero.

Synchronized regimes · **24 of 45** · **+0.057%** · 4/8 positive · 700,848 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Synchronized | −0.178% | −0.244% | +0.041% | +0.010% | +0.261% | +0.527% | −1.198% |

[Research paper](<https://arxiv.org/abs/1603.06805>) · [Source code](../study/market.hpp) · [ETF ranking](README.md#track-3)

## Method 061

### Wasserstein k-Means

The model sorts recent returns, extracts six representative points from their distribution and updates the closest statistical profile. Two windows with the same average can receive different labels if one contains much larger swings around that average.

**Implementation** · Six empirical quantiles approximate squared Wasserstein distance, with incremental updates to the winning barycenter.

**Limitation** · The six-point quantile grid can miss finer differences within the distribution.

Single-series regimes · **71 of 128** · **+0.105%** · 4/8 positive · 4,609,747 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | +0.296% | +1.700% | +0.351% | +1.576% | +0.267% | +0.976% | +1.318% |

[Research paper](<https://arxiv.org/abs/2110.11848>) · [Source code](../study/market.hpp) · [ETF ranking](README.md#track-1)

## Method 062

### Sliced Wasserstein k-Means

The algorithm combines three return series in four fixed ways and compares six representative values from each resulting distribution. It can distinguish a broad move across all instruments from a period when offsetting moves hide differences between the first two.

**Implementation** · Four fixed projections with six quantiles each approximate sliced Wasserstein distance in a 24-dimensional representation.

**Limitation** · The selected directions cover only a small subset of possible projections.

Synchronized regimes · **11 of 45** · **+0.314%** · 5/8 positive · 576,143 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Synchronized | −0.790% | +1.326% | +1.550% | +0.373% | +2.482% | +0.765% | −0.696% |

[Research paper](<https://arxiv.org/abs/2310.01285>) · [Source code](../study/market.hpp) · [ETF ranking](README.md#track-3)

## Method 063

### Path Signatures, Bilokon et al.

The model combines the order, direction and size of recent moves to describe how the market reached its current level. Two paths with the same cumulative return can receive different labels when their largest moves occur at different points in the window.

**Implementation** · A second-order path signature captures time, returns and absolute variation, with incremental updates to cluster centers.

**Limitation** · The signature stops at order two and includes only three coordinates.

Single-series regimes · **9 of 128** · **+0.731%** · 7/8 positive · 6,119,774 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | +0.455% | +1.226% | +1.363% | +0.290% | +2.373% | +2.049% | +1.881% |

[Research paper](<https://arxiv.org/abs/2107.00066>) · [Source code](../study/market.hpp) · [ETF ranking](README.md#track-1)

## Method 064

### VLSTAR for Realized Covariances

The model tracks how variances and covariances evolve and blends two sets of estimates according to the overall volatility of three instruments. As swings grow larger, a different relationship between current and past measures of risk can become dominant.

**Implementation** · A diagonal vector autoregression estimates two regimes recursively, with a logistic transition driven by the standardized covariance trace.

**Limitation** · Only diagonal autoregressive coefficients and a single logistic gate are fitted.

Synchronized regimes · **10 of 45** · **+0.377%** · 5/8 positive · 4,496,469 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Synchronized | +0.961% | +1.476% | +1.018% | +1.565% | +2.404% | +0.321% | +2.085% |

[Research paper](<https://arxiv.org/abs/2104.03667>) · [Source code](../study/market.hpp) · [ETF ranking](README.md#track-3)

## Method 065

### Hierarchical Clustering of Realized Covariances

The algorithm merges windows with similar covariance patterns until three groups remain, then assigns each new window to the nearest center. The regimes can reflect shifts in the size of individual moves and in how closely the instruments move together.

**Implementation** · Ward clustering groups six distinct entries of the covariance matrix for each completed historical window.

**Limitation** · The three initial centers remain fixed, and later assignments use distance alone.

Synchronized regimes · **3 of 45** · **+0.834%** · 8/8 positive · 4,932,831 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Synchronized | +1.060% | +2.126% | +1.098% | +2.155% | +1.314% | +0.692% | +1.405% |

[Research paper](<https://arxiv.org/abs/2104.03667>) · [Source code](../study/market.hpp) · [ETF ranking](README.md#track-3)

## Method 066

### Correlation States, Münnix et al.

The model compares the three pairwise correlations by their absolute differences and assigns each new window to one of three initial groups. A period when all instruments move together can stand apart from one in which only a single pair remains closely linked.

**Implementation** · Hierarchical clustering uses absolute distances between correlation profiles and weighted averages to update the centers during initialization.

**Limitation** · The first 64 observations determine the centers for all later windows.

Synchronized regimes · **20 of 45** · **+0.128%** · 5/8 positive · 4,586,976 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Synchronized | −0.292% | +1.452% | +0.630% | +0.393% | +0.485% | +1.176% | +0.034% |

[Research paper](<https://pmc.ncbi.nlm.nih.gov/articles/PMC3437514/>) · [Source code](../study/market.hpp) · [ETF ranking](README.md#track-3)

## Method 067

### Residual Correlations, Heckens et al.

The model estimates the dominant direction of movement across the three instruments, removes its contribution and groups windows by the remaining correlations. When a broad market move dominates returns, the remaining links can reveal relationships that are otherwise hard to see.

**Implementation** · Power iteration starts from each coordinate axis and selects the leading direction for projection before clustering residual correlations.

**Limitation** · Each axis gets six iterations, so closely spaced eigenvalues can limit accuracy.

Synchronized regimes · **26 of 45** · **+0.035%** · 4/8 positive · 2,010,365 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Synchronized | −0.268% | −0.226% | −0.056% | +0.329% | +1.026% | +1.667% | +0.280% |

[Research paper](<https://arxiv.org/abs/2004.12336>) · [Source code](../study/market.hpp) · [ETF ranking](README.md#track-3)

## Method 068

### ICC, Procacci and Aste

The model combines average returns with estimates of direct relationships between instruments, dropping weak links before comparing market profiles. The label can highlight periods when two instruments continue to move together after accounting for a third market’s influence.

**Implementation** · The ICC adaptation combines means with thresholded entries of a regularized inverse covariance matrix for three instruments.

**Limitation** · A fixed threshold produces the sparse precision matrix without LoGo estimation.

Synchronized regimes · **9 of 45** · **+0.380%** · 5/8 positive · 2,815,985 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Synchronized | +0.304% | +0.540% | −0.229% | +0.300% | +0.384% | +1.558% | +0.146% |

[Research paper](<https://www.tandfonline.com/doi/full/10.1080/14697688.2019.1622313>) · [Source code](../study/market.hpp) · [ETF ranking](README.md#track-3)

## Method 069

### Probabilistic Classification of Periods in Large Panels

The filter counts how many instruments fall into each volatility category and updates the regime probabilities from those proportions. The label can distinguish an isolated surge in volatility from an episode of wide swings across the whole group.

**Implementation** · A Gaussian mixture with Markov filtering operates on two log ratios of smoothed variance-category counts.

**Limitation** · The study uses three instruments and summarizes the category frequencies with only two numbers.

Synchronized regimes · **2 of 45** · **+0.961%** · 6/8 positive · 3,505,179 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Synchronized | +1.117% | +1.784% | +1.159% | +2.300% | +2.901% | +0.914% | +2.863% |

[Research paper](<https://onlinelibrary.wiley.com/doi/full/10.1002/sam.70084>) · [Source code](../study/market.hpp) · [ETF ranking](README.md#track-3)

## Method 070

### Efficient Frontier Coefficient States

From three instruments’ means and covariances, the model calculates three coefficients linking a target return to the lowest theoretical portfolio variance. The groups can reveal periods when the same target return corresponds to different levels of estimated risk.

**Implementation** · Hierarchical clustering compares three transformed efficient frontier coefficients from completed windows.

**Limitation** · The determinant has a floor of 0.00001, and the coefficients undergo nonlinear transformations before clustering.

Synchronized regimes · **25 of 45** · **+0.055%** · 3/8 positive · 2,842,175 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Synchronized | +0.334% | −0.154% | +0.237% | +0.257% | −0.350% | +0.762% | −0.520% |

[Research paper](<https://arxiv.org/abs/2604.03946>) · [Source code](../study/market.hpp) · [ETF ranking](README.md#track-3)
