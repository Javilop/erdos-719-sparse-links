# Two low neighbours in Claim 6 of n9gn5a

The claim uses two earlier facts about irreducible families. Low points are
nonadjacent, and a low link is a clique minus a matching. Under these hypotheses
`low.cpp` excludes two low neighbours of a vertex of degree seven or eight.
The C++20 program reads no files. Run it from this directory.

```sh
c++ -std=c++20 -O3 -Wall -Wextra -Wpedantic low.cpp -o low
./low
```

On macOS installations where Clang needs the SDK header path, compile with

```sh
c++ -std=c++20 -O3 -isystem "$(xcrun --show-sdk-path)/usr/include/c++/v1" low.cpp -o low
```

## Exhausting the placements

Label the centre $v=8$, its low neighbours $y=9,z=10$, and its six remaining
positions $S=\{0,\ldots,5\}$. At degree seven use one dummy. In diagnostic
masks, the pair $i<j$ has bit $j(j-1)/2+i$ starting at zero. A low neighbour
of degree $d$ has $d-1$ or $d-2$ tips in $S$ forming triples with $v$. In
the latter case the only extra vertex already misses $v$ in the low link.
All further deletions form a matching on the tips.

Two tip sets are determined up to a permutation of $S$ by their sizes and
intersection size. Order the low points by degree, breaking ties by tip count.
For each resulting pattern try all internal extras outside the relevant tip
set and all missing matchings. The first external extra gets label 6. A second
external extra may reuse 6 or take 7. These choices preserve all coincidences.

The verifier recovers both full supports and deleted matchings, checks the
chosen representatives and rejects duplicate pairs of links. It compares
their count with a separate sum. For degrees $d,e$, tip sizes $r,s$ and
$a=d-1-r$, $b=e-1-s$, the summand is

$$
(\min(r,s)-\max(0,r+s-6)+1)\,m(r)m(s)
\big[(1+a(6-r))(1+b(6-s))+ab\big].
$$

The first factor counts overlaps and the final $ab$ allows distinct external
extras. Leaving the first vertex unmatched or choosing its partner gives
$m(n)=m(n-1)+(n-1)m(n-2)$ with $m(0)=m(1)=1$.

## Partitioning the graphs

For each placement start with the whole interval $[L,H]$ from the empty
graph to the clique on $S$. At $H$ search for matchings in the two **full**
low links and in $H$. This includes triples through $v$ and a low point in
the low matching. Pay all exterior packing pairs, try every subset of spokes
from $v$ to $S$, and use bit sets of spoke subsets at each low point to
choose the cheapest compatible payments.

Let $M$ be the central matching. The separate function `check` reconstructs
triples on physical labels. It checks that the packing exists already at
$L\cup M$, is nonempty and repeats no pair. The paid pairs must include each
packed pair disjoint from all three centres and hit every local triple at $H$.
Their number must be at most twice the packing size. This certifies the
whole block $[L\cup M,H]$. Any unlisted
triple touching the packing must share an exterior pair. In an actual
degree-seven instance the dummy belongs to no listed triple, so it cannot
enter the packing and payments using it can be dropped.

Partition the rest by the first absent edge of $M\setminus L$. For each edge
recurse with that edge removed from $H$ and all earlier edges added to $L$.
Each child has fewer possible edges. The program enumerates every mask in
each certified block and requires that every mask occur exactly once.

The 13 negative controls test malformed links, absent or conflicting packed
triples, missing payments, budget excess, and holes or overlaps in the
partition. Each must fail for its specified reason. A successful run prints

```text
negative controls rejected=13
5,5 placements=1868 graphs=61210624 blocks=23610
5,6 placements=3812 graphs=124911616 blocks=30516
6,6 placements=5912 graphs=193724416 blocks=33770
blocks=87896 maximum_per_placement=57
verified 11592 x 32768 = 379846656
```
