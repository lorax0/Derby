#include "derby/city.hpp"

#include <gtest/gtest.h>

#include <cstddef>
#include <stdexcept>
#include <vector>

namespace derby {
namespace {

Fan legia(double x, double y) {
    return {{x, y}, Club::Legia};
}
Fan polonia(double x, double y) {
    return {{x, y}, Club::Polonia};
}

std::vector<Neighbourhood> naiveSurvey(const City& city) {
    const auto fans = city.fans();
    const Params& p = city.params();
    std::vector<Neighbourhood> result(fans.size());
    for (std::size_t i = 0; i < fans.size(); ++i) {
        for (std::size_t j = 0; j < fans.size(); ++j) {
            if (i == j ||
                !withinRadius(fans[i].position, fans[j].position, p.radius, p.size, p.metric)) {
                continue;
            }
            if (fans[i].club == fans[j].club) {
                ++result[i].allies;
            } else {
                ++result[i].rivals;
            }
        }
    }
    return result;
}

TEST(Club, NamesAreCaseInsensitive) {
    EXPECT_EQ(parseClub("Legia"), Club::Legia);
    EXPECT_EQ(parseClub("POLONIA"), Club::Polonia);
    EXPECT_EQ(parseClub("legia"), Club::Legia);
    EXPECT_EQ(parseClub("Wisla"), std::nullopt);
    EXPECT_EQ(parseClub(""), std::nullopt);
    EXPECT_EQ(name(Club::Polonia), "Polonia");
}

TEST(Params, DefaultsAreValid) {
    EXPECT_EQ(Params{}.validate(), std::nullopt);
}

TEST(Params, RejectsBadValues) {
    auto invalid = [](auto change) {
        Params p;
        change(p);
        return p.validate().has_value();
    };
    EXPECT_TRUE(invalid([](Params& p) { p.size = 0; }));
    EXPECT_TRUE(invalid([](Params& p) { p.size = -5; }));
    EXPECT_TRUE(invalid([](Params& p) { p.radius = 0; }));
    EXPECT_TRUE(invalid([](Params& p) { p.step = -1; }));
    EXPECT_TRUE(invalid([](Params& p) { p.tolerance = 1.5; }));
    EXPECT_TRUE(invalid([](Params& p) { p.tolerance = std::numeric_limits<double>::quiet_NaN(); }));
    EXPECT_FALSE(invalid([](Params& p) { p.step = 0; }));
}

TEST(Happiness, FollowsTheTolerance) {
    EXPECT_FALSE(isUnhappy({0, 0}, 0.5)) << "a fan with nobody around is happy";
    EXPECT_FALSE(isUnhappy({1, 1}, 0.5)) << "a tie is fine at 50%";
    EXPECT_TRUE(isUnhappy({1, 2}, 0.5));
    EXPECT_FALSE(isUnhappy({2, 1}, 0.5));
    EXPECT_TRUE(isUnhappy({2, 1}, 0.7));
    EXPECT_FALSE(isUnhappy({0, 5}, 0.0)) << "tolerance 0 accepts anything";
    EXPECT_TRUE(isUnhappy({9, 1}, 1.0)) << "tolerance 1 accepts no rivals at all";
}

TEST(City, RejectsFansOutsideTheMap) {
    EXPECT_THROW(City(Params{}, {legia(100.0, 5.0)}, 1), std::invalid_argument);
    EXPECT_THROW(City(Params{}, {legia(-1.0, 5.0)}, 1), std::invalid_argument);
    EXPECT_NO_THROW(City(Params{}, {legia(99.9, 0.0)}, 1));
}

TEST(City, RandomCityHasTheRightSize) {
    const City city = City::random(Params{}, 5000, 0.3, 11);
    ASSERT_EQ(city.fans().size(), 5000U);
    std::size_t legiaFans = 0;
    for (const Fan& fan : city.fans()) {
        legiaFans += fan.club == Club::Legia ? 1 : 0;
        ASSERT_GE(fan.position.x, 0.0);
        ASSERT_LT(fan.position.x, 100.0);
    }
    EXPECT_NEAR(static_cast<double>(legiaFans) / 5000.0, 0.3, 0.03);
    EXPECT_EQ(city.year(), 0);
}

TEST(City, RandomRejectsBadShares) {
    EXPECT_THROW(City::random(Params{}, 10, 1.5, 1), std::invalid_argument);
    EXPECT_THROW(City::random(Params{}, kMaxFans + 1, 0.5, 1), std::invalid_argument);
}

TEST(City, SurveyCountsAlliesAndRivals) {
    const City city(Params{}, {legia(10, 10), legia(12, 10), polonia(10, 13), polonia(30, 30)}, 1);
    const auto survey = city.survey();
    EXPECT_EQ(survey[0], (Neighbourhood{1, 1}));
    EXPECT_EQ(survey[1], (Neighbourhood{1, 1}));
    EXPECT_EQ(survey[2], (Neighbourhood{0, 2}));
    EXPECT_EQ(survey[3], (Neighbourhood{0, 0}));
}

TEST(City, NeighboursAcrossTheEdgeCount) {
    const City city(Params{}, {legia(0.5, 50), polonia(99.5, 50)}, 1);
    const auto survey = city.survey();
    EXPECT_EQ(survey[0], (Neighbourhood{0, 1}));
    EXPECT_EQ(survey[1], (Neighbourhood{0, 1}));
}

TEST(City, FansOnTheSameSpotSeeEachOther) {
    const City city(Params{}, {legia(5, 5), legia(5, 5)}, 1);
    EXPECT_EQ(city.survey()[0], (Neighbourhood{1, 0}));
}

class GridMatchesNaive : public ::testing::TestWithParam<std::tuple<double, Metric, std::size_t>> {
};

TEST_P(GridMatchesNaive, OnRandomCities) {
    const auto [radius, metric, count] = GetParam();
    Params params;
    params.radius = radius;
    params.metric = metric;
    City city = City::random(params, count, 0.5, 99);
    for (int year = 0; year < 3; ++year) {
        ASSERT_EQ(city.survey(), naiveSurvey(city)) << "year " << year;
        city.step();
    }
}

INSTANTIATE_TEST_SUITE_P(Radii, GridMatchesNaive,
                         ::testing::Values(std::tuple{5.0, Metric::Circle, std::size_t{800}},
                                           std::tuple{5.0, Metric::Square, std::size_t{800}},
                                           std::tuple{0.7, Metric::Circle, std::size_t{3000}},
                                           std::tuple{33.4, Metric::Circle, std::size_t{300}},
                                           std::tuple{60.0, Metric::Square, std::size_t{200}},
                                           std::tuple{2.0, Metric::Circle, std::size_t{1}},
                                           std::tuple{2.0, Metric::Circle, std::size_t{0}}));

TEST(City, StatsSummariseTheSurvey) {
    const std::vector<Neighbourhood> survey{{3, 1}, {1, 3}, {0, 0}, {2, 2}};
    const Stats stats = City::stats(survey, 0.5);
    EXPECT_EQ(stats.fans, 4U);
    EXPECT_EQ(stats.unhappy, 1U);
    EXPECT_EQ(stats.alone, 1U);
    EXPECT_DOUBLE_EQ(stats.segregation, (0.75 + 0.25 + 0.5) / 3.0);
    EXPECT_DOUBLE_EQ(stats.meanScore, (2.0 - 2.0 + 0.0 + 0.0) / 4.0);
}

TEST(City, StatsOfAnEmptyCity) {
    const Stats stats = City(Params{}, {}, 1).stats();
    EXPECT_EQ(stats.fans, 0U);
    EXPECT_DOUBLE_EQ(stats.segregation, 0.0);
}

TEST(City, OnlyUnhappyFansMoveAndTheyMoveExactlyOneStep) {
    Params params;
    params.step = 7.0;
    City city(params, {polonia(50, 50), legia(51, 50), legia(49, 50), legia(50, 51), legia(10, 10)},
              5);
    const std::vector<Fan> before(city.fans().begin(), city.fans().end());
    EXPECT_EQ(city.step(), 1U);
    EXPECT_EQ(city.year(), 1);
    const auto after = city.fans();
    EXPECT_NEAR(distance(before[0].position, after[0].position, params.size, Metric::Circle), 7.0,
                1e-9);
    for (std::size_t i = 1; i < before.size(); ++i) {
        EXPECT_EQ(before[i], after[i]);
    }
}

TEST(City, MovesWrapAroundTheMap) {
    Params params;
    params.size = 10.0;
    params.radius = 1.0;
    params.step = 9.5;
    City city(params, {polonia(0.1, 0.1), legia(0.6, 0.1)}, 3);
    for (int i = 0; i < 20; ++i) {
        city.step();
        for (const Fan& fan : city.fans()) {
            ASSERT_GE(fan.position.x, 0.0);
            ASSERT_LT(fan.position.x, 10.0);
            ASSERT_GE(fan.position.y, 0.0);
            ASSERT_LT(fan.position.y, 10.0);
        }
    }
}

TEST(City, ZeroStepKeepsEveryoneInPlace) {
    Params params;
    params.step = 0.0;
    City city = City::random(params, 500, 0.5, 4);
    const std::vector<Fan> before(city.fans().begin(), city.fans().end());
    EXPECT_GT(city.step(), 0U);
    EXPECT_TRUE(std::ranges::equal(before, city.fans()));
}

TEST(City, StepWithASurveyMatchesPlainStep) {
    City a = City::random(Params{}, 1000, 0.5, 8);
    City b = City::random(Params{}, 1000, 0.5, 8);
    for (int year = 0; year < 5; ++year) {
        ASSERT_EQ(a.step(), b.step(b.survey()));
    }
    EXPECT_TRUE(std::ranges::equal(a.fans(), b.fans()));
    EXPECT_THROW(b.step(std::vector<Neighbourhood>(3)), std::invalid_argument);
}

TEST(City, SameSeedSameHistory) {
    City a = City::random(Params{}, 1000, 0.5, 2024);
    City b = City::random(Params{}, 1000, 0.5, 2024);
    for (int year = 0; year < 10; ++year) {
        ASSERT_EQ(a.step(), b.step());
    }
    EXPECT_TRUE(std::ranges::equal(a.fans(), b.fans()));
}

TEST(City, SegregationGrows) {
    City city = City::random(Params{}, 2000, 0.5, 1);
    const Stats start = city.stats();
    for (int year = 0; year < 30; ++year) {
        city.step();
    }
    const Stats end = city.stats();
    EXPECT_NEAR(start.segregation, 0.5, 0.05);
    EXPECT_GT(end.segregation, 0.75);
    EXPECT_LT(end.unhappy, start.unhappy);
}

TEST(City, KnownRun) {
    City city = City::random(Params{}, 2000, 0.5, 1);
    for (int year = 0; year < 20; ++year) {
        city.step();
    }
    const Stats stats = city.stats();
    EXPECT_EQ(stats.unhappy, 5U);
    EXPECT_EQ(stats.alone, 0U);
    EXPECT_NEAR(stats.segregation, 0.81957426763036678, 1e-12);
}

}  // namespace
}  // namespace derby
