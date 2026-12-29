# Claim 7a up to the four lists

This C++20 computation starts from the written star and two-centre tests in the paper and the local-structure notes. It needs no saved links or witnesses. Gluing the lists and checking three-centre witnesses are separate steps.

```sh
c++ -std=c++20 -O3 seven.cpp -o seven
./seven --good good.txt --survivors cases.txt > lists.txt
c++ -std=c++20 -O3 recheck.cpp -o recheck
./recheck < cases.txt
```

The audit in the last two lines is optional. Omit either file option to skip that file. Use `./seven --only-good good.txt` for the star masks alone. Check exit status before using any output. On Macs where Clang cannot find the C++ standard headers add `-isystem "$(xcrun --show-sdk-path)/usr/include/c++/v1"` to each compile command.

## Lists and labels

The star intervals leave 546, 532 and 160,241 nonempty masks on supports of size five, six and seven. The last class goes to `good.txt`, one decimal integer per line. Scanning links in increasing order and marking all images under the 5,040 permutations gives 109 representatives. Scanning their supergraphs in increasing order under the stabilizer, with at most four universal vertices, gives 6,237 pairs.

A `group L X H` line gives the minimum link, then minimum shadow at that link, and the three marked positions as a bit mask. Each following `link y word B` line gives one possibility at the unmarked vertex y. The digits of `word` are the shared labels, first the tips in increasing order, then the remaining shared labels in increasing order. Preserve leading zeroes. The remaining positions up to six are fresh. B omits the centre x, whose neighbors in the full link are exactly the tips. All graph bits use index `j*(j-1)/2+i` for i below j.

The first pass tracks all 35 mark sets in one word. An option can serve precisely the sets containing every shared vertex that fails the unmarked degree bound. The second pass scans all options for each surviving list. The generator checks 70 surviving orbits, 106 markings, 424 lists and 39,293 entries.

## Two-centre tests

`seven::reducible(A,B,c,s)` in `pair_cover.hpp` takes two six-position graphs. The first c positions are tips and the first s positions are shared. The remaining positions are private on each side. The routine verifies every successful certificate on physical labels, including disjointness of packed pairs, payment of exterior bases, cost and coverage of both stars.

The generator caches only the result for a fixed tuple `A B c s`. It checks 2,721,839 reductions among 2,746,109 distinct tests. The other 24,270 tuples go to `cases.txt`, including intermediate cases that never reach the final lists.

The optional `recheck.cpp` uses no generator headers. It tries every pair of matchings with disjoint bases, adding a free tip if possible. For each of the 4,096 pairs of omitted spoke sets it charges the remaining spokes, the centre pair if a tip loses both spokes, and the union of packed bases with all still exposed bases. This gives the least cost for that choice of spokes. All 215,814,582,272 tests on 52,689,107 matching pairs exceed budget. This establishes failure of the stated two-centre test on the retained tuples. Other reductions may still apply.
