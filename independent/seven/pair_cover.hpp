#ifndef SEVEN_PAIR_COVER_HPP
#define SEVEN_PAIR_COVER_HPP

#include <array>
#include <bit>
#include <stdexcept>
#include <vector>

// The centres have six noncentral positions each. Only labels below s
// are identified between their sides. The first c of them are tips.
namespace seven {
namespace detail {
using Mask = unsigned;

constexpr Mask first(unsigned n) { return (1u << n) - 1; }
constexpr unsigned pairs(unsigned n) { return n * (n - 1) / 2; }
constexpr Mask edge(unsigned i, unsigned j) {
    return 1u << (i < j ? pairs(j) + i : pairs(i) + j);
}

struct Matching {
    Mask edges, ends;
    int size;
};

struct TinyGraphs {
    static constexpr unsigned limit = 1u << 15;
    std::array<Mask, 64> induced{};
    std::array<Mask, limit> cover{};
    std::array<int, limit> beta{};
    std::array<std::vector<Matching>, limit> choices;

    TinyGraphs() {
        for (Mask w = 0; w < 64; ++w)
            for (unsigned j = 1; j < 6; ++j)
                for (unsigned i = 0; i < j; ++i)
                    if ((w >> i & 1) && (w >> j & 1)) induced[w] |= edge(i,j);

        // A vertex cover chooses at least one endpoint of the first edge.
        // Build a minimum one for each graph using smaller masks.
        std::array<Mask, limit> endpoints{};
        for (unsigned j = 1; j < 6; ++j)
            for (unsigned i = 0; i < j; ++i)
                endpoints[edge(i,j)] = (1u << i) | (1u << j);
        std::vector<Matching> all{{0,0,0}};
        for (Mask g = 1; g < limit; ++g) {
            Mask e = g & -g;
            Mask a = endpoints[e] & -endpoints[e], b = endpoints[e] ^ a;
            Mask u = g & induced[63 ^ a], v = g & induced[63 ^ b];
            cover[g] = beta[u] <= beta[v] ? a | cover[u] : b | cover[v];
            beta[g] = std::popcount(cover[g]);
            endpoints[g] = endpoints[e] | endpoints[g ^ e];
            int k = std::popcount(g);
            if (std::popcount(endpoints[g]) == 2*k)
                all.push_back({g,endpoints[g],k});
        }
        if (all.size() != 76) throw std::logic_error("wrong number of matchings on six positions");
        for (int k = 3; k >= 0; --k)
            for (auto m : all)
                if (m.size == k)
                    for (Mask g = m.edges; g < limit; g = (g+1) | m.edges)
                        choices[g].push_back(m);
    }
};

// Check the witness separately as triples on physical labels.
// Centres are 0 and 1. Left labels are 2..7, right private labels start at 8.
inline void check(Mask A, Mask B, unsigned c, unsigned s,
                  Mask M, Mask N, Mask tip, Mask extra,
                  Mask left, Mask right, bool centres) {
    if ((M & ~A) || (N & ~B) || (tip & ~first(c)) || std::popcount(tip) > 1)
        throw std::logic_error("packed triple absent from two stars");
    std::array<Mask, 14> paid{}, used{};
    int cost = 0, packed = 0;
    auto buy = [&](unsigned p, unsigned q) {
        if (p == q) throw std::logic_error("loop in paid pairs");
        if (!(paid[p] >> q & 1)) ++cost;
        paid[p] |= 1u << q;
        paid[q] |= 1u << p;
    };
    auto use = [&](unsigned p, unsigned q) {
        if (p == q || (used[p] >> q & 1))
            throw std::logic_error("packing repeats a pair");
        used[p] |= 1u << q;
        used[q] |= 1u << p;
    };
    auto pack = [&](unsigned p, unsigned q, unsigned r) {
        use(p,q);
        use(q,r);
        use(p,r);
        ++packed;
    };
    auto hit = [&](unsigned p, unsigned q, unsigned r) {
        if (!((paid[p] >> q | paid[p] >> r | paid[q] >> r) & 1))
            throw std::logic_error("uncovered triple in a two-centre certificate");
    };
    auto x = [](unsigned i) { return 2+i; };
    auto y = [s](unsigned i) { return i < s ? 2+i : 8+(i-s); };
    if (centres) buy(0,1);
    if (tip) pack(0,1,x(std::countr_zero(tip)));
    for (unsigned j = 0; j < 6; ++j) {
        if (left >> j & 1) buy(0,x(j));
        if (right >> j & 1) buy(1,y(j));
        for (unsigned i = 0; i < j; ++i) {
            Mask e = edge(i,j);
            if (M & e) pack(0,x(i),x(j));
            if (N & e) pack(1,y(i),y(j));
            if ((M | extra) & e) buy(x(i),x(j));
            if (N & e) buy(y(i),y(j));
        }
    }
    if (!packed || cost > 2*packed)
        throw std::logic_error("invalid two-centre budget or empty packing");
    for (unsigned i = 2; i < used.size(); ++i)
        if (used[i] & ~paid[i] & ~3u)
            throw std::logic_error("unpaid exterior base");
    for (unsigned j = 0; j < 6; ++j) {
        if (j < c) hit(0,1,x(j));
        for (unsigned i = 0; i < j; ++i) {
            if (A & edge(i,j)) hit(0,x(i),x(j));
            if (B & edge(i,j)) hit(1,y(i),y(j));
        }
    }
}
} // namespace detail

inline bool reducible(unsigned A, unsigned B, unsigned c, unsigned s) {
    using namespace detail;
    if (A >= TinyGraphs::limit || B >= TinyGraphs::limit || c > s || s > 6)
        throw std::invalid_argument("invalid pair of six-position graphs or shared block");
    static const TinyGraphs t;
    const Mask shared = first(pairs(s)), tips = first(c);
    for (auto m : t.choices[A]) {
        for (auto n : t.choices[B]) {
            if (m.edges & n.edges & shared) continue;
            Mask free = tips & ~(m.ends | n.ends);
            Mask tip = free & -free;
            int budget = m.size + n.size + 2*(tip != 0);
            if (!budget) continue;
            Mask G = A & ~(m.edges | (shared & n.edges));
            Mask H = B & ~(n.edges | (shared & m.edges));
            // Extending either matching with an unused base while keeping
            // the chosen tip adds a row and pays one extra exterior base.
            // Every previous cover still fits the enlarged budget.
            if ((G & t.induced[63 ^ (m.ends | tip)]) ||
                (H & t.induced[63 ^ (n.ends | tip)])) continue;
            if (t.beta[G] + t.beta[H & ~(shared & G)] > budget) continue;
            // Enumerate the left spokes that are actually paid. Any unpaid
            // left edge not hit by them must be bought. Its cost can always
            // be replaced by a left spoke if it is absent on the right.
            for (Mask left = 0; left < 64; ++left) {
                int k = std::popcount(left);
                if (k + t.beta[H] > budget) continue;
                Mask extra = G & t.induced[63 ^ left];
                if (extra & ~(shared & H)) continue;
                int rest = budget - k - std::popcount(extra);
                Mask K = H & ~extra;
                if (t.beta[K] > rest) continue;
                Mask Y = tips & ~left;
                bool centres = t.beta[K] < rest;
                Mask right = centres ? t.cover[K] : Y | t.cover[K & t.induced[63 ^ Y]];
                if (std::popcount(right) + centres > rest) continue;
                check(A,B,c,s,m.edges,n.edges,tip,extra,left,right,centres);
                return true;
            }
        }
    }
    return false;
}
} // namespace seven
#endif
