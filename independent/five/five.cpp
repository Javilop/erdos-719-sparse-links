// Independent finite check for Claim 8 of n9gn5a. No input files.
#include <algorithm>
#include <array>
#include <bit>
#include <cstdint>
#include <exception>
#include <iostream>
#include <stdexcept>
#include <vector>

namespace {
using Mask = std::uint32_t;
using Word = std::uint64_t;
constexpr int U = 8, V = 9;
constexpr Mask bit(int i) { return Mask{1} << i; }
constexpr Mask allB = bit(21) - 1;
constexpr Word exterior = (Word{1} << 28) - 1; // pairs on labels 0..7
void check(bool ok, const char* message) {
    if (!ok) throw std::runtime_error(message);
}

Word pairbit(int i, int j) {
    if (i > j) std::swap(i, j);
    return Word{1} << (j * (j - 1) / 2 + i);
}
Word triple(int i, int j, int k) {
    return pairbit(i, j) | pairbit(j, k) | pairbit(i, k);
}

struct Case { int c, s; Mask a; int multiplicity; };
constexpr std::array<Case, 5> cases{{
    {3,3,63,4}, {3,3,62,12}, {3,4,62,12}, {4,4,62,6}, {4,4,30,3}
}};

// Start from every labelled K5 minus a matching. Temporarily call V label 4.
// Map the four other positions to the canonical labels in every possible way.
int check_cases() {
    int index = 0;
    for (int j = 1; j < 10; ++j) for (int i = 0; i < j; ++i) {
        const Word expected = Word{1} << index++;
        check(pairbit(i,j) == expected && pairbit(j,i) == expected, "pair indexing");
    }
    std::array<int, 5> counts{};
    for (Mask holes = 0; holes < bit(10); ++holes) {
        std::array<int, 5> degree{};
        for (int j = 1; j < 5; ++j) for (int i = 0; i < j; ++i) {
            if (holes & pairbit(i,j)) { ++degree[i]; ++degree[j]; }
        }
        if (*std::max_element(degree.begin(), degree.end()) > 1) continue;
        const Mask tips = 15 & ~(holes >> 6);
        for (Mask shared = 0; shared < 16; ++shared) {
            if (tips & ~shared) continue;
            if (shared == 15 && !(holes & 63)) continue; // outside the implication
            std::array<int, 4> p{0,1,2,3};
            std::array<bool, 5> hit{};
            do {
                Mask r = 0, s = 0, a = 0;
                for (int i = 0; i < 4; ++i) {
                    if (tips & bit(p[i])) r |= bit(i);
                    if (shared & bit(p[i])) s |= bit(i);
                    for (int j = 0; j < i; ++j)
                        if (!(holes & pairbit(p[i],p[j]))) a |= Mask(pairbit(i,j));
                }
                for (unsigned k = 0; k < cases.size(); ++k) {
                    auto t = cases[k];
                    if (r == bit(t.c)-1 && s == bit(t.s)-1 && a == t.a) hit[k] = true;
                }
            } while (std::next_permutation(p.begin(), p.end()));
            check(std::count(hit.begin(), hit.end(), true) == 1, "case partition");
            for (unsigned k = 0; k < cases.size(); ++k) counts[k] += hit[k];
        }
    }
    int total = 0;
    for (unsigned k = 0; k < cases.size(); ++k) {
        check(counts[k] == cases[k].multiplicity, "case multiplicity");
        total += counts[k];
    }
    return total;
}

// The first 21 rows are the optional triples Vij in B edge order.
// Every other row is fixed. Each row is the set of its three physical pairs.
struct System {
    Case t;
    std::array<int, 4> at;
    Word A = 0;
    std::vector<Word> rows;
    std::array<Word, 7> incident{};

    explicit System(Case input) : t(input), at{0,1,2,t.s == 3 ? 7 : 3} {
        for (int i = 0; i < 7; ++i) for (int j = 0; j < 8; ++j)
            if (i != j) incident[i] |= pairbit(i,j);
        for (int j = 1; j < 7; ++j) for (int i = 0; i < j; ++i) {
            check(pairbit(i,j) == bit(int(rows.size())), "B row order");
            rows.push_back(triple(V,i,j));
        }
        for (int i = 0; i < t.c; ++i) rows.push_back(triple(U,V,i));
        for (int j = 1; j < 4; ++j) for (int i = 0; i < j; ++i) {
            if (!(t.a & pairbit(i,j))) continue;
            A |= pairbit(at[i],at[j]);
            rows.push_back(triple(U,at[i],at[j]));
        }
        check(rows.size() == 21u + t.c + std::popcount(t.a) && rows.size() < 32,
              "row domain");

        // Independently check the physical row list, including private label 7.
        Word target = t.s == 4 ? t.a : (t.a & 7) | pairbit(0,7) | pairbit(1,7) | pairbit(2,7);
        check(A == target, "A labels");
        for (int k = 2; k < 10; ++k) for (int j = 1; j < k; ++j) {
            for (int i = 0; i < j; ++i) {
                bool expected = (k == U && (target & pairbit(i,j)))
                             || (k == V && (j < 7 || (j == U && i < t.c)));
                check(std::count(rows.begin(), rows.end(), triple(i,j,k)) == int(expected),
                      "physical row list");
            }
        }
    }

