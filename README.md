# Pair covers of triple systems with sparse shadows

**Javi Lopez · 21 December 2026**

[A shorter proof of strictness](LOCAL-TO-STRICT.md) proves the small-link structure by hand and excludes simultaneous equality without the computed assertion on cross edges between a low point and a seven. The [companion appendix](FINITE-DETAILS.md) explains the finite inputs and includes a second implementation for two enumeration steps. The other finite hypotheses remain essential.

[Paper](paper.pdf) · [LaTeX source](paper.tex) · [Verification runs](https://github.com/Javilop/erdos-719-sparse-links/actions/workflows/check.yml) · [Erdős #719](https://www.erdosproblems.com/719) · [Erdős #167](https://www.erdosproblems.com/167)

Take any family of distinct triples. Its shadow graph has one edge for each pair occurring in a triple. Let $\tau$ denote the minimum number of pairs covering all triples and $\nu$ the largest number of triples with no pair repeated.

**Theorem 1.** If every nonempty subgraph of the shadow has average degree at most $36/5$, then $\tau\le 2\nu$. The family need not contain all triangles of its shadow. For a graph this applies to any selection of its triangles under the same maximum average degree bound.

**Corollaries 2 and 3.** For an $r$-uniform hypergraph with $r\ge3$, form the family of its complete $(r+1)$-sets. Repeatedly choose $r-2$ points, take the link of those points in the remaining family and remove the members containing them. If this clears the family and each chosen triple link passes the shadow bound above, the Erdős–Sauer decomposition bound follows. This is a partial result for arbitrary order and rank under a local hypothesis. It does not settle either general conjecture.

## Where the constant comes from

The tight budget in §6 of the [paper](paper.pdf) occurs at a point of degree nine with three neighbors of degree five, three of degree seven and three of degree at least eight. In the tight case each five has exactly one neighbor of degree seven, leaving four donors of degree at least eight. Each seven has at least four donors as well. Splitting each deficit into quarters gives the limiting budget for the degree-nine donor at target $x$.

$$
9-x = 3\frac{x-5}{4}+3\frac{x-7}{4}
\qquad\Longrightarrow\qquad x=\frac{36}{5}.
$$

In the integer units used in the proof this reads $540=3\cdot165+3\cdot15$. The other profiles fit the same budget. The last part of §6 excludes simultaneous equality across the shadow. The balance explains this choice of target without asserting that the threshold is optimal.

**Why local profiles suffice.** Take a counterexample to Theorem 1 with the fewest triples. A local reduction in §2 would remove all triples hit by its cover, leaving a smaller family whose shadow still satisfies the same bound. Every packing of the remaining triples extends by the local packing. Hence the counterexample has no reduction. Sections 2–5 exploit this to restrict the profiles used in §6. In particular, in the three-center check of §4 the cover includes every pair that belongs to a packed triple and avoids all three centers. This accounts for every possible contact with a triple outside the three stars.

## How to verify

The proof combines written structural arguments, finite enumerations and an arithmetic proof in Lean. From this directory run the following commands on a Unix system.

```sh
python3 -B checks/run.py
bash ci/formal.sh
```

- The finite checks use Python 3.10 or later and a GCC or Clang compiler with C++20 support. Set `CXX` to the compiler executable if needed. No solver or additional Python packages are used. The script generates four text files in `build/` and checks their SHA-256 digests. It compiles the executables in a temporary directory.
- The second command uses Lean 4.33.1 with `leanchecker`. It compiles [Discharge.lean](formal/Discharge.lean) in a fresh directory, compares all six axiom reports with [signatures.txt](formal/signatures.txt), replays the module with `leanchecker --fresh` and tests five alterations. The only import is `Init`.
- On Ubuntu use `sha256sum --check SHA256SUMS` to check the release files. On macOS use `shasum -a 256 -c SHA256SUMS`. The [workflow](.github/workflows/check.yml) runs the finite and Lean checks in parallel and retains the output.

## Independent recomputations for the 29 December review

[Three new checks for n9gn5a](independent/README.md) cover the two low neighbours, the seven-centre gluing and the five next to an eight. Run `python3 -IBS independent/run.py` from the repository root. This regenerates the seven-point lists and searches for its own certificates on every one of the 51,228 systems. The [earlier guide](LOCAL-STRUCTURE.md) and the original calculations remain available.

## Verification map

| Argument | Files | Expected result |
| --- | --- | --- |
| Single-center test and coincident neighborhoods | [stars.py](checks/stars.py), [twins.py](checks/twins.py) | 160,241 masks of full support on seven positions. 145 shape groups and 11,975,024 minimal triples. |
| A low point adjacent to a seven | [low_seven.py](checks/low_seven.py) | 18, 7, 7 and 0 residual configurations. The stated cross-edge and extra-neighbor conditions hold. |
| Two low neighbors | [two_low.cpp](checks/two_low.cpp) | 11,592 placements with 32,768 graphs each. Every graph is covered by a verified interval. The number of intervals can depend on search order. |
| Four high neighbors | [pairs.hpp](checks/pairs.hpp), [seven.cpp](checks/seven.cpp), [with_five.cpp](checks/with_five.cpp) | 6,237 orbits, 106 markings with 424 lists of 39,293 entries in all. The case with a five leaves 116 systems. |
| Three-center certificates | [join.py](checks/join.py), [witnesses.txt](checks/witnesses.txt) | 39,832 ordinary and 11,280 exceptional systems after coalescing repetitions within each marking, plus the 116 with a five. All covered by 177 witnesses. |
| A five next to an eight | [five_eight.cpp](checks/five_eight.cpp) | Five choices for the overlap and first link. All branches close. |
| Discharge | [Discharge.lean](formal/Discharge.lean) | Numerical estimates, equality conditions and sum over a balanced list. |

Each line of the certificate file is a packing, a vertical bar and a list of paid pairs. The first three labels are the centers. For every generated system the checker verifies that a witness uses only present rows, has no repeated pair in the packing, covers every row, pays all exterior bases and stays within the budget. The driver also rejects seven malformed witnesses and a valid but insufficient collection. A search that finds no local reduction only retains a case for further examination.

**Scope of Lean.** The proof of the numerical part takes local profile restrictions and balance as hypotheses. It deduces the strict bound given that not all entries can be tight. The paper proves that geometric exclusion, the local restrictions, the reduction and link arguments. The C++ and Python checks are part of the proof and run outside Lean.

## Attribution and licenses

See the references in the [paper](paper.pdf) for earlier work, in particular the graph methods of Puleo and Eriksson and the link reduction of Davis and contributors. Javi Lopez used OpenAI Codex (GPT-6) extensively for research, proof development, computations, checking and writing.

The code is under [MIT](LICENSE). The article, explanatory text and original certificate data are under [CC BY 4.0](LICENSE-DATA).
