#include "pair_cover.hpp"

#include <algorithm>
#include <array>
#include <bit>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <map>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
using Mask = unsigned;
using MarkSets = std::uint64_t;
using seven::detail::first;
using seven::detail::edge;
using seven::detail::pairs;
constexpr Mask all = first(21);
constexpr Mask points = first(7);
constexpr Mask sixGraph = first(15);

void demand(bool test, const std::string& message) {
    if (!test) throw std::runtime_error(message);
}

Mask neighbors(Mask graph, unsigned v) {
    Mask result = 0;
    for (unsigned w = 0; w < 7; ++w)
        if (w != v && (graph & edge(v,w))) result |= 1u << w;
    return result;
}

Mask clique(Mask vertices) {
    Mask g = 0;
    for (unsigned j = 1; j < 7; ++j)
        for (unsigned i = 0; i < j; ++i)
            if ((vertices >> i & 1) && (vertices >> j & 1)) g |= edge(i,j);
    return g;
}

// Decide the least remaining point once, either as unmatched or by its mate.
template<class Callback>
void matchings(Mask remaining, Mask used, Mask edges, Callback &visit) {
    if (!remaining) {
        if (edges) visit(used,edges);
        return;
    }
    unsigned i = std::countr_zero(remaining);
    remaining ^= 1u << i;
    matchings(remaining,used,edges,visit);
    for (Mask q = remaining; q; q &= q-1) {
        unsigned j = std::countr_zero(q);
        matchings(remaining ^ (1u << j), used | (1u << i) | (1u << j),
                  edges | edge(i,j), visit);
    }
}

using Good = std::vector<Mask>;
Good stars() {
    std::vector<unsigned char> removed(all+1);
    std::array<Mask, 128> complete{};
    for (Mask z = 0; z <= points; ++z) complete[z] = clique(z);
    unsigned intervals = 0;
    auto visit = [&](Mask ends, Mask m) {
        for (Mask z = 0; z <= points; ++z) {
            if (std::popcount(z) != std::popcount(m)) continue;
            ++intervals;
            Mask optional = ((all ^ complete[points ^ z]) | complete[points ^ ends]) & ~m;
            // Each graph hit this way contains m. Additional edges either
            // meet z or avoid the ends of m.
            for (Mask s = optional; ; s = (s-1) & optional) {
                removed[m | s] = 1;
                if (!s) break;
            }
        }
    };
    matchings(points,0,0,visit);
    demand(intervals == 6027, "unexpected count of star intervals");
    Good good;
    std::array<unsigned, 8> counts{};
    for (Mask g = 1; g <= all; ++g) {
        if (removed[g]) continue;
        Mask support = 0;
        for (unsigned i = 0; i < 7; ++i)
            if (neighbors(g,i)) support |= 1u << i;
        ++counts[std::popcount(support)];
        if (support == points) good.push_back(g);
        else {
            Mask missing = complete[support] & ~g;
            for (unsigned i = 0; i < 7; ++i)
                demand(std::popcount(neighbors(missing,i)) <= 1,
                       "a small surviving link is not a clique minus a matching");
        }
    }
    demand(counts == std::array<unsigned,8>{0,0,0,0,0,546,532,160241},
           "unexpected star survivors by support");
    std::cerr << "star intervals " << intervals << ", support 5..7 "
              << counts[5] << ' ' << counts[6] << ' ' << counts[7] << '\n';
    return good;
}

struct Permutation {
    std::array<Mask,21> images{};
    explicit Permutation(const std::array<unsigned,7>& p) {
        for (unsigned j = 1; j < 7; ++j)
            for (unsigned i = 0; i < j; ++i)
                images[pairs(j)+i] = edge(p[i],p[j]);
    }
    Mask operator()(Mask g) const {
        Mask h = 0;
        for (; g; g &= g-1) h |= images[std::countr_zero(g)];
        return h;
    }
};

