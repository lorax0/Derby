#include "derby/lattice.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <stdexcept>
#include <vector>

#include "derby/image.hpp"

namespace derby {
namespace {

constexpr Cell E = Cell::Empty;
constexpr Cell L = Cell::Legia;
constexpr Cell P = Cell::Polonia;

LatticeParams small(int width) {
    LatticeParams params;
    params.width = width;
    return params;
}

std::size_t count(const Lattice& lattice, Cell cell) {
    return static_cast<std::size_t>(std::ranges::count(lattice.cells(), cell));
}

TEST(LatticeParams, DefaultsAreValid) {
    EXPECT_EQ(LatticeParams{}.validate(), std::nullopt);
}

TEST(LatticeParams, RejectsBadValues) {
    auto error = [](auto change) {
        LatticeParams params;
        change(params);
        return params.validate().value_or("");
    };
    EXPECT_EQ(error([](LatticeParams& p) { p.width = 2; }),
              "width must be between 3 and 2000, got 2");
    EXPECT_EQ(error([](LatticeParams& p) { p.vacancy = 1.0; }),
              "vacancy must be at least 0 and below 1, got 1");
    EXPECT_EQ(error([](LatticeParams& p) { p.legiaShare = -0.1; }),
              "Legia share must be between 0 and 1, got -0.1");
    EXPECT_EQ(error([](LatticeParams& p) { p.radius = 0; }),
              "radius must be between 1 and 29, got 0");
    EXPECT_EQ(error([](LatticeParams& p) {
                  p.width = 5;
                  p.radius = 3;
              }),
              "radius must be between 1 and 2, got 3");
    EXPECT_EQ(error([](LatticeParams& p) { p.tolerance = 2.0; }),
              "tolerance must be between 0 and 1, got 2");
}

TEST(Lattice, RandomFillHasExactCounts) {
    LatticeParams params;
    params.width = 50;
    params.vacancy = 0.2;
    params.legiaShare = 0.25;
    const Lattice lattice(params, 3);
    EXPECT_EQ(count(lattice, E), 500U);
    EXPECT_EQ(count(lattice, L), 500U);
    EXPECT_EQ(count(lattice, P), 1500U);
}

TEST(Lattice, RejectsTheWrongNumberOfCells) {
    EXPECT_THROW(Lattice(small(3), std::vector<Cell>(8, E), 1), std::invalid_argument);
}

TEST(Lattice, SurveyCountsTheEightNeighboursAndWraps) {
    // clang-format off
    const Lattice lattice(small(4), {
        L, P, E, L,
        P, L, E, E,
        E, E, E, E,
        L, E, E, P,
    }, 1);
    // clang-format on
    const auto survey = lattice.survey();
    EXPECT_EQ(survey[5], (Neighbourhood{1, 2}));
    EXPECT_EQ(survey[0], (Neighbourhood{3, 3}));
    EXPECT_EQ(survey[2], (Neighbourhood{0, 0})) << "empty cells have no neighbourhood";
}

TEST(Lattice, StatsCountOnlyOccupiedCells) {
    // clang-format off
    const Lattice lattice(small(3), {
        L, L, E,
        E, E, E,
        E, E, P,
    }, 1);
    // clang-format on
    const Stats stats = lattice.stats();
    EXPECT_EQ(stats.fans, 3U);
    EXPECT_EQ(stats.unhappy, 1U);
    EXPECT_EQ(stats.alone, 0U);
}

TEST(Lattice, UnhappyFansMoveToAPlaceTheyLike) {
    LatticeParams params = small(6);
    params.tolerance = 1.0;
    std::vector<Cell> cells(36, E);
    cells[0] = L;
    cells[1] = P;
    cells[30] = L;
    Lattice lattice(params, cells, 5);
    lattice.step();
    EXPECT_EQ(lattice.stats().unhappy, 0U);
    EXPECT_EQ(count(lattice, L), 2U);
    EXPECT_EQ(count(lattice, P), 1U);
    EXPECT_EQ(lattice.year(), 1);
}

TEST(Lattice, NobodyMovesWithoutEmptyCells) {
    LatticeParams params = small(4);
    params.vacancy = 0.0;
    Lattice lattice(params, 1);
    const std::vector<Cell> before(lattice.cells().begin(), lattice.cells().end());
    EXPECT_EQ(lattice.step(), 0U);
    EXPECT_TRUE(std::ranges::equal(before, lattice.cells()));
}

TEST(Lattice, SegregationGrowsAndSettles) {
    Lattice lattice(LatticeParams{}, 1);
    const Stats start = lattice.stats();
    for (int year = 0; year < 30 && lattice.stats().unhappy > 0; ++year) {
        lattice.step();
    }
    EXPECT_NEAR(start.segregation, 0.5, 0.05);
    EXPECT_GT(lattice.stats().segregation, 0.8);
}

TEST(Lattice, SameSeedSameHistory) {
    Lattice a(LatticeParams{}, 21);
    Lattice b(LatticeParams{}, 21);
    for (int year = 0; year < 5; ++year) {
        ASSERT_EQ(a.step(), b.step(b.survey()));
    }
    EXPECT_TRUE(std::ranges::equal(a.cells(), b.cells()));
    EXPECT_THROW(b.step(std::vector<Neighbourhood>(2)), std::invalid_argument);
}

TEST(Lattice, KnownRun) {
    Lattice lattice(LatticeParams{}, 1);
    for (int year = 0; year < 5; ++year) {
        lattice.step();
    }
    const Stats stats = lattice.stats();
    EXPECT_EQ(stats.unhappy, 13U);
    EXPECT_NEAR(stats.segregation, 0.86052064961787189, 1e-12);
}

TEST(Lattice, RendersCellsAsSquares) {
    // clang-format off
    const Lattice lattice(small(3), {
        L, E, E,
        E, P, E,
        E, E, E,
    }, 1);
    // clang-format on
    const Image image = render(lattice, {.pixels = 30});
    EXPECT_EQ(image.at(0, 0), kLegia);
    EXPECT_EQ(image.at(9, 9), kLegia);
    EXPECT_EQ(image.at(10, 0), kBackground);
    EXPECT_EQ(image.at(15, 15), kPolonia);
}

}  // namespace
}  // namespace derby
