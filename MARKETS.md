# Do the leaders travel across markets?

[Overview](README.md) · [All method profiles](catalog/README.md) · [Inputs](data/README.md) · [Reproduction](study/README.md#market-replays-with-frozen-configurations)

We took the configurations selected on 16 exchange-traded instruments and ran each one unchanged on seven additional series. All 240 candidates and all three baselines were included. The seven replays yield 1,743 ranked entries across five tracks.

## Single-series regimes

| Market | Regime leader | Score | 5 min | 1 hour | Daily | Obs/s |
|:--|:--|--:|--:|--:|--:|--:|
| [US100](results/us100.csv) | [ECM](catalog/clustering.md#method-137) | **+2.766%** | +4.708% | +0.508% | +3.082% | 4,108,853 |
| [US500](results/us500.csv) | [Factorial HMM](catalog/markov.md#method-011) | **+4.021%** | +4.711% | +3.585% | +3.767% | 16,725,357 |
| [US30](results/us30.csv) | [Binomial MSM](catalog/markov.md#method-009) | **+2.300%** | +5.002% | +1.914% | −0.017% | 2,422,722 |
| [GER40](results/ger40.csv) | [Binomial MSM](catalog/markov.md#method-009) | **+3.092%** | +4.993% | +2.776% | +1.507% | 2,263,426 |
| [XAUUSD](results/xauusd.csv) | [FEAC-Stream](catalog/clustering.md#method-130) | **+5.544%** | +3.385% | +4.201% | +9.048% | 2,107,242 |
| [EURUSD](results/eurusd.csv) | [Gaussian HMM](catalog/baselines.md#method-243) | **+3.650%** | +2.937% | +0.577% | +7.435% | 16,391,458 |
| [WTI](results/wti.csv) | [Binomial MSM](catalog/markov.md#method-009) | **+5.072%** | +5.284% | +6.197% | +3.737% | 2,366,589 |

The score is the mean percentage reduction in CRPS over 18 combinations of frequency, target and horizon. Speed includes full-history inference and excludes scoring and file access. Select a market to read the full table, including every frequency for every method. Each result describes the implementation and sample used here.

![ECM leads on US100 with a 2.766% reduction in CRPS, followed by MASA and binomial MSM.](figures/us100.svg)

**US100** · ECM groups new observations by how well they fit inside existing clusters. It ranks first on US100 but falls to tenth on US500 and twelfth on US30. Among these three markets, binomial MSM places third, second and first respectively. US100 ends earlier, on October 9, 2026.

![Binomial MSM leads on US30, GER40 and WTI. Factorial HMM leads on US500, FEAC-Stream on gold and the Gaussian HMM on EURUSD.](figures/markets.svg)

**One cutoff for six markets** · The other markets run through December 10, 2026, the last complete common session. Each market receives equal weight in the following summary. This descriptive comparison does not establish a statistically significant lead.

| Rank | Single-series model | Mean CRPS reduction | Markets led |
|--:|:--|--:|--:|
| 1 | [Binomial MSM](catalog/markov.md#method-009) | +3.541% | 3/6 |
| 2 | [Greedy Online Classification, Nystrup et al.](catalog/jumps.md#method-053) | +3.033% | 0/6 |
| 3 | [BIRCH](catalog/clustering.md#method-111) | +3.022% | 0/6 |
| 4 | [BICO](catalog/clustering.md#method-112) | +2.972% | 0/6 |
| 5 | [Fuzzy Jump Model](catalog/jumps.md#method-057) | +2.927% | 0/6 |

## All five tracks

Each ranking is independent. The synchronized track pairs the market with QQQ and SPY. The event track has one candidate and three baselines. Change detectors forecast within the current segment. A high score in that track measures forecast quality, not alarm precision.

### Single-series regimes

| Market | First | Score | Second | Score | Third | Score |
|:--|:--|--:|:--|--:|:--|--:|
| US100 | [ECM](catalog/clustering.md#method-137) | +2.766% | [MASA](catalog/sequences.md#method-076) | +2.579% | [Binomial MSM](catalog/markov.md#method-009) | +2.420% |
| US500 | [Factorial HMM](catalog/markov.md#method-011) | +4.021% | [Binomial MSM](catalog/markov.md#method-009) | +3.862% | [BICO](catalog/clustering.md#method-112) | +3.714% |
| US30 | [Binomial MSM](catalog/markov.md#method-009) | +2.300% | [Factorial HMM](catalog/markov.md#method-011) | +2.075% | [BIRCH](catalog/clustering.md#method-111) | +2.039% |
| GER40 | [Binomial MSM](catalog/markov.md#method-009) | +3.092% | [BIRCH](catalog/clustering.md#method-111) | +2.693% | [MS-AR, Hamilton](catalog/markov.md#method-006) | +2.633% |
| XAUUSD | [FEAC-Stream](catalog/clustering.md#method-130) | +5.544% | [Continuous Jump Model](catalog/jumps.md#method-056) | +4.870% | [Discrete Jump Model](catalog/jumps.md#method-054) | +4.779% |
| EURUSD | [Gaussian HMM](catalog/baselines.md#method-243) | +3.650% | [Binomial MSM](catalog/markov.md#method-009) | +3.249% | [BICO](catalog/clustering.md#method-112) | +3.123% |
| WTI | [Binomial MSM](catalog/markov.md#method-009) | +5.072% | [evoStream](catalog/clustering.md#method-133) | +4.740% | [VDStream](catalog/clustering.md#method-127) | +4.252% |

### Single-series changes

| Market | First | Score | Second | Score | Third | Score |
|:--|:--|--:|:--|--:|:--|--:|
| US100 | [MMDEW](catalog/detection.md#method-183) | +0.391% | [BNDM](catalog/segmentation.md#method-208) | +0.353% | [OCDD](catalog/segmentation.md#method-214) | +0.254% |
| US500 | [BOCPD](catalog/detection.md#method-169) | +0.825% | [ChangeFinder](catalog/segmentation.md#method-206) | +0.811% | [BNDM](catalog/segmentation.md#method-208) | +0.785% |
| US30 | [NN-DVI](catalog/segmentation.md#method-213) | +0.809% | [ChangeFinder](catalog/segmentation.md#method-206) | +0.713% | [BNDM](catalog/segmentation.md#method-208) | +0.630% |
| GER40 | [FLOSS](catalog/detection.md#method-194) | +1.662% | [BOCPD](catalog/detection.md#method-169) | +1.388% | [NPID](catalog/segmentation.md#method-231) | +1.267% |
| XAUUSD | [EWMA](catalog/detection.md#method-173) | +9.639% | [Shiryaev-Roberts](catalog/detection.md#method-174) | +9.616% | [FMA](catalog/detection.md#method-175) | +9.610% |
| EURUSD | [Backward Confidence Sequences](catalog/detection.md#method-198) | +3.186% | [ESPRESSO](catalog/segmentation.md#method-229) | +3.120% | [Contrastive detector by Goldman et al.](catalog/detection.md#method-201) | +2.939% |
| WTI | [FOCuS](catalog/detection.md#method-178) | +7.775% | [Mixture e-detector](catalog/detection.md#method-199) | +7.370% | [MMDEW](catalog/detection.md#method-183) | +7.351% |

### Synchronized regimes

| Market | First | Score | Second | Score | Third | Score |
|:--|:--|--:|:--|--:|:--|--:|
| US100 | [Coupled HMM](catalog/thresholds.md#method-040) | +2.221% | [Nonhomogeneous MS-GAMLSS](catalog/markov.md#method-017) | +2.160% | [NHHM with External Predictors](catalog/thresholds.md#method-036) | +1.974% |
| US500 | [Coupled HMM](catalog/thresholds.md#method-040) | +2.891% | [GRASS](catalog/markov.md#method-022) | +2.443% | [NHHM with External Predictors](catalog/thresholds.md#method-036) | +2.439% |
| US30 | [Coupled HMM](catalog/thresholds.md#method-040) | +2.118% | [GRASS](catalog/markov.md#method-022) | +1.879% | [Sliced Wasserstein k-Means](catalog/jumps.md#method-062) | +1.550% |
| GER40 | [Gaussian HMM](catalog/baselines.md#method-243) | +2.686% | [Coupled HMM](catalog/thresholds.md#method-040) | +2.385% | [Probabilistic Classification of Periods in Large Panels](catalog/jumps.md#method-069) | +2.300% |
| XAUUSD | [StreamStory](catalog/sequences.md#method-082) | +3.881% | [Gaussian HMM](catalog/baselines.md#method-243) | +3.727% | [Probabilistic Classification of Periods in Large Panels](catalog/jumps.md#method-069) | +2.901% |
| EURUSD | [Gaussian HMM](catalog/baselines.md#method-243) | +3.560% | [Volatility Terciles](catalog/baselines.md#method-242) | +2.613% | [Dynamic Connectivity, Allen et al.](catalog/networks.md#method-108) | +2.376% |
| WTI | [BP-AR-HMM](catalog/markov.md#method-013) | +4.253% | [Gaussian HMM](catalog/baselines.md#method-243) | +3.670% | [StreamStory](catalog/sequences.md#method-082) | +3.260% |

### Synchronized changes

| Market | First | Score | Second | Score | Third | Score |
|:--|:--|--:|:--|--:|:--|--:|
| US100 | [WATCH](catalog/segmentation.md#method-217) | +0.946% | [EDFS](catalog/segmentation.md#method-211) | +0.183% | [IGTS](catalog/segmentation.md#method-225) | 0.000% |
| US500 | [EDFS](catalog/segmentation.md#method-211) | +1.310% | [CSDDM](catalog/segmentation.md#method-209) | +0.903% | [WATCH](catalog/segmentation.md#method-217) | +0.770% |
| US30 | [EDFS](catalog/segmentation.md#method-211) | +0.919% | [CSDDM](catalog/segmentation.md#method-209) | +0.475% | [QT-EWMA](catalog/detection.md#method-181) | +0.429% |
| GER40 | [MOUSSE with sequential detection](catalog/detection.md#method-205) | +1.543% | [SWCPD](catalog/segmentation.md#method-218) | +1.431% | [EDFS](catalog/segmentation.md#method-211) | +1.208% |
| XAUUSD | [IGTS](catalog/segmentation.md#method-225) | +8.490% | [SWCPD](catalog/segmentation.md#method-218) | +8.037% | [Subspace-CUSUM](catalog/detection.md#method-196) | +6.821% |
| EURUSD | [Spectral detector by Bao et al.](catalog/detection.md#method-197) | +2.787% | [Inspect](catalog/segmentation.md#method-236) | +2.636% | [OCD](catalog/detection.md#method-179) | +2.472% |
| WTI | [SWCPD](catalog/segmentation.md#method-218) | +6.240% | [Gösmann, Stoehr, Heiny and Dette](catalog/detection.md#method-180) | +5.605% | [QT-EWMA](catalog/detection.md#method-181) | +5.521% |

### Event-time regimes

| Market | First | Score | Second | Score | Third | Score |
|:--|:--|--:|:--|--:|:--|--:|
| US100 | [Markov-Modulated Hawkes Process](catalog/markov.md#method-028) | +0.774% | [Gaussian HMM](catalog/baselines.md#method-243) | +0.437% | [Single State](catalog/baselines.md#method-241) | 0.000% |
| US500 | [Markov-Modulated Hawkes Process](catalog/markov.md#method-028) | +0.388% | [Gaussian HMM](catalog/baselines.md#method-243) | +0.211% | [Volatility Terciles](catalog/baselines.md#method-242) | +0.200% |
| US30 | [Markov-Modulated Hawkes Process](catalog/markov.md#method-028) | +0.665% | [Volatility Terciles](catalog/baselines.md#method-242) | +0.532% | [Gaussian HMM](catalog/baselines.md#method-243) | +0.433% |
| GER40 | [Markov-Modulated Hawkes Process](catalog/markov.md#method-028) | +0.646% | [Volatility Terciles](catalog/baselines.md#method-242) | +0.198% | [Single State](catalog/baselines.md#method-241) | 0.000% |
| XAUUSD | [Markov-Modulated Hawkes Process](catalog/markov.md#method-028) | +0.673% | [Gaussian HMM](catalog/baselines.md#method-243) | +0.322% | [Volatility Terciles](catalog/baselines.md#method-242) | +0.050% |
| EURUSD | [Markov-Modulated Hawkes Process](catalog/markov.md#method-028) | +0.670% | [Volatility Terciles](catalog/baselines.md#method-242) | +0.236% | [Gaussian HMM](catalog/baselines.md#method-243) | +0.176% |
| WTI | [Markov-Modulated Hawkes Process](catalog/markov.md#method-028) | +0.272% | [Gaussian HMM](catalog/baselines.md#method-243) | +0.051% | [Volatility Terciles](catalog/baselines.md#method-242) | +0.021% |

## What the data covers

The same 09:30 to 16:00 New York window, shortened on early closes, keeps all markets on the ETF study clock. The German index, currency and commodity series cover this window only. We leave gaps in place and use observations available at each decision. Evaluation starts February 27, 2026. The US100 series and the other six replays come from different sources. The six markets use published OANDA price histories, which can differ from other brokers.

[US100 input](data/us100.zip) · [Six-market inputs](data/six-markets.zip) · [Source manifest](data/market-sources.json) · [Download all market results](results/README.md#six-additional-markets)