struct Orbit { Mask L, X; };
std::vector<Orbit> quotient(const Good& good) {
    std::array<unsigned,7> p{0,1,2,3,4,5,6};
    std::vector<Permutation> permutations;
    do { permutations.emplace_back(p); } while (std::next_permutation(p.begin(),p.end()));
    demand(permutations.size()==5040, "missing relabellings on seven points");

    // Both scans are increasing, so the first visit is the minimum integer.
    // 0 is absent, 1 unseen and 2 visited in a previous orbit.
    std::vector<unsigned char> state(all+1);
    for (Mask g : good) state[g] = 1;
    std::vector<Mask> seenAt(all+1);
    std::vector<Orbit> result;
    unsigned types = 0;
    for (Mask L : good) {
        if (state[L] == 2) continue;
        ++types;
        std::vector<const Permutation*> stabilizer;
        unsigned orbitLength = 0;
        for (const auto& perm : permutations) {
            Mask image = perm(L);
            if (image < L || !state[image])
                throw std::logic_error("good links fail permutation closure or minimum check");
            orbitLength += state[image] == 1;
            state[image] = 2;
            if (image == L) stabilizer.push_back(&perm);
        }
        demand(orbitLength * stabilizer.size() == permutations.size(),
               "link orbit and stabilizer sizes disagree");
        for (Mask X = L; X <= all; X = (X+1) | L) {
            if (seenAt[X] == L) continue;
            unsigned universal = 0;
            for (unsigned i = 0; i < 7; ++i) universal += std::popcount(neighbors(X,i)) == 6;
            if (universal > 4) continue;
            for (auto perm : stabilizer) {
                Mask image = (*perm)(X);
                if (image < X || (image & L) != L)
                    throw std::logic_error("invalid representative of a shadow orbit");
                seenAt[image] = L;
            }
            result.push_back({L,X});
        }
    }
    std::cerr << "link types " << types << ", pair orbits " << result.size() << '\n';
    demand(types == 109 && result.size() == 6237, "unexpected orbit counts");
    return result;
}

struct Side {
    unsigned y, c, s;
    std::array<unsigned,6> old{};
    std::array<int,6> room{};
    std::array<Mask,6> freshEdges{};
    Mask A = 0, onShared = 0;
    explicit Side(Orbit o, unsigned center) : y(center) {
        Mask R = neighbors(o.L,y), S = neighbors(o.X,y);
        c = std::popcount(R);
        s = std::popcount(S);
        unsigned next = 0;
        for (Mask block : {R, S & ~R, points & ~(S | (1u << y))})
            for (unsigned i = 0; i < 7; ++i)
                if (block >> i & 1) old[next++] = i;
        demand(next == 6 && 2 <= c && c <= s && s <= 6, "invalid split at a seven");
        for (unsigned j = 0; j < 6; ++j) {
            for (unsigned i = 0; i < j; ++i) {
                Mask e = edge(old[i],old[j]);
                if (o.L & e) A |= edge(i,j);
                if (j < s && (o.X & e)) onShared |= edge(i,j);
            }
            if (j < s) {
                // y already occurs in X. Only x and the fresh neighbors
                // have to be added to the degree in X.
                room[j] = 6 - std::popcount(neighbors(o.X,old[j])) - (s == 6);
                for (unsigned k = s; k < 6; ++k) freshEdges[j] |= edge(j,k);
            }
        }
    }
    std::string labels() const {
        std::string word;
        for (unsigned i = 0; i < s; ++i) word += char('0'+old[i]);
        return word;
    }
    Mask required(Mask B) const {
        Mask must = 0;
        for (unsigned i = 0; i < s; ++i)
            if (std::popcount(B & freshEdges[i]) > room[i]) must |= 1u << old[i];
        return must;
    }
};

class Lists {
    // Each bit in a MarkSets value represents one of the 35 choices of H.
    std::array<MarkSets,128> containing{};
    std::vector<Mask> marks;
    std::array<std::vector<Mask>,7> options;
    // For a fixed A,c,s all physical pair tests have the same normalized
    // labels. Only the degree and shadow tests depend on X or the marks.
    std::map<std::array<unsigned,3>, std::vector<unsigned char>> memo;
    std::ostream* survivors;
    std::uint64_t tests = 0, reductions = 0;
    unsigned groups = 0, active = 0, entries = 0, lists = 0;