    // Check an entire interval without using the search's cost or spoke tests.
    // The chosen rows must exist already at lo. Payment must hit all rows at hi.
    bool valid(Mask chosen, Word paid, Mask lo, Mask hi) const {
        if (!chosen || (chosen >> rows.size()) || (paid >> 45)) return false;
        if ((lo & ~hi) || (hi & ~allB)) return false;
        if (std::popcount(paid) > 2 * std::popcount(chosen)) return false;
        Word used = 0;
        for (int j = 0; j < int(rows.size()); ++j) {
            Word row = rows[j];
            if ((j >= 21 || (hi & bit(j))) && !(paid & row)) return false;
            if (!(chosen & bit(j))) continue;
            if (j < 21 && !(lo & bit(j))) return false;
            if ((used & row) || (row & exterior & ~paid)) return false;
            used |= row;
        }
        return true;
    }

    struct Conditions { bool tip, minimum; };
    Conditions conditions(Mask b) const {
        bool tip = false, minimum = t.c >= 2;
        for (int i = 0; i < t.c; ++i)
            tip |= 2 + std::popcount((A | b) & incident[i]) <= 7;
        for (int i = 0; i < 7; ++i)
            minimum &= std::popcount(b & incident[i]) + (i < t.c) >= 2;
        return {tip,minimum};
    }

    // Evaluate both conditions directly again for each graph lacking a witness.
    bool needs_witness(Mask b, Conditions fast) const {
        Word shadow = 0;
        std::array<int, 10> link{};
        for (int j = 0; j < int(rows.size()); ++j) {
            if (j < 21 && !(b & bit(j))) continue;
            shadow |= rows[j];
            for (int i = 0; i < V; ++i) if (rows[j] & pairbit(V,i)) ++link[i];
        }
        bool possible = false;
        for (int i = 0; i < t.c; ++i) {
            int degree = 0;
            for (int j = 0; j < 10; ++j) if (i != j && (shadow & pairbit(i,j))) ++degree;
            possible |= degree <= 7;
        }
        bool legal = link[U] >= 2;
        for (int i = 0; i < 7; ++i) legal &= link[i] >= 2;
        check(fast.tip == possible && fast.minimum == legal, "residual degree mismatch");
        return possible && legal;
    }
};

// A word groups the 64 graphs differing only in the first six B edges.
// For every newly reached graph, test interval membership before accepting it.
struct Coverage {
    std::vector<Word> seen = std::vector<Word>(bit(15));
    std::vector<unsigned char> accepted = std::vector<unsigned char>(bit(21));
    void add(Mask lo, Mask hi) {
        Word low = 0;
        for (Mask b = 0; b < 64; ++b)
            if (!(b & ~hi) && !(lo & ~b & 63)) low |= Word{1} << b;
        const Mask optional = (hi & ~lo) >> 6;
        for (Mask x = optional; ; x = (x - 1) & optional) {
            const Mask k = (lo >> 6) | x;
            Word fresh = low & ~seen[k];
            seen[k] |= low;
            for (; fresh; fresh &= fresh - 1) {
                Mask b = 64 * k + std::countr_zero(fresh);
                check(!(lo & ~b) && !(b & ~hi), "invalid interval assignment");
                accepted[b] = 1;
            }
            if (!x) break;
        }
    }
};

struct Offer { Word spokes, extra; Mask hit; };
struct Search {
    System sys;
    std::vector<Offer> offers;
    Coverage coverage;
    unsigned certificates = 0;

    explicit Search(Case t) : sys(t) {
        std::vector<Word> spokes{pairbit(U,V)};
        for (int i : sys.at) spokes.push_back(pairbit(U,i));
        for (int i = 0; i < 7; ++i) spokes.push_back(pairbit(V,i));
        check(spokes.size() == 12, "spoke domain");
        for (Mask m = 0; m < bit(12); ++m) {
            Word paid = 0, extra = 0;
            for (int i = 0; i < 12; ++i) if (m & bit(i)) paid |= spokes[i];
            bool ok = true;
            for (unsigned i = 21; i < sys.rows.size(); ++i) {
                const Word row = sys.rows[i];
                if (paid & row) continue;
                if (!(row & exterior)) ok = false; // uncovered UVi
                extra |= row & exterior;
            }
            if (!ok) continue;
            Mask hit = 0;
            for (int j = 0; j < 21; ++j) if (sys.rows[j] & paid) hit |= bit(j);
            offers.push_back({paid,extra,hit});
        }
    }

