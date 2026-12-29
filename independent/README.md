# Three recomputations for Erdős #719

Javi Lopez · 29 December 2026 · [EPAD n9gn5a](https://erdosproblemaday.com/submission/n9gn5a) · [Local claims](../LOCAL-STRUCTURE.md)

These checks address the three searches left in the 29 December review. Run from the repository root with Python 3.10+ and a C++20 compiler named `c++`.

```sh
python3 -IBS independent/run.py
```

The default run compiles into a fresh temporary directory. It needs no network, solver, external data, previous build, original program or stored witness. The proof uses the same definitions, labelling conventions and reductions as the article. The implementations here have separate source. The original programs and formal files are unchanged.

| Input | New method | What the run checks |
| --- | --- | --- |
| [Two low neighbours](low/LOW.md) | Divide each interval according to the first absent mandatory edge and check the endpoints on physical triples. | Exactly one visit for every graph in 11,592 placements of 32,768 graphs each. Total 379,846,656. |
| [Seven-centre lists](seven/SEVEN.md) | Generate seven-point links, quotient by explicit permutations and propagate 35 possible markings in parallel. Check each positive pair reduction on its actual labels. | 160,241 full-support links, 6,237 pair orbits, 106 markings, 39,293 entries in 424 lists. |
| [Gluing and certificates](join/JOIN.md) | Join by the common triples and construct fresh packings and payments by search. Regenerate the low-neighbour branch as well. | 39,832 ordinary + 11,280 exceptional + 116 with a five. Every one of the 51,228 systems has a checked reduction. Also repeat the exceptional case without its transposition shortcut. |
| [A five next to an eight](five/FIVE.md) | Mark intervals of admissible payments by generating row packings. Sweep all masks and retest every unmarked graph directly. | Five classes, 10,485,760 masks total. All 6,769,595 satisfying both necessary tests are covered. |

The argument in all three computations is local. For the selected centres list all triples through at least one of them. A nonempty pair-disjoint packing and at most twice as many paid pairs suffice if those pairs hit every listed triple and include every packing pair outside the centres. Any unlisted triple meeting the packing in a pair can share only such an exterior pair.

## Extra checks

* `--sanitize` turns on AddressSanitizer and UndefinedBehaviorSanitizer.
* `--audit` additionally tries every pair of omitted spoke sets on the 24,270 normalized survivors of the two-centre search. The proof only needs reductions to be correct when used. This slower converse check is optional.
* `--compare build` additionally reads the four tables from a separate run of `python3 -B checks/run.py` after constructing the new certificates. It compares all seven-link masks, every individual list and both low tables. The checks do not read `checks/witnesses.txt`.

The [workflow](../.github/workflows/check.yml) runs a standalone job and a second comparison against regenerated original data. The 38 negative controls cover altered placements, partitions, lists, packings and covers. The local run constructed 420 certificates for the 51,228 tests. Only checked coverage matters, since the number of certificates can depend on search order. Failure stops the run, including under `python3 -O`.

Javi Lopez directed this work. OpenAI Codex (Astra) wrote the recomputations from the mathematical descriptions. Separate sessions worked on the two low neighbours, the seven-centre lists and the five with an eight. The gluing was developed against the published formats, using regenerated tables for comparison. These are author-side computational checks. EPAD determines the review outcome. The existing conditional Lean proof concerns the later numerical argument.