    // First pass asks only for existence for each relevant mark set.
    // The second pass visits every compatible B for each surviving list.
    template<class Callback>
    MarkSets scan(const Side& side, MarkSets requested, bool exhaustive, Callback report) {
        if (!requested) return 0;
        const auto& candidates = options[side.c];
        auto& table = memo[{side.A,side.c,side.s}];
        if (table.empty()) table.resize(candidates.size());
        Mask forbidden = first(pairs(side.s)) & ~side.onShared;
        MarkSets found = 0;
        for (std::size_t k = 0; k < candidates.size(); ++k) {
            Mask B = candidates[k];
            if ((B & forbidden) || table[k] == 2) continue;
            MarkSets eligible = requested & containing[side.required(B)];
            if (!eligible || (!exhaustive && !(eligible & ~found))) continue;
            if (!table[k]) {
                ++tests;
                bool success = seven::reducible(side.A,B,side.c,side.s);
                reductions += success;
                table[k] = success ? 2 : 1;
                if (success) continue;
                if (survivors)
                    *survivors << side.A << ' ' << B << ' ' << side.c << ' ' << side.s << '\n';
            }
            found |= eligible;
            if (exhaustive) report(B);
            else if (found == requested) break;
        }
        return found;
    }

public:
    Lists(const Good& good, std::ostream* out) : survivors(out) {
        for (Mask H = 0; H <= points; ++H) {
            if (std::popcount(H) != 3) continue;
            for (Mask q = 0; q <= points; ++q)
                if (!(q & ~H)) containing[q] |= MarkSets(1) << marks.size();
            marks.push_back(H);
        }
        demand(marks.size() == 35, "wrong number of mark sets");
        for (Mask g : good) {
            Mask tips = g >> 15;
            unsigned c = std::popcount(tips);
            if (tips == first(c)) options[c].push_back(g & sixGraph);
        }
        std::cerr << "B counts by c";
        for (unsigned c = 2; c <= 6; ++c) std::cerr << ' ' << options[c].size();
        std::cerr << '\n';
    }

    void process(Orbit o) {
        MarkSets live = containing[0];
        for (unsigned y = 0; y < 7; ++y) {
            MarkSets marked = containing[1u << y];
            MarkSets passed = scan(Side(o,y),live & ~marked,false,[](Mask){});
            live &= marked | passed;
            if (!live) return;
        }
        ++active;
        for (; live; live &= live-1) {
            Mask H = marks[std::countr_zero(live)];
            ++groups;
            std::cout << "group " << o.L << ' ' << o.X << ' ' << H << '\n';
            for (unsigned y = 0; y < 7; ++y) {
                if (H >> y & 1) continue;
                Side side(o,y);
                std::string shared = side.labels();
                ++lists;
                MarkSets bit = live & -live;
                auto emit = [&](Mask B) {
                    ++entries;
                    std::cout << "link " << y << ' ' << shared << ' ' << B << '\n';
                };
                demand(scan(side,bit,true,emit) == bit, "empty list for a claimed marking");
            }
        }
    }

    void finish() const {
        std::cerr << "pair tests " << tests << ", checked reductions " << reductions
                  << ", cached first sides " << memo.size() << '\n'
                  << "orbits with markings " << active << ", markings " << groups
                  << ", lists " << lists << ", entries " << entries << '\n';
        demand(active == 70 && groups == 106 && lists == 424 && entries == 39293,
               "incorrect totals for orbits, markings, lists or entries");
        demand(tests == 2746109 && reductions == 2721839,
               "the normalized pair search changed");
    }
};
} // namespace

int main(int argc, char** argv) try {
    std::string masksPath, casesPath;
    bool only = false;
    const std::string usage =
        "usage: seven [--good PATH] [--survivors PATH] or seven --only-good PATH";
    for (int i = 1; i < argc; i += 2) {
        demand(i+1 < argc && argv[i+1][0], usage);
        std::string flag = argv[i];
        if (flag == "--good" && masksPath.empty()) masksPath = argv[i+1];
        else if (flag == "--only-good" && argc == 3) {
            masksPath = argv[i+1];
            only = true;
        } else if (flag == "--survivors" && casesPath.empty()) casesPath = argv[i+1];
        else throw std::invalid_argument(usage);
    }
    demand(casesPath.empty() || casesPath != masksPath, "use distinct output paths");
    Good good = stars();
    if (!masksPath.empty()) {
        std::ofstream out(masksPath);
        demand(out.is_open(), "cannot open the output for good masks");
        for (Mask g : good) out << g << '\n';
        out.close();
        demand(bool(out), "failed while writing good masks");
    }
    if (!only) {
        std::ofstream cases;
        if (!casesPath.empty()) {
            cases.open(casesPath);
            demand(cases.is_open(), "cannot open the output for surviving pairs");
        }
        auto orbits = quotient(good);
        Lists lists(good,cases.is_open() ? &cases : nullptr);
        for (Orbit o : orbits) lists.process(o);
        lists.finish();
        if (cases.is_open()) {
            cases.close();
            demand(bool(cases), "failed while writing surviving pairs");
        }
        std::cout.flush();
        demand(bool(std::cout), "failed while writing groups");
    }
    return 0;
} catch (const std::exception& e) {
    std::cerr << "seven failed: " << e.what() << '\n';
    return 1;
}