    // Enumerate subsets of rows with no repeated pair. Never branch on B.
    void pack(int start, Mask chosen, Word used) {
        if (chosen) for (auto offer : offers) {
            Word paid = (used & exterior) | offer.spokes | offer.extra;
            if (std::popcount(paid) != 2 * std::popcount(chosen)) continue;
            Mask lo = chosen & allB, hi = offer.hit | Mask(paid & allB);
            check(sys.valid(chosen,paid,lo,hi), "invalid certificate");
            ++certificates;
            coverage.add(lo,hi);
        }
        for (int i = start; i < int(sys.rows.size()); ++i)
            if (!(used & sys.rows[i])) pack(i+1, chosen | bit(i), used | sys.rows[i]);
    }

    unsigned run() {
        pack(0,0,0);
        auto t = sys.t;
        unsigned scanned = 0, candidate = 0, required = 0, uncovered = 0, failures = 0;
        for (Mask b = 0; b <= allB; ++b) {
            ++scanned;
            auto tests = sys.conditions(b);
            candidate += tests.tip;
            required += tests.tip && tests.minimum;
            if (coverage.accepted[b]) continue;
            ++uncovered;
            if (sys.needs_witness(b,tests)) {
                if (!failures) std::cerr << "first uncovered B = " << b << '\n';
                ++failures;
            }
        }
        std::cout << t.c << ' ' << t.s << ' ' << t.a << ' ' << t.multiplicity << ' '
                  << candidate << ' ' << required << ' ' << certificates << ' '
                  << uncovered << ' ' << failures << '\n';
        check(!failures, "missing reduction");
        return scanned;
    }
};

int controls() {
    System sys(cases[0]);
    auto row = [&](int i, int j, int k) {
        auto it = std::find(sys.rows.begin(),sys.rows.end(),triple(i,j,k));
        check(it != sys.rows.end(), "control row");
        return bit(int(it - sys.rows.begin()));
    };
    Mask lo = Mask(pairbit(3,4)), hi = lo | Mask(pairbit(1,4));
    Mask p = row(U,0,7) | row(U,V,2) | row(V,3,4);
    Word q = pairbit(0,7) | pairbit(U,1) | pairbit(U,2) | pairbit(U,V)
           | pairbit(3,4) | pairbit(V,4);
    check(sys.valid(p,q,lo,hi), "positive control");
    int rejected = 0;
    auto reject = [&](bool accepted, const char* message) {
        check(!accepted, message);
        ++rejected;
    };
    reject(sys.valid(0,0,lo,hi), "empty packing");
    reject(sys.valid(p,q,0,hi), "absent packed row");
    reject(sys.valid(p,q^lo,lo,hi), "unpaid exterior base");
    reject(sys.valid(p,q|pairbit(U,0),lo,hi), "over budget");
    reject(sys.valid(p,q^pairbit(U,1),lo,hi), "unhit fixed row");
    reject(sys.valid(p,q,lo,hi|Mask(pairbit(0,3))), "private labels 7 and 3 conflated");
    reject(sys.valid(p|row(V,1,4),q|hi,hi,hi), "repeated spoke");
    Mask repeated = row(U,0,1) | row(V,0,1) | row(U,V,2);
    Word payment = pairbit(0,1) | pairbit(U,2) | pairbit(U,7) | pairbit(U,V);
    reject(sys.valid(repeated,payment,1,1), "repeated exterior pair");
    reject(sys.valid(p|bit(31),q,lo,hi), "row out of range");
    reject(sys.valid(p,q,lo,hi|bit(21)), "B out of range");
    reject(sys.valid(p,(q^pairbit(V,4))|(Word{1}<<45),lo,lo), "pair out of range");
    reject(sys.valid(p,q,hi,lo), "inverted interval");

    // Withhold the witness at a tip of forced degree exactly seven.
    Mask eight = allB ^ Mask(pairbit(0,4)), seven = eight ^ Mask(pairbit(0,5));
    reject(!sys.needs_witness(seven,sys.conditions(seven)), "lost required graph");
    reject(sys.needs_witness(eight,sys.conditions(eight)), "private neighbour forgotten");
    reject(sys.needs_witness(0,sys.conditions(0)), "link degree below two");
    return rejected;
}
} // namespace

int main() try {
    const int labelled = check_cases(), rejected = controls();
    unsigned scanned = 0;
    std::cout << "c s A labelled tip both certificates unmarked failures\n";
    for (auto t : cases) scanned += Search(t).run();
    check(scanned == 5 * bit(21), "graph census");
    std::cout << "PASS " << scanned << " masks, " << labelled << " labelled configurations, "
              << rejected << " negative controls\n";
} catch (const std::exception& e) {
    std::cerr << "FAIL " << e.what() << '\n';
    return 1;
}
