# The algorithm field guide

[Study](../README.md) · [Market replays](../MARKETS.md) · [Methodology](../study/README.md) · [Scores](../results/etf.csv) · [Data](../data/README.md)

**Find a method by name or ID, then select it to read the profile.** Each entry explains the mechanism, what it can pick up in financial data, the implementation we ran and a limitation. Each ID is fixed. Ranks are specific to a task and an input type.

## Five leaderboards

[Single-series regimes (128)](#track-1) · [Single-series changes (57)](#track-2) · [Synchronized regimes (45)](#track-3) · [Synchronized changes (15)](#track-4) · [Event-time regimes (4)](#track-5)

## Families

| ID | Guide | Profiles |
|:--|:--|--:|
| 001–030 | [Markov models and latent dynamics](markov.md) | 30 |
| 031–052 | [Thresholds, memory and transitions](thresholds.md) | 22 |
| 053–070 | [Market regimes and jump models](jumps.md) | 18 |
| 071–092 | [Temporal segmentation and sequence patterns](sequences.md) | 22 |
| 093–110 | [Recurrence and dynamic networks](networks.md) | 18 |
| 111–140 | [Incremental clustering](clustering.md) | 30 |
| 141–150 | [Self-organization and prototypes](prototypes.md) | 10 |
| 151–168 | [Distributions, curves and time series shapes](distributions.md) | 18 |
| 169–205 | [Online change detection](detection.md) | 37 |
| 206–240 | [Distribution shifts and segmentation](segmentation.md) | 35 |
| 241–243 | [Reference models](baselines.md) | 3 |

The score is the percentage reduction in continuous ranked probability score (CRPS) relative to pooled history. Higher is better. The ETF column counts held-out instruments with a positive score. Throughput uses the full history. P99 measures the 99th percentile of update time on SPY in nanoseconds. Rankings use unrounded scores.

## Track 1

### Single-series regimes

Each forecast draws on earlier episodes of the current regime. The ranking includes three baselines.

| Rank | ID | Method | Score | ETF | Obs/s | P99 (ns) |
|--:|--:|:--|--:|--:|--:|--:|
| 1 | 243 | [Gaussian HMM](baselines.md#method-243) · baseline | +1.224% | 8/8 | 16,412,556 | 100 |
| 2 | 9 | [Binomial Markov-Switching Multifractal](markov.md#method-009) | +1.115% | 7/8 | 2,323,313 | 646 |
| 3 | 165 | [DP-GP for Structured Time Series](distributions.md#method-165) | +0.950% | 8/8 | 786,822 | 1,862 |
| 4 | 137 | [ECM](clustering.md#method-137) | +0.901% | 6/8 | 5,072,003 | 267 |
| 5 | 57 | [Fuzzy Jump Model](jumps.md#method-057) | +0.808% | 7/8 | 9,031,459 | 206 |
| 6 | 143 | [Fuzzy ART](prototypes.md#method-143) | +0.757% | 7/8 | 3,686,794 | 383 |
| 7 | 93 | [Recurrence Grammar](networks.md#method-093) | +0.748% | 8/8 | 8,920,313 | 232 |
| 8 | 112 | [BICO](clustering.md#method-112) | +0.743% | 6/8 | 4,349,502 | 632 |
| 9 | 63 | [Path Signatures, Bilokon et al.](jumps.md#method-063) | +0.731% | 7/8 | 6,119,774 | 250 |
| 10 | 94 | [Recurrence Networks, Vega et al.](networks.md#method-094) | +0.719% | 7/8 | 4,517,581 | 381 |
| 11 | 131 | [CFCP](clustering.md#method-131) | +0.704% | 7/8 | 2,640,859 | 2,589 |
| 12 | 42 | [Bayesian Higher-Order HMM](thresholds.md#method-042) | +0.672% | 8/8 | 6,544,285 | 184 |
| 13 | 162 | [ARMA Mixtures, Xiong and Yeung](distributions.md#method-162) | +0.663% | 7/8 | 4,738,491 | 285 |
| 14 | 111 | [BIRCH](clustering.md#method-111) | +0.659% | 7/8 | 1,895,932 | 1,759 |
| 15 | 122 | [E-Stream](clustering.md#method-122) | +0.654% | 7/8 | 5,913,851 | 334 |
| 16 | 115 | [StreamKM++](clustering.md#method-115) | +0.636% | 7/8 | 728,009 | 23,719 |
| 17 | 34 | [MS with Score-Driven Transitions](thresholds.md#method-034) | +0.633% | 7/8 | 7,172,352 | 209 |
| 18 | 6 | [MS-AR, Hamilton](markov.md#method-006) | +0.631% | 7/8 | 9,176,409 | 208 |
| 19 | 123 | [SOStream](clustering.md#method-123) | +0.611% | 6/8 | 3,379,793 | 1,485 |
| 20 | 75 | [TICC](sequences.md#method-075) | +0.594% | 6/8 | 5,339,511 | 801 |
| 21 | 133 | [evoStream](clustering.md#method-133) | +0.593% | 6/8 | 1,579,678 | 4,108 |
| 22 | 21 | [DS³M](markov.md#method-021) | +0.569% | 6/8 | 3,527,650 | 332 |
| 23 | 19 | [SNLDS](markov.md#method-019) | +0.564% | 6/8 | 4,358,038 | 272 |
| 24 | 76 | [MASA](sequences.md#method-076) | +0.541% | 6/8 | 5,006,514 | 814 |
| 25 | 46 | [Harmonic HMM](thresholds.md#method-046) | +0.529% | 8/8 | 12,264,771 | 320 |
| 26 | 18 | [rSLDS](markov.md#method-018) | +0.515% | 8/8 | 5,743,280 | 277 |
| 27 | 25 | [Markovian RNN](markov.md#method-025) | +0.511% | 8/8 | 6,068,305 | 210 |
| 28 | 71 | [StreamScope](sequences.md#method-071) | +0.489% | 6/8 | 1,783,691 | 2,926 |
| 29 | 53 | [Greedy Online Classification, Nystrup et al.](jumps.md#method-053) | +0.470% | 6/8 | 9,918,697 | 202 |
| 30 | 56 | [Continuous Jump Model](jumps.md#method-056) | +0.467% | 6/8 | 7,661,426 | 181 |
| 31 | 33 | [GMAR](thresholds.md#method-033) | +0.467% | 7/8 | 6,783,160 | 219 |
| 32 | 127 | [VDStream](clustering.md#method-127) | +0.464% | 6/8 | 2,420,168 | 2,587 |
| 33 | 129 | [BOCEDS](clustering.md#method-129) | +0.456% | 7/8 | 2,657,507 | 2,305 |
| 34 | 50 | [Cloned HMM](thresholds.md#method-050) | +0.449% | 7/8 | 14,854,209 | 161 |
| 35 | 48 | [Functional HSMM](thresholds.md#method-048) | +0.428% | 5/8 | 4,036,909 | 1,030 |
| 36 | 54 | [Discrete Jump Model](jumps.md#method-054) | +0.427% | 6/8 | 8,205,049 | 174 |
| 37 | 125 | [MCMSTStream](clustering.md#method-125) | +0.416% | 6/8 | 2,641,978 | 2,276 |
| 38 | 135 | [HDDStream](clustering.md#method-135) | +0.397% | 6/8 | 1,699,083 | 3,707 |
| 39 | 35 | [MS with Endogenous Switching](thresholds.md#method-035) | +0.394% | 5/8 | 9,633,591 | 195 |
| 40 | 136 | [Online Frame-Based Clustering](clustering.md#method-136) | +0.388% | 6/8 | 5,859,943 | 510 |
| 41 | 113 | [CluStream](clustering.md#method-113) | +0.380% | 6/8 | 1,552,843 | 3,806 |
| 42 | 120 | [MuDi-Stream](clustering.md#method-120) | +0.375% | 8/8 | 1,981,376 | 2,975 |
| 43 | 11 | [Factorial HMM](markov.md#method-011) | +0.375% | 5/8 | 16,742,520 | 109 |
| 44 | 144 | [TopoART](prototypes.md#method-144) | +0.347% | 5/8 | 2,038,212 | 1,385 |
| 45 | 47 | [GP-HSMM](thresholds.md#method-047) | +0.333% | 6/8 | 691,814 | 1,385 |
| 46 | 157 | [USSL](distributions.md#method-157) | +0.329% | 7/8 | 1,810,381 | 729 |
| 47 | 126 | [SWClustering](clustering.md#method-126) | +0.323% | 6/8 | 3,356,453 | 871 |
| 48 | 118 | [D-Stream](clustering.md#method-118) | +0.307% | 4/8 | 1,719,729 | 4,384 |
| 49 | 20 | [RED-SDS](markov.md#method-020) | +0.300% | 5/8 | 1,820,918 | 727 |
| 50 | 97 | [Topological K-Means for Heavy-Tailed Returns](networks.md#method-097) | +0.299% | 6/8 | 4,821,637 | 1,020 |
| 51 | 77 | [AutoPlait](sequences.md#method-077) | +0.294% | 7/8 | 1,018,499 | 6,399 |
| 52 | 87 | [iERAL](sequences.md#method-087) | +0.263% | 6/8 | 519,366 | 2,481 |
| 53 | 119 | [CEDAS](clustering.md#method-119) | +0.251% | 6/8 | 3,166,632 | 2,221 |
| 54 | 74 | [Memory for Recurring Clusters, Namitha et al.](sequences.md#method-074) | +0.248% | 4/8 | 5,257,122 | 585 |
| 55 | 124 | [FlockStream](clustering.md#method-124) | +0.241% | 7/8 | 2,305,882 | 2,066 |
| 56 | 159 | [TADPole](distributions.md#method-159) | +0.224% | 5/8 | 587,402 | 4,714 |
| 57 | 149 | [SOINN](prototypes.md#method-149) | +0.221% | 5/8 | 2,799,911 | 540 |
| 58 | 163 | [Random-Effects Regressions, Gaffney and Smyth](distributions.md#method-163) | +0.204% | 6/8 | 3,171,285 | 407 |
| 59 | 7 | [MS-GARCH](markov.md#method-007) | +0.203% | 5/8 | 11,512,935 | 134 |
| 60 | 2 | [BR-iHMM](markov.md#method-002) | +0.185% | 6/8 | 2,306,469 | 948 |
| 61 | 117 | [DBSTREAM](clustering.md#method-117) | +0.181% | 7/8 | 2,223,619 | 1,663 |
| 62 | 134 | [HASTREAM](clustering.md#method-134) | +0.179% | 6/8 | 2,291,091 | 2,929 |
| 63 | 91 | [DTW Barycenter Clustering](sequences.md#method-091) | +0.174% | 7/8 | 1,174,441 | 1,012 |
| 64 | 8 | [MS-SV](markov.md#method-008) | +0.169% | 4/8 | 1,456,138 | 904 |
| 65 | 116 | [DenStream](clustering.md#method-116) | +0.155% | 6/8 | 2,858,510 | 2,743 |
| 66 | 92 | [Global Alignment Kernel Clustering](sequences.md#method-092) | +0.145% | 3/8 | 867,085 | 1,174 |
| 67 | 130 | [FEAC-Stream](clustering.md#method-130) | +0.139% | 3/8 | 2,468,907 | 427 |
| 68 | 24 | [Switching Diffusion](markov.md#method-024) | +0.138% | 5/8 | 5,524,364 | 255 |
| 69 | 132 | [TNStream](clustering.md#method-132) | +0.133% | 5/8 | 1,620,477 | 4,737 |
| 70 | 121 | [EDMStream](clustering.md#method-121) | +0.125% | 3/8 | 2,712,264 | 3,380 |
| 71 | 61 | [Wasserstein k-Means](jumps.md#method-061) | +0.105% | 4/8 | 4,609,747 | 325 |
| 72 | 146 | [GHSORM](prototypes.md#method-146) | +0.102% | 5/8 | 3,708,885 | 370 |
| 73 | 15 | [FlowHMM](markov.md#method-015) | +0.096% | 4/8 | 5,790,337 | 292 |
| 74 | 161 | [Fuzzy Short Time Series](distributions.md#method-161) | +0.049% | 4/8 | 3,911,491 | 348 |
| 75 | 55 | [Sparse Jump Model](jumps.md#method-055) | +0.039% | 6/8 | 7,768,958 | 180 |
| 76 | 160 | [Matrix Profile Communities](distributions.md#method-160) | +0.035% | 5/8 | 491,475 | 5,907 |
| 77 | 89 | [K-Spectral Centroid](sequences.md#method-089) | +0.017% | 4/8 | 692,997 | 864 |
| 78 | 156 | [VaDE](distributions.md#method-156) | +0.001% | 6/8 | 2,394,663 | 575 |
| 79 | 241 | [Single State](baselines.md#method-241) · baseline | 0.000% | 0/8 | 326,918,271 | 23 |
| 80 | 88 | [k-Shape](sequences.md#method-088) | −0.003% | 3/8 | 1,351,721 | 1,077 |
| 81 | 152 | [DTCR](distributions.md#method-152) | −0.007% | 4/8 | 652,234 | 2,125 |
| 82 | 151 | [R-Clustering](distributions.md#method-151) | −0.012% | 3/8 | 2,718,787 | 438 |
| 83 | 242 | [Volatility Terciles](baselines.md#method-242) · baseline | −0.014% | 4/8 | 4,689,714 | 304 |
| 84 | 45 | [Reversible iHMM](thresholds.md#method-045) | −0.016% | 3/8 | 3,313,141 | 345 |
| 85 | 90 | [Unsupervised Shapelets](sequences.md#method-090) | −0.019% | 4/8 | 2,743,648 | 445 |
| 86 | 114 | [ClusTree](clustering.md#method-114) | −0.024% | 3/8 | 3,320,317 | 1,582 |
| 87 | 83 | [Sequential Subspace Clustering](sequences.md#method-083) | −0.025% | 2/8 | 3,618,420 | 360 |
| 88 | 167 | [Online Clustering of Processes](distributions.md#method-167) | −0.038% | 4/8 | 2,974,775 | 536 |
| 89 | 139 | [Dynamic Means](clustering.md#method-139) | −0.041% | 4/8 | 3,348,415 | 351 |
| 90 | 3 | [DS-HDP-HMM](markov.md#method-003) | −0.043% | 3/8 | 3,968,215 | 447 |
| 91 | 49 | [Bayesian Nonparametric Dynamical Clustering](thresholds.md#method-049) | −0.043% | 3/8 | 2,857,902 | 1,924 |
| 92 | 158 | [KASBA](distributions.md#method-158) | −0.054% | 2/8 | 332,530 | 3,615 |
| 93 | 58 | [Structural Volatility Regimes, Prakash et al.](jumps.md#method-058) | −0.075% | 4/8 | 11,406,033 | 152 |
| 94 | 166 | [Bayesian Hierarchical Time Series Clustering](distributions.md#method-166) | −0.080% | 3/8 | 610,423 | 2,551 |
| 95 | 72 | [OrbitMap](sequences.md#method-072) | −0.085% | 4/8 | 2,556,876 | 1,404 |
| 96 | 5 | [HDP-HSMM](markov.md#method-005) | −0.100% | 4/8 | 3,428,287 | 476 |
| 97 | 145 | [SOMTimeS](prototypes.md#method-145) | −0.134% | 2/8 | 2,619,226 | 444 |
| 98 | 1 | [Sticky HDP-HMM (iHMM)](markov.md#method-001) | −0.141% | 4/8 | 4,023,036 | 610 |
| 99 | 153 | [DTCC](distributions.md#method-153) | −0.141% | 3/8 | 552,673 | 2,378 |
| 100 | 27 | [GRSTU](markov.md#method-027) | −0.143% | 2/8 | 12,828,951 | 131 |
| 101 | 44 | [Block-Diagonal iHMM](thresholds.md#method-044) | −0.150% | 3/8 | 6,321,717 | 210 |
| 102 | 168 | [Catch22Clusterer](distributions.md#method-168) | −0.161% | 3/8 | 134,033 | 8,112 |
| 103 | 79 | [Hidalgo](sequences.md#method-079) | −0.164% | 2/8 | 1,892,007 | 942 |
| 104 | 84 | [Deep Temporal Clustering](sequences.md#method-084) | −0.205% | 2/8 | 1,005,546 | 1,230 |
| 105 | 98 | [Momentum and Risk States, Oliva and Tinjala](networks.md#method-098) | −0.217% | 5/8 | 9,504,402 | 256 |
| 106 | 12 | [HDP-HMM-LT](markov.md#method-012) | −0.226% | 2/8 | 2,887,349 | 579 |
| 107 | 86 | [T-DPSOM](sequences.md#method-086) | −0.273% | 2/8 | 777,024 | 1,575 |
| 108 | 43 | [Variable-Length HMM](thresholds.md#method-043) | −0.320% | 4/8 | 8,480,817 | 211 |
| 109 | 138 | [Dynamical CRP](clustering.md#method-138) | −0.336% | 4/8 | 1,808,688 | 278 |
| 110 | 14 | [HDP-SLDS](markov.md#method-014) | −0.344% | 0/8 | 4,077,162 | 509 |
| 111 | 142 | [Grow When Required](prototypes.md#method-142) | −0.382% | 5/8 | 3,334,727 | 351 |
| 112 | 31 | [SETAR](thresholds.md#method-031) | −0.393% | 1/8 | 9,476,763 | 200 |
| 113 | 141 | [Growing Neural Gas](prototypes.md#method-141) | −0.396% | 2/8 | 2,778,291 | 561 |
| 114 | 32 | [Hysteretic AR](thresholds.md#method-032) | −0.399% | 1/8 | 9,538,480 | 179 |
| 115 | 4 | [RS-HDP-HMM](markov.md#method-004) | −0.444% | 2/8 | 5,044,826 | 349 |
| 116 | 140 | [Recursive Bayesian Clustering, Schaeffer et al.](clustering.md#method-140) | −0.468% | 3/8 | 3,286,128 | 544 |
| 117 | 155 | [RDDC](distributions.md#method-155) | −0.469% | 3/8 | 396,973 | 3,063 |
| 118 | 73 | [RegimeCast](sequences.md#method-073) | −0.506% | 1/8 | 2,333,345 | 1,788 |
| 119 | 147 | [Neural Gas](prototypes.md#method-147) | −0.673% | 2/8 | 4,689,468 | 311 |
| 120 | 150 | [SECLEDS](prototypes.md#method-150) | −0.719% | 2/8 | 5,468,993 | 277 |
| 121 | 10 | [Financial HHMM](markov.md#method-010) | −0.785% | 2/8 | 17,369,571 | 108 |
| 122 | 51 | [CSSR](thresholds.md#method-051) | −0.913% | 1/8 | 11,473,789 | 2,065 |
| 123 | 148 | [Gaussian ART](prototypes.md#method-148) | −0.916% | 3/8 | 2,458,469 | 482 |
| 124 | 52 | [Bayesian Structural Inference](thresholds.md#method-052) | −1.082% | 1/8 | 5,584,323 | 312 |
| 125 | 95 | [Wasserstein Segmentation, Gentile et al.](networks.md#method-095) | −1.089% | 1/8 | 2,610,104 | 519 |
| 126 | 85 | [SOM-VAE](sequences.md#method-085) | −1.335% | 4/8 | 981,544 | 1,165 |
| 127 | 128 | [AutoCloud](clustering.md#method-128) | −2.139% | 1/8 | 6,826,970 | 230 |
| 128 | 78 | [CLaP](sequences.md#method-078) | −3.549% | 0/8 | 1,648,217 | 3,546 |

[Back to the guide](#the-algorithm-field-guide)

## Track 2

### Single-series changes

Each alarm starts a new segment. We score forecasts within that segment. There are no independent change labels to compute market F1.

| Rank | ID | Method | Score | ETF | Obs/s | P99 (ns) |
|--:|--:|:--|--:|--:|--:|--:|
| 1 | 237 | [KCP](segmentation.md#method-237) | +0.626% | 6/8 | 351,947 | 13,222 |
| 2 | 208 | [BNDM](segmentation.md#method-208) | +0.617% | 7/8 | 4,237,950 | 1,875 |
| 3 | 223 | [E-Divisive](segmentation.md#method-223) | +0.564% | 5/8 | 1,075,171 | 4,958 |
| 4 | 192 | [HDDDM](detection.md#method-192) | +0.533% | 6/8 | 36,366,174 | 173 |
| 5 | 193 | [ClaSS](detection.md#method-193) | +0.512% | 6/8 | 380,246 | 12,101 |
| 6 | 170 | [Signature MMD by Issa and Horvath](detection.md#method-170) | +0.482% | 5/8 | 6,659,597 | 1,189 |
| 7 | 194 | [FLOSS](detection.md#method-194) | +0.479% | 5/8 | 1,191,994 | 4,305 |
| 8 | 213 | [NN-DVI](segmentation.md#method-213) | +0.471% | 7/8 | 846,265 | 10,078 |
| 9 | 214 | [OCDD](segmentation.md#method-214) | +0.467% | 5/8 | 671,046 | 13,897 |
| 10 | 182 | [NEWMA](detection.md#method-182) | +0.423% | 5/8 | 6,540,142 | 348 |
| 11 | 220 | [PELT](segmentation.md#method-220) | +0.416% | 3/8 | 577,591 | 5,057 |
| 12 | 239 | [iCID](segmentation.md#method-239) | +0.398% | 6/8 | 809,828 | 5,613 |
| 13 | 227 | [TIRE](segmentation.md#method-227) | +0.392% | 5/8 | 978,785 | 1,739 |
| 14 | 177 | [KSWIN](detection.md#method-177) | +0.377% | 5/8 | 2,578,790 | 1,073 |
| 15 | 203 | [PL-CUSUM](detection.md#method-203) | +0.374% | 5/8 | 1,900,429 | 949 |
| 16 | 232 | [NOT](segmentation.md#method-232) | +0.351% | 3/8 | 924,712 | 4,992 |
| 17 | 222 | [Window](segmentation.md#method-222) | +0.335% | 7/8 | 33,685,381 | 57 |
| 18 | 210 | [D3](segmentation.md#method-210) | +0.328% | 6/8 | 12,283,171 | 577 |
| 19 | 224 | [GGS](segmentation.md#method-224) | +0.311% | 5/8 | 4,119,203 | 1,496 |
| 20 | 187 | [Sequential k-NN](detection.md#method-187) | +0.308% | 6/8 | 431,985 | 11,917 |
| 21 | 188 | [NOUGAT](detection.md#method-188) | +0.303% | 6/8 | 8,403,281 | 179 |
| 22 | 228 | [TS-CP²](segmentation.md#method-228) | +0.303% | 5/8 | 1,507,125 | 752 |
| 23 | 185 | [Scan B](detection.md#method-185) | +0.300% | 5/8 | 2,765,218 | 2,316 |
| 24 | 189 | [Incremental LSDD](detection.md#method-189) | +0.299% | 5/8 | 3,925,639 | 321 |
| 25 | 229 | [ESPRESSO](segmentation.md#method-229) | +0.299% | 5/8 | 474,692 | 8,374 |
| 26 | 183 | [MMDEW](detection.md#method-183) | +0.280% | 5/8 | 6,281,906 | 324 |
| 27 | 235 | [Changeforest](segmentation.md#method-235) | +0.277% | 4/8 | 40,506 | 203,027 |
| 28 | 186 | [Online Kernel CUSUM](detection.md#method-186) | +0.272% | 3/8 | 98,733 | 38,118 |
| 29 | 216 | [UCDD](segmentation.md#method-216) | +0.264% | 6/8 | 1,204,157 | 7,450 |
| 30 | 184 | [Online RFF-MMD](detection.md#method-184) | +0.262% | 6/8 | 4,392,015 | 476 |
| 31 | 169 | [BOCPD](detection.md#method-169) | +0.252% | 4/8 | 948,401 | 3,058 |
| 32 | 195 | [SCUSUM](detection.md#method-195) | +0.249% | 5/8 | 51,151,713 | 67 |
| 33 | 190 | [DAWIDD](detection.md#method-190) | +0.249% | 5/8 | 1,655,808 | 2,154 |
| 34 | 171 | [Shewhart](detection.md#method-171) | +0.238% | 5/8 | 67,659,439 | 55 |
| 35 | 204 | [Predictive Rank Martingale](detection.md#method-204) | +0.226% | 4/8 | 6,029,410 | 364 |
| 36 | 202 | [NN-CUSUM](detection.md#method-202) | +0.175% | 4/8 | 534,815 | 17,094 |
| 37 | 226 | [ClaSP](segmentation.md#method-226) | +0.169% | 5/8 | 289,603 | 14,289 |
| 38 | 234 | [Fused Lasso](segmentation.md#method-234) | +0.134% | 4/8 | 367,947 | 12,123 |
| 39 | 206 | [ChangeFinder](segmentation.md#method-206) | +0.121% | 3/8 | 24,628,021 | 104 |
| 40 | 233 | [SMUCE](segmentation.md#method-233) | +0.104% | 5/8 | 560,116 | 5,231 |
| 41 | 201 | [Contrastive detector by Goldman et al.](detection.md#method-201) | +0.103% | 5/8 | 126,765 | 31,521 |
| 42 | 231 | [NPID](segmentation.md#method-231) | +0.070% | 4/8 | 209,350 | 21,259 |
| 43 | 198 | [Backward Confidence Sequences](detection.md#method-198) | +0.065% | 4/8 | 1,132,526 | 1,566 |
| 44 | 199 | [Mixture e-detector](detection.md#method-199) | +0.062% | 4/8 | 17,913,108 | 112 |
| 45 | 172 | [CUSUM](detection.md#method-172) | +0.060% | 3/8 | 66,620,136 | 50 |
| 46 | 173 | [EWMA](detection.md#method-173) | +0.050% | 3/8 | 64,779,450 | 46 |
| 47 | 219 | [BinSeg](segmentation.md#method-219) | +0.049% | 2/8 | 15,402,461 | 216 |
| 48 | 200 | [Inductive Conformal Martingales](detection.md#method-200) | +0.043% | 3/8 | 12,507,476 | 187 |
| 49 | 221 | [BottomUp](segmentation.md#method-221) | +0.031% | 3/8 | 1,032,558 | 3,215 |
| 50 | 176 | [ADWIN](detection.md#method-176) | 0.000% | 0/8 | 1,215,360 | 918 |
| 51 | 238 | [CPOP](segmentation.md#method-238) | −0.002% | 5/8 | 4,106,992 | 725 |
| 52 | 212 | [IBDD](segmentation.md#method-212) | −0.052% | 3/8 | 5,042,603 | 1,534 |
| 53 | 178 | [FOCuS](detection.md#method-178) | −0.060% | 4/8 | 11,576,298 | 157 |
| 54 | 174 | [Shiryaev-Roberts](detection.md#method-174) | −0.065% | 4/8 | 35,145,454 | 80 |
| 55 | 230 | [WBS](segmentation.md#method-230) | −0.096% | 2/8 | 2,099,173 | 1,297 |
| 56 | 175 | [FMA](detection.md#method-175) | −0.159% | 4/8 | 67,787,833 | 44 |
| 57 | 215 | [SPLL](segmentation.md#method-215) | −0.240% | 1/8 | 1,929,356 | 4,508 |

[Back to the guide](#the-algorithm-field-guide)

## Track 3

### Synchronized regimes

Each forecast draws on earlier episodes of the current regime. The ranking includes three baselines.

| Rank | ID | Method | Score | ETF | Obs/s | P99 (ns) |
|--:|--:|:--|--:|--:|--:|--:|
| 1 | 243 | [Gaussian HMM](baselines.md#method-243) · baseline | +1.100% | 7/8 | 16,368,137 | 129 |
| 2 | 69 | [Probabilistic Classification of Periods in Large Panels](jumps.md#method-069) | +0.961% | 6/8 | 3,505,179 | 326 |
| 3 | 65 | [Hierarchical Clustering of Realized Covariances](jumps.md#method-065) | +0.834% | 8/8 | 4,932,831 | 267 |
| 4 | 36 | [NHHM with External Predictors](thresholds.md#method-036) | +0.608% | 6/8 | 6,900,923 | 266 |
| 5 | 59 | [Intraday Signatures, Hendricks et al.](jumps.md#method-059) | +0.559% | 8/8 | 4,316,233 | 287 |
| 6 | 29 | [FlowMSM](markov.md#method-029) | +0.469% | 6/8 | 1,001,570 | 1,244 |
| 7 | 40 | [Coupled HMM](thresholds.md#method-040) | +0.467% | 6/8 | 1,791,019 | 740 |
| 8 | 22 | [GRASS](markov.md#method-022) | +0.431% | 6/8 | 1,749,412 | 521 |
| 9 | 68 | [ICC, Procacci and Aste](jumps.md#method-068) | +0.380% | 5/8 | 2,815,985 | 567 |
| 10 | 64 | [VLSTAR for Realized Covariances](jumps.md#method-064) | +0.377% | 5/8 | 4,496,469 | 274 |
| 11 | 62 | [Sliced Wasserstein k-Means](jumps.md#method-062) | +0.314% | 5/8 | 576,143 | 2,349 |
| 12 | 23 | [HSRDM](markov.md#method-023) | +0.271% | 4/8 | 614,402 | 1,855 |
| 13 | 41 | [Hidden Markov Nonlinear ICA](thresholds.md#method-041) | +0.209% | 6/8 | 3,908,865 | 354 |
| 14 | 16 | [HDP-Flow](markov.md#method-016) | +0.196% | 6/8 | 609,425 | 2,418 |
| 15 | 103 | [Temporal Graphs, Masuda and Holme](networks.md#method-103) | +0.172% | 5/8 | 10,221,684 | 128 |
| 16 | 110 | [AAHC](networks.md#method-110) | +0.149% | 4/8 | 21,214,839 | 75 |
| 17 | 100 | [G-PCCA](networks.md#method-100) | +0.144% | 4/8 | 47,821,969 | 74 |
| 18 | 109 | [Microstates, Pascual-Marqui et al.](networks.md#method-109) | +0.137% | 4/8 | 37,119,432 | 77 |
| 19 | 101 | [BACE](networks.md#method-101) | +0.135% | 4/8 | 46,188,693 | 61 |
| 20 | 66 | [Correlation States, Münnix et al.](jumps.md#method-066) | +0.128% | 5/8 | 4,586,976 | 271 |
| 21 | 17 | [Nonhomogeneous MS-GAMLSS](markov.md#method-017) | +0.094% | 5/8 | 5,132,392 | 287 |
| 22 | 104 | [Graphs and Random Walks, Blašković et al.](networks.md#method-104) | +0.086% | 4/8 | 7,213,494 | 167 |
| 23 | 102 | [VAMPnets](networks.md#method-102) | +0.060% | 5/8 | 16,375,696 | 110 |
| 24 | 60 | [Asynchronous Market Configurations, Hendricks et al.](jumps.md#method-060) | +0.057% | 4/8 | 700,848 | 1,540 |
| 25 | 70 | [Efficient Frontier Coefficient States](jumps.md#method-070) | +0.055% | 3/8 | 2,842,175 | 422 |
| 26 | 67 | [Residual Correlations, Heckens et al.](jumps.md#method-067) | +0.035% | 4/8 | 2,010,365 | 588 |
| 27 | 99 | [FEM-BV-VAR](networks.md#method-099) | +0.024% | 4/8 | 29,980,598 | 83 |
| 28 | 241 | [Single State](baselines.md#method-241) · baseline | 0.000% | 0/8 | 285,980,026 | 22 |
| 29 | 107 | [LEiDA](networks.md#method-107) | −0.014% | 3/8 | 7,738,268 | 177 |
| 30 | 81 | [E2USD](sequences.md#method-081) | −0.035% | 2/8 | 667,127 | 2,061 |
| 31 | 26 | [RHINE](markov.md#method-026) | −0.039% | 4/8 | 4,054,160 | 340 |
| 32 | 242 | [Volatility Terciles](baselines.md#method-242) · baseline | −0.060% | 3/8 | 4,695,440 | 307 |
| 33 | 154 | [CRLI](distributions.md#method-154) | −0.061% | 2/8 | 616,625 | 2,348 |
| 34 | 82 | [StreamStory](sequences.md#method-082) | −0.091% | 4/8 | 1,803,864 | 7,186 |
| 35 | 39 | [Markov-Switching Factor Model](thresholds.md#method-039) | −0.134% | 4/8 | 7,952,107 | 216 |
| 36 | 38 | [MS R-Vine](thresholds.md#method-038) | −0.153% | 3/8 | 7,427,794 | 239 |
| 37 | 37 | [Regime-Switching Dynamic Correlation](thresholds.md#method-037) | −0.160% | 3/8 | 8,366,095 | 180 |
| 38 | 108 | [Dynamic Connectivity, Allen et al.](networks.md#method-108) | −0.186% | 2/8 | 16,656,087 | 142 |
| 39 | 80 | [Time2State](sequences.md#method-080) | −0.347% | 2/8 | 818,857 | 1,638 |
| 40 | 164 | [Multivariate Clustering by Dynamics](distributions.md#method-164) | −0.358% | 4/8 | 1,186,594 | 1,222 |
| 41 | 106 | [Attributed Graphs, Zhao and Yu](networks.md#method-106) | −0.485% | 4/8 | 10,349,976 | 137 |
| 42 | 105 | [Modal Networks, Kirkley et al.](networks.md#method-105) | −0.705% | 1/8 | 9,708,680 | 81 |
| 43 | 13 | [BP-AR-HMM](markov.md#method-013) | −0.888% | 3/8 | 5,948,367 | 277 |
| 44 | 30 | [Time-Adaptive Gaussian Model](markov.md#method-030) | −0.979% | 1/8 | 6,717,179 | 219 |
| 45 | 96 | [Multidimensional HFS](networks.md#method-096) | −1.005% | 2/8 | 10,185,172 | 159 |

[Back to the guide](#the-algorithm-field-guide)

## Track 4

### Synchronized changes

Each alarm starts a new segment. We score forecasts within that segment. There are no independent change labels to compute market F1.

| Rank | ID | Method | Score | ETF | Obs/s | P99 (ns) |
|--:|--:|:--|--:|--:|--:|--:|
| 1 | 197 | [Spectral detector by Bao et al.](detection.md#method-197) | +0.867% | 6/8 | 2,866,044 | 703 |
| 2 | 205 | [MOUSSE with sequential detection](detection.md#method-205) | +0.839% | 6/8 | 3,432,556 | 1,162 |
| 3 | 181 | [QT-EWMA](detection.md#method-181) | +0.671% | 7/8 | 16,737,470 | 102 |
| 4 | 218 | [SWCPD](segmentation.md#method-218) | +0.642% | 5/8 | 2,756,079 | 2,919 |
| 5 | 179 | [OCD](detection.md#method-179) | +0.538% | 6/8 | 6,511,576 | 239 |
| 6 | 240 | [tGLAD](segmentation.md#method-240) | +0.490% | 6/8 | 4,366,416 | 1,681 |
| 7 | 191 | [PCA-CD](detection.md#method-191) | +0.401% | 6/8 | 10,474,783 | 703 |
| 8 | 211 | [EDFS](segmentation.md#method-211) | +0.377% | 5/8 | 1,389,585 | 7,366 |
| 9 | 217 | [WATCH](segmentation.md#method-217) | +0.368% | 3/8 | 220,918 | 27,562 |
| 10 | 180 | [Gösmann, Stoehr, Heiny and Dette](detection.md#method-180) | +0.200% | 3/8 | 1,532,821 | 745 |
| 11 | 209 | [CSDDM](segmentation.md#method-209) | −0.007% | 4/8 | 1,340,019 | 6,284 |
| 12 | 236 | [Inspect](segmentation.md#method-236) | −0.020% | 5/8 | 4,412,445 | 716 |
| 13 | 225 | [IGTS](segmentation.md#method-225) | −0.047% | 5/8 | 869,232 | 2,326 |
| 14 | 196 | [Subspace-CUSUM](detection.md#method-196) | −0.100% | 3/8 | 4,446,785 | 298 |
| 15 | 207 | [kdqTree](segmentation.md#method-207) | −0.105% | 4/8 | 2,681,100 | 3,371 |

[Back to the guide](#the-algorithm-field-guide)

## Track 5

### Event-time regimes

Each forecast draws on earlier episodes of the current regime. The ranking includes three baselines.

| Rank | ID | Method | Score | ETF | Obs/s | P99 (ns) |
|--:|--:|:--|--:|--:|--:|--:|
| 1 | 28 | [Markov-Modulated Hawkes Process](markov.md#method-028) | +0.467% | 7/8 | 8,594,941 | 154 |
| 2 | 242 | [Volatility Terciles](baselines.md#method-242) · baseline | +0.250% | 6/8 | 6,041,671 | 238 |
| 3 | 243 | [Gaussian HMM](baselines.md#method-243) · baseline | +0.153% | 8/8 | 17,300,381 | 87 |
| 4 | 241 | [Single State](baselines.md#method-241) · baseline | 0.000% | 0/8 | 332,346,081 | 23 |

[Back to the guide](#the-algorithm-field-guide)
