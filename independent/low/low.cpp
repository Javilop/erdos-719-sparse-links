// Independent finite check of Claim 6 in n9gn5a. Uses only the C++20 library.
#include <algorithm>
#include <array>
#include <bit>
#include <cstdint>
#include <iostream>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

using Mask = std::uint64_t;
using std::array;
using std::popcount;
using std::string;
using std::vector;
using std::to_string;

constexpr int v = 8, y = 9, z = 10;
constexpr Mask bit(int i) { return Mask{1} << i; }
constexpr Mask pairs(int n) { return bit(n * (n - 1) / 2) - 1; }
// S is the mask of all possible central bases. Outside excludes all centres.
constexpr Mask S = pairs(6), outside = pairs(8);
constexpr int graphs = 1 << 15;
constexpr Mask edge(int a, int b) {
    if (a > b) std::swap(a, b);
    return bit(b * (b - 1) / 2 + a);
}

void require(bool ok, const char* message) {
    if (!ok) throw std::runtime_error(message);
}

Mask take(Mask& m) {
    Mask b = m & -m;
    m ^= b;
    return b;
}

Mask clique(Mask vertices) {
    Mask result = 0;
    for (int j = 0; j <= z; ++j)
        for (int i = 0; i < j; ++i)
            if ((vertices & bit(i)) && (vertices & bit(j))) result |= edge(i,j);
    return result;
}

Mask spokes(int centre, Mask vertices) {
    Mask result = 0;
    while (vertices) result |= edge(centre, std::countr_zero(take(vertices)));
    return result;
}

struct Placement {
    Mask a, b; // The full links at y and z, with v included.
    string name() const { return "L_y=" + to_string(a) + " L_z=" + to_string(b); }
};

struct Witness {
    Mask a, b, m; // Pairs opposite y, z and v in the selected triples.
    Mask pay;
};

// Verification uses literal triples on the original labels. The packing must
// already exist at lower and the payments must meet every row at upper.
void check(Placement p, Mask lower, Mask upper, Witness w) {
    require(!(upper & ~S) && !(lower & ~upper), "invalid graph interval");
    require(!(w.pay & ~pairs(11)), "unknown paid pair");
    require(!((p.a | p.b) & ~pairs(9)), "unknown low link edge");
    Mask used = 0;
    int count = 0;
    auto scan = [&](int centre, Mask link, Mask chosen) {
        require(!(chosen & ~link), "packed triple absent");
        for (int j = 1; j <= v; ++j) for (int i = 0; i < j; ++i) {
            Mask base = edge(i,j);
            if (!(link & base)) continue;
            require(j < centre, "repeated or unordered centre");
            Mask row = base | edge(i,centre) | edge(j,centre);
            require((w.pay & row) != 0, "unpaid local triple");
            if (chosen & base) {
                require(!(used & row), "packing repeats a pair");
                used |= row;
                ++count;
            }
        }
    };
    require(!(w.m & ~lower), "central packing absent at lower endpoint");
    scan(y,p.a,w.a);
    scan(z,p.b,w.b);
    scan(v,upper,w.m);
    require(count > 0, "empty packing");
    require(!(used & outside & ~w.pay), "unpaid exterior base");
    require(popcount(w.pay) <= 2 * count, "budget exceeded");
}

struct Partition {
    array<unsigned char, graphs> seen{};
    int cubes = 0;
    void put(Mask lo, Mask hi) {
        require(!(lo & ~hi) && !(hi & ~S), "bad partition bounds");
        Mask optional = hi ^ lo;
        for (Mask t = optional; ; t = (t-1) & optional) {
            if (seen[lo | t]) throw std::runtime_error("graph counted twice " + to_string(lo | t));
            seen[lo | t] = 1;
            if (t == 0) break;
        }
        ++cubes;
    }
    void finish() const {
        for (int k = 0; k < graphs; ++k)
            if (seen[k] != 1) throw std::runtime_error("uncovered graph " + to_string(k));
    }
};

