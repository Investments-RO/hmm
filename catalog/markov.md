# Markov models and latent dynamics

[Study](../README.md) · [All rankings](README.md) · [Market replays](../MARKETS.md) · [Methodology](../study/README.md)

How can unobserved states explain a sequence of returns? These models update the odds of staying in a regime or switching to another.

The score measures how much the method reduced forecast error (CRPS) relative to pooled history. The count out of eight shows how many instruments improved. Speed covers the full input history. Each profile describes our adaptation. The linked paper identifies the original idea.

[Sticky HDP-HMM (iHMM)](#method-001) · [BR-iHMM](#method-002) · [DS-HDP-HMM](#method-003) · [RS-HDP-HMM](#method-004) · [HDP-HSMM](#method-005) · [MS-AR, Hamilton](#method-006) · [MS-GARCH](#method-007) · [MS-SV](#method-008) · [Binomial Markov-Switching Multifractal](#method-009) · [Financial HHMM](#method-010) · [Factorial HMM](#method-011) · [HDP-HMM-LT](#method-012) · [BP-AR-HMM](#method-013) · [HDP-SLDS](#method-014) · [FlowHMM](#method-015) · [HDP-Flow](#method-016) · [Nonhomogeneous MS-GAMLSS](#method-017) · [rSLDS](#method-018) · [SNLDS](#method-019) · [RED-SDS](#method-020) · [DS³M](#method-021) · [GRASS](#method-022) · [HSRDM](#method-023) · [Switching Diffusion](#method-024) · [Markovian RNN](#method-025) · [RHINE](#method-026) · [GRSTU](#method-027) · [Markov-Modulated Hawkes Process](#method-028) · [FlowMSM](#method-029) · [Time-Adaptive Gaussian Model](#method-030)

## Method 001

### Sticky HDP-HMM (iHMM)

Each new return prompts a choice between staying in the current regime, revisiting a familiar one and opening a new state. A turbulent spell can recover the label of an earlier episode even after a long stretch of calm.

**Implementation** · A sticky hierarchical Dirichlet process tracks shared table counts, draws states sequentially and scores observations with a Student’s t predictive distribution.

**Limitation** · The filter samples one path with at most 48 states, so it only approximates inference in an unbounded iHMM.

Single-series regimes · **98 of 128** · **−0.141%** · 4/8 positive · 4,023,036 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | +0.318% | +0.644% | +0.256% | +0.496% | +0.220% | −0.021% | +0.330% |

[Research paper](<https://arxiv.org/abs/0905.2592>) · [Source code](../study/latent.hpp) · [ETF ranking](README.md#track-1)

## Method 002

### BR-iHMM

The model processes returns in batches of 3, 5 or 8 and gives extreme values less weight when updating a regime’s profile. An isolated spike has less influence on the profile, and the label stays in place until the next batch closes.

**Implementation** · The adaptation samples one HDP path for completed batches and applies inverse-quadratic weights to the Student’s t updates.

**Limitation** · Robust weighting applies to parameter updates on a single sampled path.

Single-series regimes · **60 of 128** · **+0.185%** · 6/8 positive · 2,306,469 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | +1.059% | +1.342% | +0.781% | +1.190% | +1.059% | +0.640% | +1.474% |

[Research paper](<https://proceedings.mlr.press/v306/yiu26a.html>) · [Source code](../study/latent.hpp) · [ETF ranking](README.md#track-1)

## Method 003

### DS-HDP-HMM

The model estimates how often a regime simply persists and how often a fresh transition leads back to that same regime. This distinction matters when long quiet stretches coexist with frequent returns to calm after brief disruptions.

**Implementation** · A separate beta-Bernoulli decision governs persistence before the filter samples a transition from the HDP.

**Limitation** · Persistence uses the posterior beta mean conditional on one sampled path.

Single-series regimes · **90 of 128** · **−0.043%** · 3/8 positive · 3,968,215 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | +0.286% | +0.515% | +0.112% | +0.237% | −0.143% | +0.221% | +0.353% |

[Research paper](<https://arxiv.org/abs/2004.03019>) · [Source code](../study/latent.hpp) · [ETF ranking](README.md#track-1)

## Method 004

### RS-HDP-HMM

The size of the previous move affects the probability of staying in the current regime, and the model updates that relationship over time. A sharp move can have different implications for persistence in a quiet market and in an already volatile one.

**Implementation** · A state-specific logistic gate takes the absolute lagged return and updates its coefficients online by gradient descent.

**Limitation** · The gate uses one lagged predictor and a local gradient update.

Single-series regimes · **115 of 128** · **−0.444%** · 2/8 positive · 5,044,826 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | +0.284% | +0.690% | +0.327% | +0.467% | +0.101% | +0.130% | +0.580% |

[Research paper](<https://arxiv.org/abs/2411.04278>) · [Source code](../study/latent.hpp) · [ETF ranking](README.md#track-1)

## Method 005

### HDP-HSMM

The model tracks how long the current regime has lasted and learns how often similar episodes ended at that age. The same move can carry different weight near the start of a volatile spell and much later in the episode.

**Implementation** · An HDP prior governs destinations, while beta-Bernoulli hazards govern exits and exclude the current state from the next destination.

**Limitation** · Durations fall into 16 logarithmic bins, each with a separate exit probability.

Single-series regimes · **96 of 128** · **−0.100%** · 4/8 positive · 3,428,287 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | +0.158% | +0.274% | +0.078% | +0.532% | +0.196% | +0.290% | +0.603% |

[Research paper](<https://jmlr.org/papers/v14/johnson13a.html>) · [Source code](../study/latent.hpp) · [ETF ranking](README.md#track-1)

## Method 006

### MS-AR, Hamilton

Three linear models relate the current return to the previous one and update their coefficients in proportion to each regime’s probability. The labels can distinguish stretches of momentum, reversals and periods with little dependence on the previous move.

**Implementation** · Three AR(1) regressions use recursive updates weighted by filtered state probabilities and a fixed transition matrix.

**Limitation** · The implementation estimates regressions sequentially and holds transition probabilities fixed.

Single-series regimes · **18 of 128** · **+0.631%** · 7/8 positive · 9,176,409 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | +2.014% | +2.513% | +1.293% | +2.633% | +1.249% | +2.022% | +2.666% |

[Research paper](<https://doi.org/10.2307/1912559>) · [Source code](../study/latent.hpp) · [ETF ranking](README.md#track-1)

## Method 007

### MS-GARCH

Three volatility estimates evolve in parallel, each combining its previous level, the last squared return and a regime-specific baseline. After a shock, the estimates help distinguish a quick return to calm from a more persistent rise in volatility.

**Implementation** · The filter evaluates three parallel GARCH(1,1) variance recursions and updates the regime probabilities through a Markov chain.

**Limitation** · Each regime has fixed coefficients and a separate variance history.

Single-series regimes · **59 of 128** · **+0.203%** · 5/8 positive · 11,512,935 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | +1.843% | +1.505% | +0.647% | +1.894% | +0.915% | +0.793% | +0.924% |

[Research paper](<https://www.jstatsoft.org/article/view/v091i04>) · [Source code](../study/latent.hpp) · [ETF ranking](README.md#track-1)

## Method 008

### MS-SV

The filter tracks 18 possible volatility paths and makes more copies of those that best explain the latest return. The label reflects the combined support for each regime when several volatility paths could explain a large move.

**Implementation** · A bootstrap particle filter models log variance as an AR(1) process with a regime-specific mean and systematic resampling.

**Limitation** · Only 18 particles represent the distribution, and the filter resamples at every step.

Single-series regimes · **64 of 128** · **+0.169%** · 4/8 positive · 1,456,138 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | +1.064% | +1.912% | +1.052% | +1.611% | +1.398% | +1.244% | +1.938% |

[Research paper](<https://www.sciencedirect.com/science/article/pii/S2452306218300352>) · [Source code](../study/latent.hpp) · [ETF ranking](README.md#track-1)

## Method 009

### Binomial Markov-Switching Multifractal

Three to five factors change at different speeds, and their product determines the variance of returns. Two equally volatile periods can receive different labels when one reflects a brief shock and the other a more persistent pattern.

**Implementation** · The binomial MSM filter evaluates all 8, 16 or 32 joint configurations and reports the most probable one.

**Limitation** · The multipliers are fixed at 0.4 and 1.6, and the renewal rates remain fixed throughout evaluation.

Single-series regimes · **2 of 128** · **+1.115%** · 7/8 positive · 2,323,313 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | +2.420% | +3.862% | +2.300% | +3.092% | +3.668% | +3.249% | +5.072% |

[Research paper](<https://doi.org/10.1093/jjfinec/nbh003>) · [Source code](../study/latent.hpp) · [ETF ranking](README.md#track-1)

## Method 010

### Financial HHMM

The model tracks two broad trends, each with two volatility levels, and resets the volatility probabilities when the trend changes. The reported trend can stay the same as the market moves between small fluctuations and much wider swings.

**Implementation** · A two-level hierarchical HMM sums the filtered probabilities of the volatility substates within each trend.

**Limitation** · The hierarchy allows two trends and two volatility levels per trend.

Single-series regimes · **121 of 128** · **−0.785%** · 2/8 positive · 17,369,571 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | −0.487% | +1.047% | +0.799% | +0.290% | −2.482% | −0.956% | −0.312% |

[Research paper](<https://arxiv.org/abs/2007.14874>) · [Source code](../study/latent.hpp) · [ETF ranking](README.md#track-1)

## Method 011

### Factorial HMM

Separate processes track direction and volatility, and the filter compares all four combinations after each observation. The labels can distinguish a smooth rise from a choppy advance and make the same distinction during declines.

**Implementation** · Two independent binary Markov chains define a joint state that the filter evaluates exactly over all combinations.

**Limitation** · Both transition rules and the parameters of the return distributions are fixed.

Single-series regimes · **43 of 128** · **+0.375%** · 5/8 positive · 16,742,520 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | +2.035% | +4.021% | +2.075% | +2.305% | +0.810% | +1.870% | +1.990% |

[Research paper](<https://doi.org/10.1023/A:1007425814087>) · [Source code](../study/latent.hpp) · [ETF ranking](README.md#track-1)

## Method 012

### HDP-HMM-LT

The model initially gives less weight to moves between regimes whose average returns differ substantially. A gradual shift can pass through an intermediate state, while a familiar abrupt transition still draws support from its history.

**Implementation** · The truncated HDP discounts prior transition mass according to the squared distance between state emission means.

**Limitation** · Proximity depends only on emission means along one sampled path, with no retrospective sampling.

Single-series regimes · **106 of 128** · **−0.226%** · 2/8 positive · 2,887,349 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | +0.138% | +0.641% | +0.121% | +0.171% | −0.067% | +0.071% | +0.190% |

[Research paper](<https://proceedings.mlr.press/v70/dawson17a.html>) · [Source code](../study/latent.hpp) · [ETF ranking](README.md#track-1)

## Method 013

### BP-AR-HMM

Three instruments share a set of models for successive returns, and the algorithm periodically reassesses which models apply to each instrument. A joint label can capture synchronized behavior or a change that starts in just one instrument.

**Implementation** · A truncated beta-Bernoulli approximation uses three shared autoregressions and recursive scores to select an active subset for each series.

**Limitation** · The filter revisits the active models every 16 observations and can choose from only three regressions.

Synchronized regimes · **43 of 45** · **−0.888%** · 3/8 positive · 5,948,367 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Synchronized | −7.550% | −29.212% | −1.781% | −0.872% | +2.299% | +0.183% | +4.253% |

[Research paper](<https://arxiv.org/abs/1308.4747>) · [Source code](../study/latent.hpp) · [ETF ranking](README.md#track-3)

## Method 014

### HDP-SLDS

The filter estimates an underlying signal and corrects it after each observation using the linear rule for the sampled regime. A brief fluctuation can have a different effect from a sustained change in the way returns evolve.

**Implementation** · A single HDP path selects a recursively fitted linear model for a scalar Kalman update.

**Limitation** · The continuous state is one-dimensional, and the filter retains one discrete path.

Single-series regimes · **110 of 128** · **−0.344%** · 0/8 positive · 4,077,162 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | −0.082% | +0.168% | +0.093% | +0.019% | +0.301% | −0.425% | +0.254% |

[Research paper](<https://arxiv.org/abs/1003.3829>) · [Source code](../study/latent.hpp) · [ETF ranking](README.md#track-1)

## Method 015

### FlowHMM

Each regime learns a transformation that preserves the order of returns while changing the spacing between them. A market with many small moves and a few large jumps can have a distinct profile even when its average return barely changes.

**Implementation** · The online HMM uses a monotone residual tanh transformation per state and includes its exact Jacobian in the likelihood.

**Limitation** · Each state has just one scalar transformation.

Single-series regimes · **73 of 128** · **+0.096%** · 4/8 positive · 5,790,337 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | +1.666% | +2.342% | +1.183% | +2.122% | +0.464% | +1.766% | +0.674% |

[Research paper](<https://proceedings.neurips.cc/paper_files/paper/2022/hash/39c5871aa13be86ab978cba7069cbcec-Abstract.html>) · [Source code](../study/latent.hpp) · [ETF ranking](README.md#track-1)

## Method 016

### HDP-Flow

The model transforms each instrument’s returns separately and then compares all three with a common distribution for each regime. A shared burst of activity can emerge even when an unusual move looks very different across instruments.

**Implementation** · The HDP uses separate monotone flows for each channel and a shared Student’s t emission model within each state.

**Limitation** · The flows are scalar and train on one set of series, without offline learning across groups.

Synchronized regimes · **14 of 45** · **+0.196%** · 6/8 positive · 609,425 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Synchronized | +0.872% | +1.152% | +0.992% | +0.819% | +0.397% | +0.415% | +0.330% |

[Research paper](<https://proceedings.mlr.press/v286/tonekaboni25a.html>) · [Source code](../study/latent.hpp) · [ETF ranking](README.md#track-3)

## Method 017

### Nonhomogeneous MS-GAMLSS

The previous return on a second instrument helps explain the level and spread of the first, while a third instrument influences regime persistence. The model can capture different responses to gains and losses in a related market, including periods with extreme moves.

**Implementation** · This reduced Student’s t model combines a linear spline for location, a log-linear scale model and logistic transitions.

**Limitation** · The location function has one bend, and each regime has fixed degrees of freedom.

Synchronized regimes · **21 of 45** · **+0.094%** · 5/8 positive · 5,132,392 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Synchronized | +2.160% | +1.393% | +0.658% | +1.639% | −0.417% | +1.612% | +2.230% |

[Research paper](<https://arxiv.org/abs/2601.03760>) · [Source code](../study/latent.hpp) · [ETF ranking](README.md#track-3)

## Method 018

### rSLDS

Three linear models estimate a continuous signal whose previous value helps determine the next regime. The same size move can mean something different after a run of gains than after a run of losses.

**Implementation** · Interacting scalar Kalman filters use softmax transition probabilities that depend on the continuous state.

**Limitation** · Each mode retains only the mean and variance of the incoming mixture.

Single-series regimes · **26 of 128** · **+0.515%** · 8/8 positive · 5,743,280 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | +1.896% | +2.365% | +0.729% | +0.451% | −0.102% | +1.423% | +1.791% |

[Research paper](<https://proceedings.mlr.press/v54/linderman17a.html>) · [Source code](../study/latent.hpp) · [ETF ranking](README.md#track-1)

## Method 019

### SNLDS

The filter compares three nonlinear ways an underlying signal might evolve and adjusts them after observing the latest return. It can distinguish steady responses to moderate moves from periods when the response levels off as moves grow larger.

**Implementation** · Three scalar tanh dynamics use extended Kalman updates and local gradients.

**Limitation** · The implementation linearizes each mode locally and trains one step at a time without offline variational inference.

Single-series regimes · **23 of 128** · **+0.564%** · 6/8 positive · 4,358,038 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | +2.103% | +2.140% | +1.341% | +2.334% | +1.616% | +2.161% | +2.239% |

[Research paper](<https://proceedings.mlr.press/v119/dong20e.html>) · [Source code](../study/latent.hpp) · [ETF ranking](README.md#track-1)

## Method 020

### RED-SDS

The filter tracks several possible ages for the current episode and requires a regime change after at most 32 observations. A move early in a volatile episode can receive a different interpretation from one near the model’s duration limit.

**Implementation** · A recurrent exit hazard governs a joint distribution over regime and age, with an extended Kalman filter for the continuous state.

**Limitation** · Durations stop at 32 steps, and the continuous dynamics use local linearization.

Single-series regimes · **49 of 128** · **+0.300%** · 5/8 positive · 1,820,918 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | +1.112% | +1.744% | +1.082% | +1.291% | +0.447% | +0.850% | +1.650% |

[Research paper](<https://arxiv.org/abs/2110.13878>) · [Source code](../study/latent.hpp) · [ETF ranking](README.md#track-1)

## Method 021

### DS³M

Each regime keeps its own memory of recent activity and uses it to estimate both the underlying signal and the chances of switching. Two sequences that end with the same return can receive different labels if their earlier paths differ.

**Implementation** · This compact model combines a recurrent unit per mode with a continuous Gaussian state and local linearization.

**Limitation** · Each mode has one recurrent activation and one scalar continuous state.

Single-series regimes · **22 of 128** · **+0.569%** · 6/8 positive · 3,527,650 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | +0.987% | +2.201% | +0.560% | +2.049% | +1.141% | +2.374% | +2.240% |

[Research paper](<https://arxiv.org/abs/2106.02329>) · [Source code](../study/latent.hpp) · [ETF ranking](README.md#track-1)

## Method 022

### GRASS

The algorithm updates a network of three instruments by comparing each current move with earlier moves in the other two. The joint label can highlight periods when volatility appears in one market and then spreads to others.

**Implementation** · A weighted graph of lagged relationships links two modes per instrument, with joint filtering over all eight configurations.

**Limitation** · Edge weights come from lagged products, and each instrument has only two modes.

Synchronized regimes · **8 of 45** · **+0.431%** · 6/8 positive · 1,749,412 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Synchronized | +1.859% | +2.443% | +1.879% | +1.932% | +1.712% | +1.748% | +1.689% |

[Research paper](<https://arxiv.org/abs/2306.00370>) · [Source code](../study/latent.hpp) · [ETF ranking](README.md#track-3)

## Method 023

### HSRDM

A shared market state influences the three instruments, and the filter combines the probabilities of individual configurations to identify the dominant market state. One instrument can jump without changing the label if the other two still support the same broader environment.

**Implementation** · The filter tracks 16 joint configurations and reports the marginal state of the binary parent, whose previous value conditions the child transitions.

**Limitation** · The hierarchy contains one binary parent and three binary children.

Synchronized regimes · **12 of 45** · **+0.271%** · 4/8 positive · 614,402 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Synchronized | +1.719% | +1.786% | +1.385% | +1.665% | +0.634% | +0.614% | +0.653% |

[Research paper](<https://arxiv.org/abs/2401.14973>) · [Source code](../study/latent.hpp) · [ETF ranking](README.md#track-3)

## Method 024

### Switching Diffusion

Three regimes describe how quickly returns move back toward different reference levels and how widely they fluctuate along the way. The label can distinguish short-lived deviations from periods when the effect of a move lasts several observations.

**Implementation** · The filter uses Ornstein-Uhlenbeck dynamics with regime-specific mean reversion and a Markov transition law for regularly spaced samples.

**Limitation** · The sampling interval and diffusion parameters are fixed.

Single-series regimes · **68 of 128** · **+0.138%** · 5/8 positive · 5,524,364 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | +2.277% | +2.376% | +1.443% | +2.066% | +0.573% | +2.285% | +1.564% |

[Research paper](<https://arxiv.org/abs/2109.14492>) · [Source code](../study/latent.hpp) · [ETF ranking](README.md#track-1)

## Method 025

### Markovian RNN

Three small neural networks use the previous return and their own memories to estimate the current value, and the filter compares their errors. The label identifies which response to recent market movements best fits the sequence now unfolding.

**Implementation** · Three single-unit Elman networks train one step at a time, with Markov filtering of their prediction errors.

**Limitation** · Learning uses local gradients without backpropagation through the full history.

Single-series regimes · **27 of 128** · **+0.511%** · 8/8 positive · 6,068,305 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | +2.192% | +2.512% | +1.218% | +2.401% | +1.188% | +2.115% | +2.308% |

[Research paper](<https://arxiv.org/abs/2006.10119>) · [Source code](../study/latent.hpp) · [ETF ranking](README.md#track-1)

## Method 026

### RHINE

The algorithm groups 24 reference points drawn from the first 64 observations according to the level and size of moves across three instruments. Each later observation is compared with those initial examples, making a return to a familiar market pattern easier to spot.

**Implementation** · The adaptation uses a Gaussian kernel and an eigengap criterion for spectral clustering, then assigns new points by weighted votes.

**Limitation** · The initial 64 observations determine the clusters, and the forecasting component is omitted.

Synchronized regimes · **31 of 45** · **−0.039%** · 4/8 positive · 4,054,160 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Synchronized | +0.994% | +0.924% | +0.506% | −0.143% | −1.590% | +0.344% | −0.342% |

[Research paper](<https://epubs.siam.org/doi/10.1137/1.9781611978032.61>) · [Source code](../study/latent.hpp) · [ETF ranking](README.md#track-3)

## Method 027

### GRSTU

The model compares the size of the latest move with the current regime’s typical level and learns when to reconsider the label. After an unexpected jump in volatility, the response depends partly on how the model handled similar surprises in the past.

**Implementation** · A logistic recurrent gate mixes the current state with a softmax distribution, and a straight-through gradient updates the discrete choice.

**Limitation** · The gradient uses a one-step continuous approximation to a discrete decision.

Single-series regimes · **100 of 128** · **−0.143%** · 2/8 positive · 12,828,951 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | −0.116% | −0.027% | +0.165% | −0.207% | −0.244% | +0.099% | −0.273% |

[Research paper](<https://papers.ssrn.com/sol3/papers.cfm?abstract_id=4810879>) · [Source code](../study/latent.hpp) · [ETF ranking](README.md#track-1)

## Method 028

### Markov-Modulated Hawkes Process

The first 32 intervals between price changes establish a time scale, then the model compares three patterns of rising and fading activity. A cluster of closely spaced events can signal intense trading activity even when the price changes are small.

**Implementation** · Three exponentially decaying Hawkes intensities use strictly positive waiting times, with Markov switching at event times.

**Limitation** · The intensity parameters are fixed, and the initial 32 intervals determine the time scale.

Event-time regimes · **1 of 4** · **+0.467%** · 7/8 positive · 8,594,941 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Event time | +0.774% | +0.388% | +0.665% | +0.646% | +0.673% | +0.670% | +0.272% |

[Research paper](<https://arxiv.org/abs/2502.04027>) · [Source code](../study/latent.hpp) · [ETF ranking](README.md#track-5)

## Method 029

### FlowMSM

The model processes three instruments in a fixed order, using each instrument’s past return and the current reading from the preceding instrument where available. The label can reveal when simultaneous moves across markets follow a different pattern after accounting for each market’s recent history.

**Implementation** · A triangular residual flow conditions on lagged values and includes the exact Jacobian of the transformation.

**Limitation** · The order of the three channels is fixed, and each can depend directly on only its immediate predecessor at the same time step.

Synchronized regimes · **6 of 45** · **+0.469%** · 6/8 positive · 1,001,570 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Synchronized | +1.538% | +1.422% | +1.123% | +1.115% | +0.743% | +0.738% | +0.504% |

[Research paper](<https://proceedings.mlr.press/v306/hulsman26a.html>) · [Source code](../study/latent.hpp) · [ETF ranking](README.md#track-3)

## Method 030

### Time-Adaptive Gaussian Model

The filter updates correlations within each regime and weakens small links between instruments after accounting for the third series. Two instruments may move together because both respond to a third market, or because a closer relationship remains between them.

**Implementation** · The TAGM approximation derives a sparse Gaussian precision matrix from recursive state-specific correlations using soft thresholding.

**Limitation** · The threshold applies to cofactors, the determinant is regularized and there is no global optimization.

Synchronized regimes · **44 of 45** · **−0.979%** · 1/8 positive · 6,717,179 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Synchronized | −1.796% | −0.241% | −0.236% | −0.681% | −0.036% | −0.683% | +0.989% |

[Research paper](<https://arxiv.org/abs/2102.01238>) · [Source code](../study/latent.hpp) · [ETF ranking](README.md#track-3)
