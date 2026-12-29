// Optional exhaustive audit of the pairs for which the main search found
// no certificate. This program does not include the generator's headers.
#include <array>
#include <bit>
#include <cstdint>
#include <iostream>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
using Mask = unsigned;
struct Tables {
    std::array<Mask,32768> ends{};
    std::array<Mask,64> inside{};
    std::array<std::vector<Mask>,32768> matchings;
    Tables() {
        Mask e = 1;
        for (unsigned j = 1; j < 6; ++j) {
            for (unsigned i = 0; i < j; ++i, e *= 2) {
                ends[e] = (1u << i) | (1u << j);
                for (Mask w = 0; w < 64; ++w)
                    if ((w & ends[e]) == ends[e]) inside[w] |= e;
            }
        }
        for (Mask m = 0; m < 32768; ++m) {
            for (Mask bit = 1; bit < 32768; bit *= 2)
                if (m & bit) ends[m] |= ends[bit];
            if (2*std::popcount(m) != std::popcount(ends[m])) continue;
            for (Mask g = 0; g < 32768; ++g)
                if ((g & m) == m) matchings[g].push_back(m);
        }
    }
};

// Physical base bits 0..14 represent the left graph. A right edge is
// placed in its own block 15..29 unless both vertices are shared.
std::uint64_t audit(const Tables& t, Mask A, Mask B, unsigned c, unsigned s) {
    Mask tips = (1u << c)-1, shared = t.inside[(1u << s)-1];
    auto right = [shared](Mask mask) {
        return (mask & shared) | ((mask & ~shared) << 15);
    };
    // Omit precisely the spokes to X and Y. This forces xy if a tip
    // occurs in both. Every other exposed base must itself be paid.
    std::array<unsigned,4096> cost{};
    std::array<Mask,4096> forced{};
    for (Mask X = 0; X < 64; ++X) {
        for (Mask Y = 0; Y < 64; ++Y) {
            unsigned k = X*64+Y;
            cost[k] = 12 - std::popcount(X) - std::popcount(Y) + ((tips & X & Y) != 0);
            forced[k] = (A & t.inside[X]) | right(B & t.inside[Y]);
        }
    }
    std::uint64_t count = 0;
    for (Mask m : t.matchings[A]) {
        for (Mask n : t.matchings[B]) {
            if (m & right(n)) continue;
            Mask F = m | right(n);
            // Any available tip adds one row without adding a base.
            unsigned size = std::popcount(F) + ((tips & ~(t.ends[m] | t.ends[n])) != 0);
            if (!size) continue;
            ++count;
            unsigned success = 0;
            for (unsigned k = 0; k < 4096; ++k)
                success |= cost[k] + std::popcount(F | forced[k]) <= 2*size;
            if (success) throw std::logic_error("a retained pair admits a cover");
        }
    }
    return count;
}
} // namespace

int main() try {
    static const Tables t;
    std::set<std::array<unsigned,4>> seen;
    std::string line;
    std::uint64_t count = 0;
    while (std::getline(std::cin,line)) {
        std::istringstream input(line);
        unsigned A, B, c, s;
        std::string extra;
        if (!(input >> A >> B >> c >> s) || (input >> extra)
            || A >= 32768 || B >= 32768 || c < 2 || c > s || s > 6)
            throw std::invalid_argument("invalid survivor row " + line);
        if (!seen.insert({A,B,c,s}).second)
            throw std::invalid_argument("duplicate survivor row " + line);
        try {
            count += audit(t,A,B,c,s);
        } catch (const std::logic_error& error) {
            throw std::logic_error(std::string(error.what()) + " in " + line);
        }
    }
    if (!std::cin.eof() || seen.size() != 24270 || count != 52689107)
        throw std::runtime_error("incorrect totals for survivors or matching pairs");
    std::cout << "survivors " << seen.size() << ", matching pairs " << count
              << ", payment tests " << count*4096 << '\n';
    return 0;
} catch (const std::exception& e) {
    std::cerr << "recheck failed: " << e.what() << '\n';
    return 1;
}