// Generate all matchings, including the empty matching, by increasing edge index.
struct Matching { Mask bases, ends; };
void extend(vector<Matching>& out, Mask allowed, Matching m) {
    out.push_back(m);
    while (allowed) {
        Mask e = take(allowed);
        int k = std::countr_zero(e), j = 1;
        while (k >= j) k -= j++;
        Mask ends = bit(k) | bit(j);
        if (!(m.ends & ends)) extend(out, allowed, {m.bases | e,m.ends | ends});
    }
}
vector<Matching> matchings(Mask link) {
    vector<Matching> out;
    extend(out, link, {0,0});
    std::stable_sort(out.begin(),out.end(),[](Matching a,Matching b) {
        return popcount(a.bases) > popcount(b.bases);
    });
    return out;
}

// At v, the bit of T is present if the spokes to T hit the specified graph.
struct Central {
    vector<Matching> pack = matchings(S);
    array<Mask,graphs> covers{};
    array<Mask,64> pay{};
    Central() {
        for (int t = 0; t < 64; ++t) {
            pay[t] = spokes(v,t);
            Mask avoid = clique(63 ^ t);
            for (int k = 0; k < graphs; ++k) if (!(k & avoid)) covers[k] |= bit(t);
        }
    }
};

// All 32 or 64 spoke subsets at a low centre are indexed by increasing
// cardinality. A bit represents one subset, so AND imposes both constraints.
struct Low {
    vector<Matching> pack;
    array<Mask,64> pay{}, tips{};
    array<Mask,28> hit{};
    Mask plain;
    Low(int centre, Mask link, const Central& c) : pack(matchings(link)), plain(link & outside) {
        Mask neighbours = 0;
        for (int i = 0; i < v; ++i) for (int j = i+1; j <= v; ++j)
            if (link & edge(i,j)) neighbours |= bit(i) | bit(j);
        require(popcount(neighbours) == 5 || popcount(neighbours) == 6, "invalid low degree");
        int idx = 0;
        for (int size = 0; size <= 6; ++size)
            for (int subset = 0; subset < 512; ++subset) {
                if ((subset & ~neighbours) || popcount(unsigned(subset)) != size) continue;
                pay[idx] = spokes(centre,subset);
                Mask missed = clique(neighbours ^ subset) & link;
                for (int t = 0; t < 64; ++t)
                    if (!(missed & ~outside & ~c.pay[t])) tips[t] |= bit(idx);
                for (int e = 0; e < 28; ++e)
                    if (!(missed & bit(e))) hit[e] |= bit(idx);
                ++idx;
            }
    }
    Mask choices(Mask paid) const {
        Mask residual = plain & ~paid, possible = ~Mask{0};
        while (residual) possible &= hit[std::countr_zero(take(residual))];
        return possible;
    }
};

struct Search {
    Placement p;
    const Central& c;
    Low a,b;
    Partition parts;
    Search(Placement q,const Central& central) : p(q), c(central), a(y,q.a,c), b(z,q.b,c) {}

    bool find(Mask upper, Mask required, Witness& answer) const {
        for (int fresh = 0; fresh <= 3; ++fresh) for (Matching m : c.pack) {
            if ((m.bases & ~upper) || popcount(m.bases & ~required) != fresh) continue;
            Mask conflict = m.bases | spokes(v,m.ends);
            for (Matching x : a.pack) {
                if (x.bases & conflict) continue;
                for (Matching h : b.pack) {
                    if (h.bases & (conflict | x.bases)) continue;
                    Mask exterior = (m.bases | x.bases | h.bases) & outside;
                    int budget = 2 * (popcount(m.bases) + popcount(x.bases) + popcount(h.bases))
                               - popcount(exterior);
                    if (budget <= 0) continue;
                    Mask ca = a.choices(exterior), cb = b.choices(exterior);
                    Mask ts = c.covers[upper & ~exterior];
                    while (ts) {
                        int t = std::countr_zero(take(ts));
                        Mask choicesA = ca & a.tips[t], choicesB = cb & b.tips[t];
                        require(choicesA && choicesB, "full spoke set missing");
                        Mask left = a.pay[std::countr_zero(choicesA)];
                        Mask right = b.pay[std::countr_zero(choicesB)];
                        if (popcount(unsigned(t)) + popcount(left) + popcount(right) <= budget) {
                            answer = {x.bases,h.bases,m.bases,exterior | c.pay[t] | left | right};
                            return true;
                        }
                    }
                }
            }
        }
        return false;
    }

