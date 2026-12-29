# Reconstructing the three-centre systems

The input for [Claim 7](../../LOCAL-STRUCTURE.md#7-every-seven-has-at-least-four-high-neighbours) consists of the seven-point links and four neighbour lists per surviving marking. The [new generator](../seven/seven.cpp) derives both from the definitions. [reassemble.cpp](reassemble.cpp) constructs the systems and [cert.hpp](cert.hpp) finds payments. Neither program takes the article's list of 177 witnesses as input.

## No low neighbour

The centre is $x=7$. Choose $y,z$ by the rule of the [paper](../../paper.tex#L541-L579). The two links give actual triples through $y$ and $z$, with their common triples through $x$ already fixed by $L_x$. Each list records its old positions, tips first. The reader reconstructs this order from the two graph masks. For the new positions, keep all those at $y$ distinct. Process each of the $b$ new positions at $z$ in turn. It can take any as yet unused one of the $a$ new positions at $y$ or take a new label. The latter labels are numbered in order of appearance. This visits each partial identification exactly once. The program checks distinctness and the size $\sum_j\binom aj\binom bj j!$.

Index the right list by its set of third points in triples containing both $y,z$ outside the $x$-star. Only combine entries with the same set. For each unmarked point form the actual union of its neighbours in the prescribed shadow on $N[x]$ and both extensions. More than seven neighbours rules out that identification. Reconstruct the union of the three stars, label the centres first and the other points in increasing order and remove exact repetitions within a marking.

| Markings | Admissible gluings | Labelled systems |
| --- | ---: | ---: |
| 105 ordinary | 72,098 | 39,832 |
| One exceptional, after allowing the private swap on each side | 12,368 | 11,280 |
| Same exceptional marking again, with all labels kept | 41,792 | 20,896 |

In the exceptional case the paper takes the smaller of each pair of masks under a transposition of two private positions. Both lists are closed under this operation. Relabelling them transports the partial identification as well. The last row verifies the result separately without that shortcut. It examines all $560^2\cdot7=2,195,200$ trials. It is a cross-check of the middle row.

## One low neighbour

For a five with three tips, generate the compatible link of $x$ up to permutations of the three tips and of the other three positions. There are 85 representatives. Place the extra neighbour of the five at each of the other three positions or outside. Its graph away from $x$ is complete on four vertices with either no missing edge or one missing edge among the tips. Test the $85\cdot4\cdot4=1,360$ pairs with a direct search on their two stars, keeping the 18 cases without a certificate.

For each of those 18, take $z$ as in [the paper](../../paper.tex#L589-L601). Try every possible set of neighbours shared between $z$ and $x$, excluding the five and including all their tips. The $139,196$ possible pairs are tested using [the new two-centre checker](../seven/pair_cover.hpp). When the five's extra point lies outside $N[x]$ it can equal any one of the fresh points or none. This gives another 116 systems to check.

## Direct search for certificates

For each system use its list of actual triples. The search tries a packing size starting at three times the number of centres. Each centre occurs in at most three packed triples since the degree is at most seven and each such triple uses two incident pairs. Select rows in increasing order and intersect the available rows with those sharing no pair. Each chosen row adds two units to the budget. If the row has an exterior pair, pay for it immediately.

When the target size is reached, branch on the three pairs of a remaining unpaid triple. A greedily found pair-disjoint subfamily bounds the number of additional pairs needed from below. A successful witness is kept for reuse only when the direct check succeeds again. Every call to `valid` works with vertex sets instead of the search's coverage masks. It checks the following facts.

* The packing is nonempty, its rows occur, and no two share a pair.
* All packing pairs outside the centres are paid. Each listed triple contains a paid pair.
* Each payment is a pair and the total cost is at most twice the packing size.

An unlisted triple contains no centre, so any shared packing pair is exterior. This proves the local reduction. The search need only find a sufficient witness. Missing one in the preliminary two-centre test retains the case. A missed final witness stops the calculation with failure.

The 51,228 tests use newly found witnesses. Seven negative controls attack the witness conditions. The driver also rejects three damaged link lists. An optional comparison matches all 160,241 seven-point links, every marking and link list, all 18 low inputs and all 116 low outputs against a separately generated original build. The comparison happens after the new proofs have been checked.
