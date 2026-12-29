# A five next to an eight

This independent check of Claim 8 in n9gn5a certifies all **6,769,595** cases satisfying both necessary tests below. It reads no input files. Run it beside [five.cpp](five.cpp) with a C++20 compiler.

```sh
c++ -std=c++20 -O3 five.cpp -o check-five && ./check-five
```

If Apple Clang cannot locate the standard headers, use the SDK path.

```sh
c++ -isystem "$(xcrun --show-sdk-path)/usr/include/c++/v1" -std=c++20 -O3 five.cpp -o check-five && ./check-five
```

## Domain

Let $u,v$ be adjacent with shadow degrees five and eight. Put $A=L_u-v$, $B=L_v-u$, $c=|R|$ for the tips of $uv$, and $s=|N(u)\cap N(v)|$. We check that if $s=3$ or $A$ is incomplete, every tip has degree at least eight in an irreducible family.

By Claim 1 the missing edges of $L_u$ form a matching. The checker tries all $2^{10}$ deletion masks on five positions, retaining matchings, and every set of shared positions containing the tips. In the stated domain it checks all 24 permutations of the four positions other than $v$. Each of 37 labelled configurations maps to exactly one row of the table. The permutation extends to $B$ by naming its remaining positions arbitrarily.

Pair $ij$ with $i<j$ has index $j(j-1)/2+i$. The four local positions of $A$ give masks 63, 62 and 30 for deleting nothing, $01$, or $01,23$. Use physical labels $u=8,v=9$, with $B$ on $0,\ldots,6$ and tips first. The fourth position of $A$ is 7 when $s=3$ and 3 otherwise. The program checks all 45 pair indices and all 120 possible triples on the ten labels.

For each of the $2^{21}$ graphs per row, `tip` counts those with $2+|N_A(i)\cup N_B(i)|\le7$ for some tip $i$. These are forced shadow neighbours including the centres. The column `both` also requires minimum degree two in the full link $L_v$ by Claim 1.

## Certificates

Enumerate pair-disjoint nonempty subsets of all possible local triples. For each of the $2^{12}$ sets of spokes, including $uv$ among the options, require all tip triples hit. Pay the exterior bases of the packing and of every fixed triple still unhit. Keeping only payments of size exactly twice the packing size suffices for coverage.

The lower graph contains just the packed $B$ edges. The upper graph contains every $B$ edge whose triple is hit. A separate validator checks that the packing occurs at the lower graph, shares no pair, pays every exterior base, stays within budget and covers every local triple at the upper graph. A triple outside the two stars can touch the packing only at a paid exterior base. Thus each intermediate graph has a reduction.

The program marks graphs in groups of 64 and checks interval membership for each new assignment. It then scans every graph. For every unmarked graph it reconstructs the shadow and link degrees directly from triples. A graph passing both tests without a certificate would fail the run. The 15 negative controls include conflated private labels, repeated pairs, invalid indices and withholding a required witness.

```text
c s A labelled tip both certificates unmarked failures
3 3 63 4 2033152 1266947 246855 536 0
3 3 62 12 2063872 1295619 249642 440 0
3 4 62 12 2095104 1325027 240048 16 0
4 4 62 6 2096896 1440937 230742 7 0
4 4 30 3 2097024 1441065 243370 7 0
PASS 10485760 masks, 37 labelled configurations, 15 negative controls
```

The certificate counts include overlapping intervals. All 1,006 unmarked graphs fail at least one necessary test.

Two sevens at $u$ would miss each other in $L_u$ by Claim 5. By the matching property both would then be tips and $A$ would be incomplete, a contradiction. For $s=3$ all three tips are high. For $s=4$ the four common points include at most one seven and no low by Claim 3. Thus $u$ sees at most one seven and $v$ sees at least three high neighbours of $u$. This conclusion uses Claims 1, 3 and 5 as hypotheses.