    void split(Mask lo, Mask hi) {
        Witness w{};
        if (!find(hi,lo,w)) throw std::runtime_error("no witness at graph " + to_string(hi));
        try {
            check(p, lo | w.m, hi, w);
        } catch (const std::exception& ex) {
            throw std::runtime_error("graph " + to_string(hi) + " " + ex.what());
        }
        parts.put(lo | w.m, hi);
        // Order the new mandatory edges. Recurse on the first one missing.
        Mask extra = w.m & ~lo;
        while (extra) {
            Mask e = take(extra);
            split(lo,hi ^ e);
            lo |= e;
        }
    }
};

// Retain one ordered pair of tip sets per choice of sizes and overlap.
vector<Mask> extras(int d, Mask r, bool firstOutside) {
    if (d == 1 + popcount(r)) return {0};
    vector<Mask> result;
    for (int j = 0; j <= 6 + int(firstOutside); ++j)
        if (!(r & bit(j))) result.push_back(bit(j));
    return result;
}

template<class Visit>
void placements(int d, int e, Visit visit) {
    bool seen[7][7][7]{};
    for (Mask r = 0; r < 64; ++r) for (Mask s = 0; s < 64; ++s) {
        int i = popcount(r), j = popcount(s), h = popcount(r & s);
        if (i < d-2 || i > d-1 || j < e-2 || j > e-1 || (d == e && i > j)) continue;
        if (seen[i][j][h]) continue;
        seen[i][j][h] = true;
        for (Mask a : extras(d,r,false)) for (Mask b : extras(e,s,a == bit(6))) {
            Mask left = clique(r | a) | spokes(v,r);
            Mask right = clique(s | b) | spokes(v,s);
            for (Matching f : matchings(clique(r))) for (Matching g : matchings(clique(s)))
                visit(Placement{left ^ f.bases, right ^ g.bases});
        }
    }
}

// Independently recover the support and tips. Test that all deletions in the
// FULL link, including the possible edge incident to v, form a matching.
struct Shape { Mask tips, extra; };
Shape recover(int degree, Mask link) {
    require(!(link & ~pairs(9)), "edge outside a low link");
    Mask support = 0, tips = 0;
    for (int j = 1; j <= v; ++j) for (int i = 0; i < j; ++i)
        if (link & edge(i,j)) {
            support |= bit(i) | bit(j);
            if (j == v) tips |= bit(i);
        }
    require(popcount(support) == degree && (support & bit(v)), "wrong support");
    Mask deleted = clique(support) ^ link;
    for (int j = 0; j <= v; ++j) {
        int n = 0;
        for (int i = 0; i <= v; ++i) if (i != j && (deleted & edge(i,j))) ++n;
        require(n <= 1, "deletions do not form a matching");
    }
    require(tips < 64, "tip outside S");
    return {tips,support & ~(tips | bit(v))};
}

void validate(int d, int e, Placement p) {
    Shape a = recover(d,p.a), b = recover(e,p.b);
    int i = popcount(a.tips), j = popcount(b.tips), h = popcount(a.tips & b.tips);
    require(d < e || i <= j, "low centres out of order");
    require(a.tips == bit(i)-1 && b.tips == ((bit(h)-1) | ((bit(j-h)-1) << i)),
            "wrong representative of tip sets");
    require(a.extra != bit(7) && (b.extra != bit(7) || a.extra == bit(6)),
            "wrong representative of outside extras");
}

