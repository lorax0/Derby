#include "derby/rng.hpp"

#include <gtest/gtest.h>

#include <cstdint>

namespace derby {
namespace {

TEST(Rng, SameSeedSameSequence) {
    Rng a(42);
    Rng b(42);
    for (int i = 0; i < 1000; ++i) {
        ASSERT_EQ(a.next(), b.next());
    }
}

TEST(Rng, DifferentSeedsDiffer) {
    Rng a(1);
    Rng b(2);
    EXPECT_NE(a.next(), b.next());
}

TEST(Rng, KnownFirstValues) {
    Rng rng(0);
    EXPECT_EQ(rng.next(), 0x99ec5f36cb75f2b4ULL);
    EXPECT_EQ(rng.next(), 0xbf6e1f784956452aULL);
}

TEST(Rng, UniformStaysInRangeAndLooksUniform) {
    Rng rng(7);
    int below = 0;
    constexpr int kSamples = 100'000;
    for (int i = 0; i < kSamples; ++i) {
        const double u = rng.uniform();
        ASSERT_GE(u, 0.0);
        ASSERT_LT(u, 1.0);
        below += u < 0.25 ? 1 : 0;
    }
    EXPECT_NEAR(below / static_cast<double>(kSamples), 0.25, 0.01);
}

}  // namespace
}  // namespace derby
