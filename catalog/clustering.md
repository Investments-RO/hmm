# Incremental clustering

[Study](../README.md) · [All rankings](README.md) · [Market replays](../MARKETS.md) · [Methodology](../study/README.md)

A new window can update a familiar group or start a new one. The methods differ in how they measure distance and discount older observations.

The score measures how much the method reduced forecast error (CRPS) relative to pooled history. The count out of eight shows how many instruments improved. Speed covers the full input history. Each profile describes our adaptation. The linked paper identifies the original idea.

[BIRCH](#method-111) · [BICO](#method-112) · [CluStream](#method-113) · [ClusTree](#method-114) · [StreamKM++](#method-115) · [DenStream](#method-116) · [DBSTREAM](#method-117) · [D-Stream](#method-118) · [CEDAS](#method-119) · [MuDi-Stream](#method-120) · [EDMStream](#method-121) · [E-Stream](#method-122) · [SOStream](#method-123) · [FlockStream](#method-124) · [MCMSTStream](#method-125) · [SWClustering](#method-126) · [VDStream](#method-127) · [AutoCloud](#method-128) · [BOCEDS](#method-129) · [FEAC-Stream](#method-130) · [CFCP](#method-131) · [TNStream](#method-132) · [evoStream](#method-133) · [HASTREAM](#method-134) · [HDDStream](#method-135) · [Online Frame-Based Clustering](#method-136) · [ECM](#method-137) · [Dynamical CRP](#method-138) · [Dynamic Means](#method-139) · [Recursive Bayesian Clustering, Schaeffer et al.](#method-140)

## Method 111

### BIRCH

A two-level tree organizes return windows by their centers, counts and dispersion, then combines nearby summaries into larger groups. A new burst of volatility can match a profile already well represented in the history.

**Implementation** · This version uses a two-level clustering feature (CF) tree followed by weighted reclustering.

**Limitation** · The tree holds at most 16 leaves and produces up to four final centers.

Single-series regimes · **14 of 128** · **+0.659%** · 7/8 positive · 1,895,932 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | +1.428% | +3.541% | +2.039% | +2.693% | +3.940% | +2.862% | +3.056% |

[Research paper](<https://book.moa.cms.waikato.ac.nz/chapter_9.html/>) · [Source code](../study/clusters.hpp) · [ETF ranking](README.md#track-1)

## Method 112

### BICO

The method compresses windows into weighted groups and gradually relaxes the error budget for merging nearby groups when memory fills up. A common, well-defined episode can remain distinct from a scattering of small deviations.

**Implementation** · This adaptation combines discrete radius levels with recompression based on the increase in squared error.

**Limitation** · The radius schedule and compression rule are heuristic and carry no theoretical coreset guarantee.

Single-series regimes · **8 of 128** · **+0.743%** · 6/8 positive · 4,349,502 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | +1.709% | +3.714% | +1.971% | +2.485% | +2.764% | +3.123% | +3.776% |

[Research paper](<https://book.moa.cms.waikato.ac.nz/chapter_9.html/>) · [Source code](../study/clusters.hpp) · [ETF ranking](README.md#track-1)

## Method 113

### CluStream

The model keeps six snapshots at different time scales and combines them with current groups, using observation ages to decide which summaries to replace. Traces of a pattern in older snapshots can help identify its return after a long absence.

**Implementation** · This adaptation tracks time moments and pools six weighted snapshots directly, without differencing them.

**Limitation** · An observation can contribute to the current summary and several historical snapshots.

Single-series regimes · **41 of 128** · **+0.380%** · 6/8 positive · 1,552,843 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | +1.983% | +3.226% | −0.167% | +1.169% | +1.988% | +2.563% | +1.579% |

[Research paper](<https://book.moa.cms.waikato.ac.nz/chapter_9.html/>) · [Source code](../study/clusters.hpp) · [ETF ranking](README.md#track-1)

## Method 114

### ClusTree

Each window follows the closest branch in a two-level tree, and the influence of older observations fades periodically in both branches and leaves. A recent regime can become representative even if a different pattern dominated the early history.

**Implementation** · This reduced implementation uses a two-level index of clustering features with time decay and uninterrupted insertions.

**Limitation** · Tree depth stays fixed, and each insertion finishes before the next point arrives.

Single-series regimes · **86 of 128** · **−0.024%** · 3/8 positive · 3,320,317 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | +0.141% | −0.044% | −0.305% | −0.137% | +0.761% | +2.587% | +2.282% |

[Research paper](<https://moa.cms.waikato.ac.nz/details/stream-clustering/>) · [Source code](../study/clusters.hpp) · [ETF ranking](README.md#track-1)

## Method 115

### StreamKM++

The algorithm combines summaries in pairs and favors examples that occur often or lie far from the centers already selected. Both routine moves and unusual episodes can contribute to the resulting market profiles.

**Implementation** · A binary hierarchy merges summaries of 16 centers using weighted sampling proportional to squared distance (D²).

**Limitation** · The final centers update only when each batch of 16 windows closes.

Single-series regimes · **16 of 128** · **+0.636%** · 7/8 positive · 728,009 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | +2.281% | +3.469% | +1.800% | +2.510% | +2.900% | +2.997% | +2.998% |

[Research paper](<https://book.moa.cms.waikato.ac.nz/chapter_9.html/>) · [Source code](../study/clusters.hpp) · [ETF ranking](README.md#track-1)

## Method 116

### DenStream

The model tracks how closely similar observations gather, periodically connects dense regions and removes weak groups that have gone quiet. An isolated extreme move can receive a different label from a sustained run of wide fluctuations.

**Implementation** · The implementation uses a radius test for absorption, tracks potential microclusters and rebuilds a density graph periodically.

**Limitation** · Sparse points may inherit the nearest dense group’s label, and the graph updates every eight steps.

Single-series regimes · **65 of 128** · **+0.155%** · 6/8 positive · 2,858,510 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | −0.425% | +0.282% | +0.044% | −0.041% | −0.091% | +0.528% | −0.456% |

[Research paper](<https://moa.cms.waikato.ac.nz/details/stream-clustering/>) · [Source code](../study/clusters.hpp) · [ETF ranking](README.md#track-1)

## Method 117

### DBSTREAM

A window can fall inside several neighborhoods, so the algorithm counts shared observations and connects groups that overlap often enough in recent history. A gradual shift from low to moderate volatility can appear as one continuous region.

**Implementation** · Shared density weights record overlapping microclusters, which the algorithm periodically joins into larger groups.

**Limitation** · The center update rule and overlap threshold are fixed, and the graph holds at most 16 nodes.

Single-series regimes · **61 of 128** · **+0.181%** · 7/8 positive · 2,223,619 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | −0.275% | +0.200% | −0.128% | −0.271% | −0.760% | +0.225% | +0.001% |

[Research paper](<https://cran.r-project.org/web/packages/stream/vignettes/DBSTREAM.html>) · [Source code](../study/clusters.hpp) · [ETF ranking](README.md#track-1)

## Method 118

### D-Stream

A grid sorts windows by average return, volatility, dependence between successive returns and the size of extreme moves, then connects neighboring cells with enough recent observations. The resulting regimes can have irregular shapes and include episodes of varying intensity.

**Implementation** · A four-dimensional grid tracks decaying densities and links cells that share a face.

**Limitation** · Grid resolution stays fixed, with at most 16 active cells.

Single-series regimes · **48 of 128** · **+0.307%** · 4/8 positive · 1,719,729 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | −0.757% | +0.199% | −0.217% | +0.189% | +2.606% | +1.208% | +1.587% |

[Research paper](<https://www.cse.wustl.edu/~yixin.chen/public/sigproc-sp.pdf>) · [Source code](../study/clusters.hpp) · [ETF ranking](README.md#track-1)

## Method 119

### CEDAS

The algorithm distinguishes a group’s core from its outer band, moving the center only for observations near the edge and removing inactive groups. A persistent drift along the edge of a regime can gradually shift its reference profile.

**Implementation** · The implementation tracks core and shell membership, expires inactive microclusters and updates their links every eight steps.

**Limitation** · The check for 180 observations of inactivity runs once every eight steps.

Single-series regimes · **53 of 128** · **+0.251%** · 6/8 positive · 3,166,632 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | −0.466% | +0.015% | −0.160% | −0.502% | −0.362% | +0.000% | −0.259% |

[Research paper](<https://www.sciencedirect.com/science/article/pii/S0020025516319247>) · [Source code](../study/clusters.hpp) · [ETF ranking](README.md#track-1)

## Method 120

### MuDi-Stream

A grid fixes where each group starts, while the range of observations it accepts changes with its local dispersion. Quiet periods concentrated in a narrow region can remain distinct from volatile episodes that occupy a wider area.

**Implementation** · This adaptation retains the original grid cell and recalculates each radius from local dispersion after an update.

**Limitation** · The grid stays fixed, and the radius ranges from 0.2 to 0.6.

Single-series regimes · **42 of 128** · **+0.375%** · 8/8 positive · 1,981,376 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | −0.206% | −0.384% | −0.451% | +0.172% | −0.542% | +0.485% | +0.299% |

[Research paper](<https://www.sciencedirect.com/science/article/pii/S1084804514002665>) · [Source code](../study/clusters.hpp) · [ETF ranking](README.md#track-1)

## Method 121

### EDMStream

Each sufficiently dense group looks for a denser neighbor nearby, and the algorithm rebuilds the links as the influence of past observations fades. The resulting chains can reveal which variations in volatility belong to a dominant pattern and where another pattern begins.

**Implementation** · The model uses decaying density estimates and a graph of links to the nearest denser microcluster.

**Limitation** · The search for a denser neighbor scans active microclusters at scheduled intervals.

Single-series regimes · **70 of 128** · **+0.125%** · 3/8 positive · 2,712,264 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | −0.212% | +0.242% | +0.362% | +0.292% | +1.584% | +1.297% | +2.087% |

[Research paper](<https://arxiv.org/abs/1710.00867>) · [Source code](../study/clusters.hpp) · [ETF ranking](README.md#track-1)

## Method 122

### E-Stream

The algorithm tracks each feature in seven ranges and looks for gaps between concentrations of values, allowing groups to split or merge. An apparently uniform period can divide into two regimes when returns begin to collect around distinct levels.

**Implementation** · This adaptation splits at histogram valleys, apportions the other features proportionally and merges nearby groups.

**Limitation** · Separate seven-bin histograms omit dependencies across features, so the split on the other three axes is approximate.

Single-series regimes · **15 of 128** · **+0.654%** · 7/8 positive · 5,913,851 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | +1.888% | +1.712% | +0.723% | +2.400% | +2.407% | +0.514% | +3.649% |

[Research paper](<https://link.springer.com/article/10.1186/s41044-016-0011-3>) · [Source code](../study/clusters.hpp) · [ETF ranking](README.md#track-1)

## Method 123

### SOStream

The distance to the third-nearest neighbor sets each group’s reach, while nearby centers move closer and nearly identical groups merge. In crowded regions of the historical data, small differences between market patterns can remain visible.

**Implementation** · Third-neighbor radii guide lateral updates to neighboring microclusters and subsequent mergers.

**Limitation** · The model uses an initial radius until three neighbors exist, then limits the radius to 0.2–0.75.

Single-series regimes · **19 of 128** · **+0.611%** · 6/8 positive · 3,379,793 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | −0.352% | +0.218% | −0.133% | +0.863% | +4.217% | +1.024% | +3.714% |

[Research paper](<https://michael.hahsler.net/research/paper/SOStream_2012.pdf>) · [Source code](../study/clusters.hpp) · [ETF ranking](README.md#track-1)

## Method 124

### FlockStream

Group centers respond to new observations and nearby groups through a combination of attraction, alignment and repulsion at very short distances. Two market patterns can remain distinct despite their current proximity if they are moving in different directions.

**Implementation** · This reduced model applies cohesion, alignment and separation rules to the movement of microclusters.

**Limitation** · Only the microcluster that receives the observation updates its velocity at that step.

Single-series regimes · **55 of 128** · **+0.241%** · 7/8 positive · 2,305,882 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | −0.209% | +0.066% | −0.096% | −0.047% | −0.050% | +0.662% | −0.196% |

[Research paper](<https://staff.icar.cnr.it/pizzuti/pubblicazioni/ictai09.pdf>) · [Source code](../study/clusters.hpp) · [ETF ranking](README.md#track-1)

## Method 125

### MCMSTStream

The method connects dense groups with a tree of minimum total length and keeps only links shorter than a fixed threshold. A wide gap between two well-populated regions can separate episodes with different risk profiles.

**Implementation** · The implementation builds a minimum spanning tree over dense microclusters using an exhaustive neighbor search.

**Limitation** · The search covers at most 16 microclusters, and the distance cutoff is 0.54.

Single-series regimes · **37 of 128** · **+0.416%** · 6/8 positive · 2,641,978 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | −0.328% | +0.014% | −0.055% | −0.004% | +0.972% | +0.717% | −0.454% |

[Research paper](<https://link.springer.com/article/10.1007/s00521-024-09443-1>) · [Source code](../study/clusters.hpp) · [ETF ranking](README.md#track-1)

## Method 126

### SWClustering

The model compresses observations into progressively larger blocks and tracks roughly the last 192 steps, keeping the whole block that crosses the boundary. A pattern that was common long ago can lose influence as it drops out of recent history.

**Implementation** · Exponential histograms store clustering features over a rolling horizon of 192 observations.

**Limitation** · The oldest retained block may contain observations that predate the nominal window.

Single-series regimes · **47 of 128** · **+0.323%** · 6/8 positive · 3,356,453 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | −0.248% | +1.474% | +1.189% | +1.810% | −0.035% | +1.861% | +0.711% |

[Research paper](<https://research.ibm.com/publications/tracking-clusters-in-evolving-data-streams-over-sliding-windows>) · [Source code](../study/clusters.hpp) · [ETF ranking](README.md#track-1)

## Method 127

### VDStream

The algorithm sets each group’s reach using its internal spread and the distance to its second-nearest neighbor. A move that is routine in a scattered region can look unusual in a period of tightly clustered returns.

**Implementation** · This adaptation combines local distance and within-group dispersion to set the density threshold.

**Limitation** · Local distance updates when the graph is rebuilt, and the radius stays between 0.22 and 0.75.

Single-series regimes · **32 of 128** · **+0.464%** · 6/8 positive · 2,420,168 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | −0.077% | +0.769% | −0.081% | +0.363% | +0.736% | +0.809% | +4.252% |

[Research paper](<https://journals.sagepub.com/doi/10.1177/1748301816670163>) · [Source code](../study/clusters.hpp) · [ETF ranking](README.md#track-1)

## Method 128

### AutoCloud

The model measures how typical a window is for each existing group and adjusts the weight of shared observations when overlapping groups merge. A move on the boundary between quiet and active markets can contribute to the description of both regimes.

**Implementation** · The implementation uses normalized eccentricity and corrects cluster mass for estimated overlap.

**Limitation** · The correction approximates shared mass from weights without reconstructing the individual observations.

Single-series regimes · **127 of 128** · **−2.139%** · 1/8 positive · 6,826,970 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | +0.539% | +0.213% | −0.233% | −0.679% | −1.798% | −0.947% | −0.593% |

[Research paper](<https://www.sciencedirect.com/science/article/abs/pii/S0020025519311363>) · [Source code](../study/clusters.hpp) · [ETF ranking](README.md#track-1)

## Method 129

### BOCEDS

The model stores up to 16 inactive groups and can restore an earlier label when a new observation resembles an archived profile. A familiar configuration can reappear under its original identity after a long absence.

**Implementation** · This adaptation uses a bounded archive of inactive microclusters and reactivates them by distance.

**Limitation** · The first archived candidate within the distance threshold is selected from at most 16 entries.

Single-series regimes · **33 of 128** · **+0.456%** · 7/8 positive · 2,657,507 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | −0.321% | +0.047% | −0.110% | −0.241% | +1.227% | −0.093% | −0.508% |

[Research paper](<https://www.sciencedirect.com/science/article/pii/S0020025519302191>) · [Source code](../study/clusters.hpp) · [ETF ranking](README.md#track-1)

## Method 130

### FEAC-Stream

When distances from the centers rise persistently, the model compares alternative groupings and can change the number of groups according to how clearly they separate. A period of increasingly varied market moves may call for several distinct profiles.

**Implementation** · A Page–Hinkley detector triggers evolutionary selection using an approximate silhouette score over microclusters.

**Limitation** · The score uses the centers and dispersions of summaries, with a maximum of four final centers.

Single-series regimes · **67 of 128** · **+0.139%** · 3/8 positive · 2,468,907 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | −0.387% | +0.184% | +0.746% | +0.857% | +5.544% | −2.239% | +1.556% |

[Research paper](<https://repositorio.inesctec.pt/items/a0d5c287-1c24-4ce2-91a4-3d1621ae6207>) · [Source code](../study/clusters.hpp) · [ETF ranking](README.md#track-1)

## Method 131

### CFCP

The model applies a 99% statistical threshold to four features assumed to have equal variance and caps the distance at which a group accepts new observations. An unusual window can start a new regime, but the threshold does not guarantee a 1% error rate.

**Implementation** · This CFCP-inspired rule uses the 99th percentile of a four-dimensional chi-squared distribution, a variance floor of 0.01 and a radius cap of 0.85.

**Limitation** · The equal-variance assumption and bounds on dispersion prevent a guarantee of constant error probability.

Single-series regimes · **11 of 128** · **+0.704%** · 7/8 positive · 2,640,859 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | −0.636% | +0.274% | +0.073% | +0.468% | +1.854% | +1.299% | +2.391% |

[Research paper](<https://www.sciencedirect.com/science/article/pii/S0020025522011069>) · [Source code](../study/clusters.hpp) · [ETF ranking](README.md#track-1)

## Method 132

### TNStream

Two groups connect when each is among the other’s closest neighbors and they share at least two additional neighbors. A volatile episode can belong to a broader family when several intermediate patterns link it to that family.

**Implementation** · This reduced implementation uses mutual nearest neighbors and the number of neighbors shared by microclusters.

**Limitation** · Distances are measured between microclusters, including all ties at the third-nearest distance.

Single-series regimes · **69 of 128** · **+0.133%** · 5/8 positive · 1,620,477 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | +0.609% | +0.184% | −0.069% | +0.589% | +2.234% | +1.663% | +2.209% |

[Research paper](<https://www.sciencedirect.com/science/article/pii/S0957417426007530>) · [Source code](../study/clusters.hpp) · [ETF ranking](README.md#track-1)

## Method 133

### evoStream

Every eight observations, the algorithm compares five ways to group the smaller clusters, combines promising centers and retains changes that reduce total squared distance. Reference profiles can adapt gradually as the distribution of market moves changes.

**Implementation** · The implementation runs two rounds of evolutionary selection over five candidate partitions every eight steps.

**Limitation** · Each candidate partition has at most four centers, and updates occur only at the scheduled interval.

Single-series regimes · **21 of 128** · **+0.593%** · 6/8 positive · 1,579,678 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | +0.824% | +1.812% | +0.984% | +1.837% | +4.429% | +2.085% | +4.740% |

[Research paper](<https://michael.hahsler.net/stream/reference/DSC_evoStream.html>) · [Source code](../study/clusters.hpp) · [ETF ranking](README.md#track-1)

## Method 134

### HASTREAM

The model connects groups in a tree that accounts for local density and looks for a common threshold at which the separation between groups persists. Market episodes linked only by a few isolated observations can appear as distinct regimes.

**Implementation** · The implementation constructs a mutual reachability tree and selects the cut with the highest global persistence score.

**Limitation** · One threshold cuts the entire tree, so separate branches cannot use different persistence levels.

Single-series regimes · **62 of 128** · **+0.179%** · 6/8 positive · 2,291,091 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | −0.371% | −0.002% | −0.061% | −0.272% | −1.143% | +0.502% | −0.728% |

[Research paper](<https://publications.rwth-aachen.de/record/478963/files/478963.pdf>) · [Source code](../study/clusters.hpp) · [ETF ranking](README.md#track-1)

## Method 135

### HDDStream

For each group, the algorithm finds features that vary little and gives them greater weight when comparing profiles. A regime defined by stable volatility can remain recognizable even as its average return moves across a wider range.

**Implementation** · Local variances set preferred dimensions, and connectivity depends on projected distances in both directions.

**Limitation** · The available dimensions are the four features extracted from one series.

Single-series regimes · **38 of 128** · **+0.397%** · 6/8 positive · 1,699,083 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | −0.531% | +0.108% | −0.050% | +0.057% | −0.163% | +0.614% | −0.116% |

[Research paper](<https://www.sciencedirect.com/org/science/article/pii/S1546221823003363>) · [Source code](../study/clusters.hpp) · [ETF ranking](README.md#track-1)

## Method 136

### Online Frame-Based Clustering

The method waits for eight complete windows, removes isolated cases and compares the resulting local groups with those retained from earlier batches. A single abrupt move can have less influence on the profiles than a run of similar fluctuations.

**Implementation** · Online Frame-Based Clustering (OFC) filters isolated observations before grouping each completed frame of eight windows.

**Limitation** · Labels may be unavailable until the first frame contains sufficiently close neighbors.

Single-series regimes · **40 of 128** · **+0.388%** · 6/8 positive · 5,859,943 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | +1.766% | +1.731% | +1.090% | +2.240% | +3.492% | +1.993% | +3.221% |

[Research paper](<https://www.sciencedirect.com/science/article/pii/S0031320316001059>) · [Source code](../study/clusters.hpp) · [ETF ranking](README.md#track-1)

## Method 137

### ECM

The method checks whether any group already covers a new observation before moving and expanding a group or creating another one. A larger move can still fit a familiar regime if it falls within that regime’s existing range.

**Implementation** · The model checks all cluster spheres, shifts the chosen center and expands its radius up to the allowed threshold.

**Limitation** · At the limit of 16 groups, the least supported one can be replaced.

Single-series regimes · **4 of 128** · **+0.901%** · 6/8 positive · 5,072,003 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | +2.766% | +3.120% | +1.579% | +2.494% | +3.171% | +2.467% | +2.566% |

[Research paper](<https://kedri.aut.ac.nz/__data/assets/pdf_file/0018/23256/qs2001_36.pdf>) · [Source code](../study/clusters.hpp) · [ETF ranking](README.md#track-1)

## Method 138

### Dynamical CRP

The model gradually reduces the weight of older observations and shares each new window’s support among plausible groups while allowing a new one to emerge. A recent, recurring configuration can gain more influence than a pattern common in the distant past.

**Implementation** · This dynamical Chinese restaurant process uses exponential decay and soft Gaussian updates across up to 16 components.

**Limitation** · The predictive distribution assumes equal variance in every direction, and the process is capped at 16 components.

Single-series regimes · **109 of 128** · **−0.336%** · 4/8 positive · 1,808,688 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | +0.085% | +0.066% | −0.247% | +0.322% | +0.596% | +0.251% | +0.457% |

[Research paper](<https://proceedings.mlr.press/v199/schaeffer22a.html>) · [Source code](../study/clusters.hpp) · [ETF ranking](README.md#track-1)

## Method 139

### Dynamic Means

The algorithm compares the distance to active centers with the cost of reviving an older center, counting how many blocks of eight observations have elapsed since its last use. A quick return to calm can recover the previous quiet period’s label.

**Implementation** · This version applies a reactivation penalty in blocks of eight steps during a single forward pass.

**Limitation** · Earlier labels remain fixed, and elapsed time is measured in eight-step blocks.

Single-series regimes · **89 of 128** · **−0.041%** · 4/8 positive · 3,348,415 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | −0.218% | −0.029% | +0.063% | −0.344% | +0.889% | +0.521% | −0.067% |

[Research paper](<https://people.bu.edu/bkulis/pubs/nips_dynmeans.pdf>) · [Source code](../study/clusters.hpp) · [ETF ranking](README.md#track-1)

## Method 140

### Recursive Bayesian Clustering, Schaeffer et al.

The algorithm updates both the probability that a window belongs to each group and the distribution of the possible number of groups. When recent moves are ambiguous, the label can reflect both similarity to the past and evidence for a new pattern.

**Implementation** · A recursive Chinese restaurant process tracks occupancy probabilities and the distribution of the group count up to 16.

**Limitation** · The update retains only assignment weights above a cutoff and allows at most 16 groups.

Single-series regimes · **116 of 128** · **−0.468%** · 3/8 positive · 3,286,128 obs/s

| Market replay | US100 | US500 | US30 | GER40 | XAUUSD | EURUSD | WTI |
|:--|--:|--:|--:|--:|--:|--:|--:|
| Single series | +0.661% | +1.258% | +0.402% | +0.937% | −0.092% | +0.254% | +1.288% |

[Research paper](<https://proceedings.mlr.press/v161/schaeffer21a.html>) · [Source code](../study/clusters.hpp) · [ETF ranking](README.md#track-1)