int matchingCount(int n) {
    if (n <= 1) return 1;
    return matchingCount(n-1) + (n-1)*matchingCount(n-2);
}

int expected(int d, int e) {
    int count = 0;
    for (int r = d-2; r <= d-1; ++r) for (int s = e-2; s <= e-1; ++s) {
        if (d == e && r > s) continue;
        int overlaps = std::min(r,s) - std::max(0,r+s-6) + 1;
        int a = d-1-r, b = e-1-s;
        int positions = (1+a*(6-r)) * (1+b*(6-s)) + a*b;
        count += overlaps * positions * matchingCount(r) * matchingCount(s);
    }
    return count;
}

void controls() {
    int rejected = 0;
    auto bad = [&](string why, auto run) {
        try {
            run();
        } catch (const std::runtime_error& ex) {
            if (why != ex.what()) throw;
            ++rejected;
            return;
        }
        throw std::runtime_error("control accepted for " + why);
    };
    Mask a = edge(0,1), b = edge(0,2), m = edge(1,2), t = edge(0,v);
    Placement p{a,b};
    Witness w{a,b,m,a | b | m};
    check(p,m,m,w);
    bad("empty packing", [&] { check(p,m,m,{0,0,0,w.pay}); });
    bad("packed triple absent", [&] { check(p,m,m,{m,b,m,w.pay}); });
    bad("central packing absent at lower endpoint", [&] { check(p,0,m,w); });
    bad("packing repeats a pair", [&] { check({a,a},m,m,{a,a,m,w.pay}); });
    bad("packing repeats a pair", [&] { check({t,t},0,0,{t,t,0,t}); });
    bad("packing repeats a pair", [&] { check({t,b},a,a,{t,b,a,t|b|a}); });
    bad("unpaid local triple", [&] { check({a|t,b},m,m,w); });
    bad("unpaid local triple", [&] { check(p,m,m|edge(3,4),w); });
    bad("unpaid exterior base", [&] { check(p,m,m,{a,b,m,b|m|edge(0,y)}); });
    bad("budget exceeded", [&] { check(p,m,m,{a,b,m,w.pay | spokes(y,15)}); });
    bad("graph counted twice 0", [] { Partition q; q.put(0,1); q.put(0,0); });
    bad("uncovered graph 0", [] { Partition{}.finish(); });
    bad("deletions do not form a matching", [&] { recover(5,clique(15|bit(v)) ^ a ^ b); });
    std::cout << "negative controls rejected=" << rejected << '\n';
}

int main() try {
    controls();
    Central c;
    int total = 0, cubes = 0, largest = 0;
    for (int d = 5; d <= 6; ++d) for (int e = d; e <= 6; ++e) {
        std::set<std::pair<Mask,Mask>> unique;
        int blocks = 0;
        placements(d,e,[&](Placement p) {
            try {
                validate(d,e,p);
                require(unique.emplace(p.a,p.b).second, "duplicate placement");
                Search s(p,c);
                s.split(0,S);
                s.parts.finish();
                largest = std::max(largest,s.parts.cubes);
                blocks += s.parts.cubes;
            } catch (const std::exception& ex) {
                throw std::runtime_error(p.name() + " " + ex.what());
            }
        });
        int n = int(unique.size());
        require(n == expected(d,e), "placements disagree with independent count");
        total += n;
        cubes += blocks;
        std::cout << d << "," << e << " placements=" << n << " graphs=" << Mask(n)*graphs
                  << " blocks=" << blocks << '\n';
    }
    require(total == 11592, "placement count mismatch");
    std::cout << "blocks=" << cubes << " maximum_per_placement=" << largest << '\n';
    std::cout << "verified " << total << " x " << graphs << " = " << Mask(total)*graphs << '\n';
    return 0;
} catch (const std::exception& ex) {
    std::cerr << "FAIL " << ex.what() << '\n';
    return 1;
}
