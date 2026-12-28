# Local structure of an irreducible family of triples

This note gives the argument for [§§2–5](paper.tex#L180-L668) of [n9gn5a](https://erdosproblemaday.com/submission/n9gn5a) in one place. Claims 1–8 follow the star, twin, low, pair, low–seven, two-low, seven and five–eight steps in that order. The proof uses finite checks. The matching and payment rules below specify what to check without using the later discharging argument.

A **packing** is a collection of triples no two of which share a pair. A **reduction** is a nonempty packing $P$ and a set of at most $2|P|$ paid pairs hitting every triple sharing a pair with $P$, including the packed triples themselves. A nonempty family without a reduction is irreducible. Fix a finite irreducible family of distinct triples. Its **shadow** $D$ consists of the pairs occurring in triples. Take its vertices to be the points in the family and all degrees in $D$. A five, six or seven has the indicated degree, a low point has degree five or six, a high point has degree at least eight.

At a centre $x$ the link $L_x$ has vertex set $N(x)$ and edges $ij$ for the actual triples $xij$. Write $R(x,y)$ for the tips $i$ of the triples $xyi$. In general $L_x$ can be strictly smaller than $D[N(x)]$.

**Local rule.** When we have listed every triple through one or more specified centres, we may pack from this list, hit the entire list and pay each pair of a packed triple disjoint from the centres. Call these pairs exterior bases. Indeed these are the only pairs along which an unlisted triple can touch the packing. This yields a reduction within the stated budget. Such a reduction is useful because after deleting the hit triples, any packing of the remaining family extends by $P$ and the new shadow is a subgraph of the old one.

## 1. Stars

A matching $M$ of positive size in $L_x$ suffices if a set $Z$ of at most $|M|$ vertices hits all nonmatching edges incident to its ends. Pack $xM$. Pay the bases $M$ and the spokes $xz$ for $z\in Z$. A triple sharing a packed spoke is paid by this test, even though we need not hit the entire star. A link leaf gives the witness consisting of its edge and the opposite endpoint. No link vertex is isolated by definition.

For links of order at most seven the following finite test settles all cases at once. Pad to seven with isolated positions. Index $ij$ for $i<j$ by $j(j-1)/2+i$ starting at zero. For every matching of size 1, 2 or 3 in the complete graph and every $Z$ of the same size, mark all graphs between
$$
 M\quad\text{and}\quad M\cup\{ij: \{i,j\}\cap Z\ne\varnothing\ \text{or}\ \{i,j\}\cap V(M)=\varnothing\}.
$$
Every graph in this interval has the witness. Enlargement of $Z$ covers smaller choices. Ignore the empty graph. The unmarked counts on support sizes at most four, five, six and seven are $0,546,532,160241$. Subtracting each of the middle two classes from the clique on its support leaves a matching. Thus the minimum shadow degree is five, and low links are cliques minus matchings. A hand proof for the small supports is available [here](LOCAL-TO-STRICT.md#1-small-links-by-hand-180248).

For reproducibility, [stars.py](checks/stars.py) marks an interval by starting with the bit at index zero. For each optional edge of mask $b$, copy the set bits to indices larger by $b$ as well. Shifting by the mandatory mask at the end lists exactly its supersets in the interval. Denote the 160241 full-support survivors by $G_7$.

## 2. Three sevens cannot have the same closed neighbourhood

Suppose $x,y,z$ have this common set of eight points. The other five form $S$. We need three distinct tips in $S$, one for each pair of centres, and three distinct bases in $S$, one from each $L_i[S]$ avoiding both assigned tips at $i$.

Here is the whole finite choice test in [twins.py](checks/twins.py).

1. Give each point of $S$ three bits for its membership in the tip sets of $xy,xz,yz$. Sort the five columns, minimise over permutations of the three coordinates (all induced by relabelling centres), and also try both values of the bit for $xyz$.
2. These data prescribe every triple with two or more centres. For each centre separately retain from $G_7$ the links with these prescribed entries and project to the ten pairs of $S$. Drop empty cases and keep only inclusion-minimal graphs in each list. Every actual link extends one such choice, and adding bases preserves a successful selection.
3. For each graph in the first list and each in the second, run through all distinct tip assignments and all distinct legal first and second bases. Take the union $U$ of the possible third pairs, removing the two used pairs **within each choice** before taking the union. Check that every graph in the third list meets $U$. A pair in the intersection comes with its own first two choices.

There are 145 nonempty cases and 11,975,024 triples of minimal graphs. None fails. Pack the three centre-pair triples using the tips and the three single-centre triples using the bases. Distinct tips, distinct bases and the two avoidances at each centre exclude every repeated pair. The three exterior edges cannot connect five points. Split their components into two nonempty parts and fill each to size four using the centres. All twelve pairs internal to the two parts pay the exterior bases and hit every triple on eight points by pigeonhole. This contradicts irreducibility.

## 3. Low points are independent and two fives share at most three neighbours

Suppose adjacent lows $u,v$ have tips $R$ of size $c$. At each centre the other misses at most one position in its link. Thus $c=d(u)-1$ or $d(u)-2$ and likewise at $v$. An extra position $a$ at $u$ (or $b$ at $v$) sees every tip in that link. The extras may coincide. On four vertices of a clique minus a matching at least two of the three perfect matchings remain. Distinct perfect matchings of a four-set share no edge.

* Two fives, $R=ijk$. Pack $uaj,vbk,uvi$. Pay $aj,bk$ and all spokes at $u$ except to $v,a,j$, at $v$ except to $u,b,k$. This costs six. Among the three omitted positions at $u$, the edge $va$ is absent, $aj$ is paid and $uvj$ is hit by $vj$ since $j\ne k$. The check at $v$ is symmetric.
* Two fives or a five and six with $c=4$. Pack distinct perfect matchings on $R$ at the two centres. Pay its six pairs, $uv$ and any extra spoke. Cost at most eight for four triples.
* Two sixes with $c=4$. Pack $uvi$ for $i\in R$, and perfect matchings on the remaining three tips together with the respective extra. Choose different partners $j,k$ for $a,b$, possible by the matching observation. The bases on the remaining tips then differ too. Pay the four bases and the six spokes given by the omission rule of the first case. Its coverage check still applies.
* Two sixes with $c=5$. Pack $uvi$ and distinct perfect matchings on the other four tips. Buy the six pairs there and $uv,ui,vi$. Cost nine for five triples.

This exhausts the possibilities. For two nonadjacent fives with four or more common neighbours choose four, pack distinct perfect matchings on them and pay their six pairs plus the one remaining spoke at each centre. This is another reduction.

## 4. A test for a pair of centres

At adjacent $u,v$ let $A=L_u-v$, $B=L_v-u$, $R=R(u,v)$. Pick matchings $M,N$ in $A,B$ sharing no edge. Pack $uM,vN$ and, if possible, one $uvi$ with $i\in R$ unused on both sides. The extra triple repeats no pair and needs no exterior base. Let $\epsilon$ record its presence. Buy $F=M\cup N$, leaving $|F|+2\epsilon$ payments. Require a nonempty packing. All comparisons of edges use actual labels. Positions private to the two sides are distinct even when their local indices agree.

One test branches on the three pairs of any still-unhit triple through the centres until all are hit or the budget runs out. Alternatively, omit precisely the spokes at $u$ to a set $W\subseteq V(A)$. Pay the remaining spokes there and the edges $E=(A\setminus F)[W]$. This settles all $u$-only triples. Set $K=B\setminus(F\cup E)$ and $Y=R\cap W$. The cost beyond $F$ is
$$
 |V(A)\setminus W|+|E|+\min(1+\beta(K),\ |Y|+\beta(K-Y)),
$$
where $\beta$ is vertex cover size. In the first option pay $uv$ and the spokes of a cover of $K$ at $v$. In the second the missing $u$-spokes force the $v$-spokes to $Y$ and the remaining task is a cover of $K-Y$. Branching on the two ends of any edge computes $\beta$. A successful test is a reduction. Skipping a search or failing to find a certificate always retains the case.

## 5. A low point sees at most two sevens, and two must miss each other in its link (Lemma 4)

Let $u$ be low and $v$ a neighbouring seven. In Claim 4 put $c=|R|$ and $Q=N(v)\setminus(R\cup\{u\})$. The graph $A$ is complete on $R$ and possibly an extra $t$, minus a matching on $R$ since $t$, if present, already misses $v$ in $L_u$.

Run through $G_7$ with the position for $u$ adjacent precisely to the first $c$ of the other six positions. Retain one $B$ up to permutations within $R,Q$. Then take **every** matching missing on $R$ and **every** placement of $t$ in $Q$ or on a fresh point. Thus no relative labelling is lost. For $c=3,4,5$ there are $4,10,26$ missing matchings, including the empty matching. [low_seven.py](checks/low_seven.py) uses the branching test of Claim 4.

| Degree at $u$ | $c$ | Choices of $B$ | Tests | Unremoved |
|---|---|---|---|---|
| 5 | 3 | 85 | 1360 | 18 |
| 5 | 4 | 169 | 1690 | 7 |
| 6 | 4 | 169 | 5070 | 7 |
| 6 | 5 | 128 | 3328 | 0 |

On the surviving inputs every $R$–$Q$ edge is in $B$. For a six, $t$ is outside $N[v]$ and $A$ is complete or lacks two disjoint edges, in the latter case exactly the two edges of $B[R]$. [pair_audit.py](pair_audit.py) also starts directly from all six-position graphs for $B$, uses the star test and the spoke formula, and reproduces the conclusions and the eighteen inputs used below.

For a six, every seven therefore has a missing partner in $L_u$ outside its own closed neighbourhood. If the missing matching has size one, only its ends qualify. If it has size three, the other four positions see their partners in the shadow through $v$. This leaves only $v,t$.

For a five, suppose two sevens $v,w$ meet in $L_u$. Each is a tip at the other. Any neighbour of $v$ outside $N[u]$ belongs to its $Q$, so sees $w$ by the cross-edge property. Interchanging $v,w$ gives identical exterior sets. Their size is two or three since each seven sees $u$ and at least three and at most four other neighbours of $u$.

**Two exterior points.** Label $u,v,w$ by $0,1,2$, the other neighbours of $0$ by $3,4,5$ and the exterior by $6,7$. A missing link partner still belongs to the shadow neighbourhood, hence to $Q$ at that seven. Sort by how many of $1,2$ have a missing partner. The only other deletion can be a pair on unused points among $3,4,5$. Here is the full payment table.

| Missing in $L_0$ | Packing | Parts |
|---|---|---|
| none or 34 | 012 035 136 157 237 256 | 0124 / 3567 |
| 13, optionally 45 | 024 035 126 134 157 237 | 0126 / 3457 |
| 13 and 24 | 012 034 135 146 236 245 | 0127 / 3456 |

Each row uses only triples through $0$ from its link or triples through $1,2$ from their $R$–$Q$ edges. In each row the eighteen packing pairs are distinct. Every exterior base is within a part. Pay all twelve pairs internal to the two parts to hit all triples.

**Three exterior points.** Now each seven misses its link partner even in the shadow. Label the centres $0,1,3$, missing pairs $12,34$, last internal point $5$ and exterior points $6,7,8$. The same forcing gives the pair-disjoint packing
$$
 013,\ 024,\ 146,\ 157,\ 236,\ 358.
$$
Pay $05,13,14,16,23,24,26,36,46,57,58,78$. At $0$ the spoke $05$ leaves only the four pairs $13,14,23,24$. Away from $0$, the spokes at $1$ to $3,4,6$ and at $3$ to $1,2,6$ leave only bases on $5,7,8$, all bought. The exterior bases $24,46,57,26,58$ are paid. Both exterior sizes give contradictions. A clique minus a matching has independence number at most two, proving the claim.

## 6. Every seven or eight has at most one low neighbour

Suppose $v$ sees lows $y_1,y_2$. They are nonadjacent by Claim 3. Pad the remaining neighbours of $v$ to six positions $S$. Write $R_i=R(v,y_i)$, $A_i=L_{y_i}-v$ and $K=L_v[S]$. The two tip sets in $S$ are specified up to permutation by their sizes and intersection. Allow each extra of $A_i$ anywhere in $S\setminus R_i$ or outside $S$, including equal or distinct new labels when both are outside. Delete every possible matching on each tip set.

For degrees $d,e$ and tip counts $r,s$ write $a=d-1-r$, $b=e-1-s$. With $m(3),m(4),m(5)=4,10,26$, the number of placements for these sizes is
$$
 (\min(r,s)-\max(0,r+s-6)+1)m(r)m(s)
 \big[(1+a(6-r))(1+b(6-s))+ab\big].
$$
The bracketed product includes equal new labels. The last term adds distinct new labels. Use $r\le s$ for equal degrees. The totals for $(5,5),(5,6),(6,6)$ are $1868,3812,5912$.

Let $K$ be arbitrary. Take matchings in $A_1,A_2,K$ with pairwise disjoint edge sets and pack them at their respective centres. Allow also $vy_it_i$ with distinct tips unused by the matching at $v$ and the respective matching at $y_i$. These are exactly the spoke collisions to avoid. Pay all matching bases $F$. Buy spokes from $v$ to $S\setminus W$ with $K[W]\subseteq F$. For each $y_i$ cover $A_i\setminus F$ by spokes there, either also buying $vy_i$ or requiring the spokes to $R_i\cap W$. This covers all three stars. Drop any dummy payment. No triple in the actual packing can use the dummy since it occurs in no actual listed row.

For each successful packing and payment let $M$ be the matching at $v$ and $Z$ the pairs $ij$ in $S$ for which $vij$ would escape payment. Every $K'$ containing $M$ and avoiding $Z$ keeps the packing and the cover. [two_low.cpp](checks/two_low.cpp) checks the selected triples, cost, low stars and both interval conditions before marking these graphs. It takes the next unmarked mask until none remains. This certifies all $11592\cdot 2^{15}=379846656$ cases.

## 7. Every seven has at least four high neighbours

Suppose a seven $x$ has at most three high neighbours. Claim 6 leaves two cases.

### 7a. No low neighbour

Label $x=7$ and $N(x)=\{0,\ldots,6\}$. Set $L=L_x$ and $X=D[N(x)]$. Mark three positions including all highs, so the four unmarked positions are sevens. Five universal vertices of $X$ would include two unmarked ones. Each has all seven neighbours in $N[x]$, contradicting Claim 2 with $x$.

Take each $L\in G_7$ up to permutation, then every $X\supseteq L$ with at most four universal vertices up to permutations fixing $L$. This suffices since the first permutation transports $X$ and the remaining freedom is exactly the stabiliser of $L$. For each of 6237 orbits try all 35 mark sets.

**One unmarked position $y$.** Outside the two centres, $x,y$ have exactly $S=N_X(y)$ in common and $R=N_L(y)$ as tips. Write $s=|S|$. Each side has six positions, ordered by $R$, then $S\setminus R$, then its own $6-s$ private positions. Take $B=L_y-x$ from all of $G_7$ with the position for $x$ adjacent exactly to $R$.

* Require $B[S]\subseteq X$. At an unmarked $i\in S$, the centres, the other neighbours of $i$ in $X-y$ and its fresh neighbours in $B$ are disjoint groups. Therefore $2+d_{X-y}(i)+|N_B(i)\setminus S|\le7$. With $s=6$, equality would make $i,y,x$ three sevens on the same closed neighbourhood, so require strict inequality then.
* Remove options certified by Claim 4 for $L_x-y,B$. [pairs.hpp](checks/pairs.hpp) checks the matchings, the free tip, paid bases, cost and coverage of both links and the tip rows. Base comparisons between sides use only physically shared positions.

The cache in [seven.cpp](checks/seven.cpp) uses a subset test. For a fixed ordered side record the shared positions that **must** be marked for an option to pass. If a surviving option requires a subset, the larger requirement cannot help the initial existence test. The complete lists are generated again for the surviving marks. No such subset shortcut is used to delete links at the gluing step. All four lists must be nonempty. This leaves 70 orbits, 106 markings and 39,293 entries in 424 lists.

**Two unmarked positions $y,z$.** It suffices to exclude a single pair of lists for each marking. Their old labels are fixed. Their fresh points are outside $N[x]$ and can coincide across the lists only by a partial bijection. For lengths $a,b$ of the fresh blocks try all
$$
 \sum_{j=0}^{\min(a,b)}\binom aj\binom bj j!
$$
identifications. Usually choose the two positions minimising this number times the two list lengths, breaking ties by labels. For masks $(L,X,H)=(507852,2097100,112)$, with $H$ the vertex mask of marks, choose $0,3$. Each selected list has 560 entries and two fresh positions. Check the transposed mate is present for every entry, retain the smaller mask of each orbit and still try every partial bijection. Independent swaps simply transport the partial bijection, so this loses no family up to renaming.

Triples through both $y,z$ must agree on the two lists. In the union of the known shadow on $N[x]$ and pairs of the new stars, reject degree above seven at an unmarked point. Every actual family passes both tests. The union now lists all triples through $x,y,z$. With repeated labelled families counted once within a marking, the 105 ordinary markings give 39,832 systems from 72,098 gluings and the exceptional marking gives 11,280 from 12,368.

### 7b. One low neighbour

Let it be $y$. Every tip of $xy$ is high by Claims 3 and 5 since it meets $x$ in $L_y$. If $y$ is a six, Claim 5 gives four tips. A five with four tips also suffices. Thus only the eighteen five–seven choices with three tips remain. The three other neighbours of $x$ must all be sevens.

Label $x=7,y=6$, the tips $0,1,2$ and the three sevens $3,4,5$. For the extra $t$ at $y$, choose $z=3$ unless $t=3$, when choose $4$. Then $z$ is not adjacent to $y$. The common positions for $x,z$ contain all their tips and are among the five neighbours of $x$ other than $y,z$. Try every such superset, fill to six with fresh points at $z$ and take every compatible seven-link as in 7a. Apply Claim 4. If $t$ is outside $N[x]$, it is the only further old label a fresh point can equal. Try each identification and none. [with_five.cpp](checks/with_five.cpp) makes 139,196 pair tests and leaves 116 systems.

### 7c. Checking the last three lists

Name the centres $A,B,C$ in order and the rest alphabetically by increasing label. Each of the [177 lines](checks/witnesses.txt) gives packed triples followed by paid pairs. Check nonemptiness, no repeated packing pair, a centre in every packed triple, payment of all exterior bases and cost at most twice the packing size. For each of the $39832+11280+116=51228$ systems, intersect the sets of lines hitting each of its triples. Among the survivors require a line whose packed triples all occur in the system. This is precisely the local rule. [join.py](checks/join.py) finds such a line for every system.

For a concrete check, the first system of the exceptional marking has these triples.
```
ABC ABF ABG ABH ACF ACG ACH ADE ADF ADG ADH AEF AEG AEH
BCI BCJ BFG BFH BFI BFJ BGI BGJ BHI BHJ
CFG CFH CFI CFJ CGI CGJ CHI CHJ
```

[Line 87](checks/witnesses.txt#L87) packs $ABC,ADF,AEG,BFG,BHI,CFH,CGI$. The six exterior bases $DF,EG,FG,HI,FH,GI$ are distinct. The two bases at each centre are disjoint, so no spoke repeats either. Pay these bases and $AD,AF,AG,AH,BC,BJ,CJ,FI$. The spokes at $A$ and $BC$ cover the first line. After $BC,BJ,CJ$ the other lines need only the bases $FG,FH,FI,GI,HI$, all paid. This spends fourteen for seven triples. The two cases prove Claim 7.

## 8. A five next to an eight (Lemma “eight”)

Let a five $u$ see an eight $v$. With Claim 4 notation put $c=|R|$ and $s=|N(u)\cap N(v)|$. We will show that if $s=3$ or $A$ is incomplete then every tip is high.

A tip $i$ of degree at most seven requires
$$
 2+d_A(i)+|N_B(i)\setminus N_A(i)|\le 7.
$$
Indeed the two centres and the union of its neighbours in the two links are forced. Order tips first, then other shared labels, then private positions separately. Up to symmetry $A$ is a four-clique minus no edge, $01$, or $01,23$. With three tips the fourth position already misses $v$, so only the first two are possible.

For a fixed tip all edges of the seven-position $B$ are free except those joining $i$ to points outside $N_A(i)$. At a maximum under inclusion these latter edges fill the remaining degree allowance. For $s=3$ the fourth position of $A$ is private and adjacent to $i$. Thus only $d_A(i)-1$ of its six potential neighbours in $B$ are already counted in $A$. Of the remaining $7-d_A(i)$ positions we may use $5-d_A(i)$, leaving exactly two missing edges. This gives $3\binom42=18$ or $2\binom52+\binom42=26$ graphs. For $s=4$ omit one edge from a tip to one of the three private positions of $B$ or one edge missing in $A$, counting an edge only once. The counts are $9+1,12+1,12+2$. These lists cover the union over possible tips, so there is no need to identify the low-degree tip in advance.

| $c$ | $s$ | Missing in $A$ | Maximal $B$ | Certificates visited |
|---|---|---|---|---|
| 3 | 3 | none | 18 | 39482 |
| 3 | 3 | 01 | 26 | 58320 |
| 3 | 4 | 01 | 10 | 28192 |
| 4 | 4 | 01 | 13 | 31625 |
| 4 | 4 | 01, 23 | 14 | 28723 |

Here is the induction used by [five_eight.cpp](checks/five_eight.cpp). A failure of minimum degree two in the full link at $v$ persists under deletions. Otherwise use a Claim 4 certificate with matching $N$ in $B$. Every subgraph containing $N$ keeps the packing and deletes only coverage obligations. Any other subgraph is contained in $B-e$ for some $e\in N$, so recurse on precisely those deletions. With $N$ empty the certificate suffices for the entire interval. All required certificates succeed. The last column counts certified graphs in this traversal. The separate [Python check](pair_audit.py) constructs the maximal graphs directly and can visit different numbers of graphs.

Finally, two sevens at $u$ would miss each other in $L_u$ by Claim 5. Each would then meet $v$ in that link by Claim 1, so both would be tips and $A$ would be incomplete. This is impossible by the preceding test. When $s=3$ the three tips are high. When $s=4$ the four common points include no low by Claim 3 and at most one seven. Thus $u$ sees at most one seven and $v$ sees at least three high neighbours of $u$ other than $v$.

---

**Replay.** From the repository root run `python3 -B checks/run.py` (Python 3.10+ and C++20) and `python3 -IBS -O pair_audit.py` (compare with [audit.txt](audit.txt)). These local claims are written proofs with finite checks. The Lean file concerns the later numerical discharge.

Written by Javi Lopez with OpenAI Codex. Same scope and [licensing](LICENSE-DATA) as the paper.
