#include "derby/terrain.hpp"

#include <gtest/gtest.h>

#include <cmath>
#include <stdexcept>
#include <vector>

#include "derby/city.hpp"
#include "derby/image.hpp"

namespace derby {
namespace {

River straightRiver(double x, double halfWidth, double size) {
    return {{{x, 0.0}, {x, size}}, halfWidth};
}

Params riverCity(double size = 100.0) {
    Params params;
    params.size = size;
    params.wraps = false;
    params.terrain.river = straightRiver(50.0, 2.0, size);
    return params;
}

TEST(River, InterpolatesTheCourse) {
    const River river{{{10.0, 0.0}, {30.0, 50.0}, {30.0, 100.0}}, 1.0};
    EXPECT_DOUBLE_EQ(river.centreAt(0.0), 10.0);
    EXPECT_DOUBLE_EQ(river.centreAt(25.0), 20.0);
    EXPECT_DOUBLE_EQ(river.centreAt(75.0), 30.0);
    EXPECT_DOUBLE_EQ(river.centreAt(-5.0), 10.0);
    EXPECT_DOUBLE_EQ(river.centreAt(200.0), 30.0);
}

TEST(River, TellsTheBanksApart) {
    const River river = straightRiver(50.0, 2.0, 100.0);
    EXPECT_EQ(river.bank({10.0, 10.0}), -1);
    EXPECT_EQ(river.bank({90.0, 10.0}), 1);
    EXPECT_EQ(river.bank({49.0, 10.0}), 0);
    EXPECT_EQ(river.bank({51.9, 10.0}), 0);
    EXPECT_EQ(river.bank({52.0, 10.0}), 1);
}

TEST(Terrain, WarsawIsValid) {
    const Terrain terrain = warsaw(100.0);
    EXPECT_EQ(terrain.validate(100.0, false), std::nullopt);
    ASSERT_NE(terrain.stadiumOf(Club::Legia), nullptr);
    ASSERT_NE(terrain.stadiumOf(Club::Polonia), nullptr);
    EXPECT_EQ(terrain.river->bank(terrain.stadiumOf(Club::Legia)->position), -1);
    EXPECT_EQ(terrain.river->bank(terrain.stadiumOf(Club::Polonia)->position), -1);
    EXPECT_LT(terrain.stadiumOf(Club::Polonia)->position.y,
              terrain.stadiumOf(Club::Legia)->position.y);
}

TEST(Terrain, RejectsBadSetups) {
    auto error = [](auto change, bool wraps = false) {
        Terrain terrain = warsaw(100.0);
        change(terrain);
        return terrain.validate(100.0, wraps).value_or("");
    };
    EXPECT_EQ(error([](Terrain&) {}, true), "a river needs a map with edges, not a torus");
    EXPECT_EQ(error([](Terrain& t) { t.pull = 1.5; }), "pull must be between 0 and 1, got 1.5");
    EXPECT_EQ(error([](Terrain& t) { t.river->course.pop_back(); }),
              "the river must run from the top edge of the map to the bottom");
    EXPECT_EQ(error([](Terrain& t) { std::swap(t.river->course[1], t.river->course[2]); }),
              "the river's course must go down the map");
    EXPECT_EQ(error([](Terrain& t) { t.river->halfWidth = 0.0; }),
              "river half-width must be in (0, 25), got 0");
    EXPECT_EQ(error([](Terrain& t) { t.stadiums[0].position = {200.0, 5.0}; }),
              "Polonia's stadium is outside the map");
    EXPECT_EQ(error([](Terrain& t) { t.stadiums[1].position = {t.river->centreAt(50.0), 50.0}; }),
              "Legia's stadium is in the river");
}

TEST(Terrain, ParamsCheckTheTerrain) {
    Params params;
    params.terrain = warsaw(100.0);
    EXPECT_TRUE(params.validate().has_value()) << "a river on a torus";
    params.wraps = false;
    EXPECT_EQ(params.validate(), std::nullopt);
}

TEST(RiverCity, NobodyIsPlacedInTheRiver) {
    const City city = City::random(riverCity(), 3000, 0.5, 2);
    for (const Fan& fan : city.fans()) {
        ASSERT_NE(city.params().terrain.river->bank(fan.position), 0);
    }
}

TEST(RiverCity, RejectsFansInTheRiver) {
    EXPECT_THROW(City(riverCity(), {{{50.0, 10.0}, Club::Legia}}, 1), std::invalid_argument);
}

TEST(RiverCity, TheOtherBankIsNotTheNeighbourhood) {
    const City city(riverCity(), {{{47.0, 10.0}, Club::Legia}, {{53.0, 10.0}, Club::Polonia}}, 1);
    const auto survey = city.survey();
    EXPECT_EQ(survey[0], (Neighbourhood{0, 0}));
    EXPECT_EQ(survey[1], (Neighbourhood{0, 0}));
}

TEST(ClosedMap, EdgesDoNotWrap) {
    Params params;
    params.wraps = false;
    const City city(params, {{{0.5, 50.0}, Club::Legia}, {{99.5, 50.0}, Club::Polonia}}, 1);
    EXPECT_EQ(city.survey()[0], (Neighbourhood{0, 0}));
}

TEST(ClosedMap, MovesStayOnTheMapAndOutOfTheRiver) {
    Params params = riverCity();
    params.tolerance = 0.9;
    params.step = 20.0;
    City city = City::random(params, 1500, 0.5, 3);
    for (int year = 0; year < 15; ++year) {
        city.step();
        for (const Fan& fan : city.fans()) {
            ASSERT_GE(fan.position.x, 0.0);
            ASSERT_LT(fan.position.x, 100.0);
            ASSERT_GE(fan.position.y, 0.0);
            ASSERT_LT(fan.position.y, 100.0);
            ASSERT_NE(params.terrain.river->bank(fan.position), 0);
        }
    }
}

TEST(Pull, FullPullGoesStraightToTheStadium) {
    Params params;
    params.wraps = false;
    params.step = 3.0;
    params.terrain.stadiums = {{Club::Polonia, {80.0, 50.0}}};
    params.terrain.pull = 1.0;
    City city(
        params,
        {{{20.0, 50.0}, Club::Polonia}, {{21.0, 50.0}, Club::Legia}, {{19.0, 50.0}, Club::Legia}},
        1);
    city.step();
    EXPECT_NEAR(city.fans()[0].position.x, 23.0, 1e-9);
    EXPECT_NEAR(city.fans()[0].position.y, 50.0, 1e-9);
}

TEST(Pull, OnlyMattersForClubsWithAStadium) {
    Params params;
    params.wraps = false;
    params.terrain.stadiums = {{Club::Polonia, {80.0, 50.0}}};
    params.terrain.pull = 1.0;
    City a(params, {{{20.0, 50.0}, Club::Legia}, {{21.0, 50.0}, Club::Polonia}}, 9);
    params.terrain.pull = 0.0;
    City b(params, {{{20.0, 50.0}, Club::Legia}, {{21.0, 50.0}, Club::Polonia}}, 9);
    a.step();
    b.step();
    EXPECT_EQ(a.fans()[0], b.fans()[0]) << "Legia has no stadium here, so no pull";
}

TEST(Pull, GathersFansAroundTheirStadium) {
    Params params;
    params.wraps = false;
    params.terrain = warsaw(100.0);
    params.terrain.pull = 0.5;
    params.tolerance = 0.6;
    City city = City::random(params, 2000, 0.5, 4);
    auto nearStadium = [&](Club club) {
        const Vec2 stadium = params.terrain.stadiumOf(club)->position;
        int count = 0;
        for (const Fan& fan : city.fans()) {
            count += fan.club == club &&
                             distance(fan.position, stadium, 100.0, Metric::Circle, false) < 10.0
                         ? 1
                         : 0;
        }
        return count;
    };
    const int before = nearStadium(Club::Polonia);
    for (int year = 0; year < 40; ++year) {
        city.step();
    }
    EXPECT_GT(nearStadium(Club::Polonia), before);
}

TEST(RenderTerrain, DrawsTheRiverAndTheStadiums) {
    Params params = riverCity();
    params.terrain.stadiums = {{Club::Legia, {20.0, 20.0}}};
    const Image image = render({}, params, {.pixels = 100, .dotRadius = 1});
    EXPECT_EQ(image.at(50, 30), kRiver);
    EXPECT_EQ(image.at(10, 30), kBackground);
    EXPECT_EQ(image.at(20, 20), kLegia);
    EXPECT_EQ(image.at(20 + 5, 20), kLegia);
}

TEST(RenderTerrain, DotsAreClippedOnAMapWithEdges) {
    Params params;
    params.wraps = false;
    const std::vector<Fan> fans{{{0.0, 0.0}, Club::Polonia}};
    const Image image = render(fans, params, {.pixels = 100, .dotRadius = 2});
    EXPECT_EQ(image.at(0, 0), kPolonia);
    EXPECT_EQ(image.at(99, 0), kBackground);
}

}  // namespace
}  // namespace derby
