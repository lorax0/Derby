#include "derby/geometry.hpp"

#include <gtest/gtest.h>

namespace derby {
namespace {

TEST(Geometry, WrapKeepsValuesInsideTheMap) {
    EXPECT_DOUBLE_EQ(wrap(5.0, 10.0), 5.0);
    EXPECT_DOUBLE_EQ(wrap(12.5, 10.0), 2.5);
    EXPECT_DOUBLE_EQ(wrap(-0.5, 10.0), 9.5);
    EXPECT_DOUBLE_EQ(wrap(-30.0, 10.0), 0.0);
    EXPECT_DOUBLE_EQ(wrap(10.0, 10.0), 0.0);
}

TEST(Geometry, WrapNeverReturnsTheSizeItself) {
    const double wrapped = wrap(-1e-20, 100.0);
    EXPECT_GE(wrapped, 0.0);
    EXPECT_LT(wrapped, 100.0);
}

TEST(Geometry, TorusOffsetTakesTheShortWayRound) {
    EXPECT_DOUBLE_EQ(torusOffset(1.0, 4.0, 10.0), 3.0);
    EXPECT_DOUBLE_EQ(torusOffset(1.0, 9.0, 10.0), 2.0);
    EXPECT_DOUBLE_EQ(torusOffset(9.0, 1.0, 10.0), 2.0);
    EXPECT_DOUBLE_EQ(torusOffset(0.0, 5.0, 10.0), 5.0);
}

TEST(Geometry, CircleAndSquareDistances) {
    const Vec2 a{1.0, 1.0};
    const Vec2 b{4.0, 5.0};
    EXPECT_DOUBLE_EQ(distance(a, b, 100.0, Metric::Circle), 5.0);
    EXPECT_DOUBLE_EQ(distance(a, b, 100.0, Metric::Square), 4.0);
}

TEST(Geometry, DistancesCrossTheEdge) {
    const Vec2 a{0.5, 50.0};
    const Vec2 b{99.5, 50.0};
    EXPECT_DOUBLE_EQ(distance(a, b, 100.0, Metric::Circle), 1.0);
    EXPECT_TRUE(withinRadius(a, b, 1.0, 100.0, Metric::Circle));
}

TEST(Geometry, SquareNeighbourhoodReachesTheCorners) {
    const Vec2 centre{50.0, 50.0};
    const Vec2 corner{54.0, 54.0};
    EXPECT_TRUE(withinRadius(centre, corner, 4.0, 100.0, Metric::Square));
    EXPECT_FALSE(withinRadius(centre, corner, 4.0, 100.0, Metric::Circle));
}

TEST(Geometry, RadiusIsInclusive) {
    EXPECT_TRUE(withinRadius({0.0, 0.0}, {3.0, 4.0}, 5.0, 100.0, Metric::Circle));
    EXPECT_FALSE(withinRadius({0.0, 0.0}, {3.0, 4.0}, 4.999, 100.0, Metric::Circle));
}

TEST(Geometry, MetricNames) {
    EXPECT_EQ(parseMetric("circle"), Metric::Circle);
    EXPECT_EQ(parseMetric("square"), Metric::Square);
    EXPECT_EQ(parseMetric("triangle"), std::nullopt);
    EXPECT_EQ(name(Metric::Square), "square");
}

}  // namespace
}  // namespace derby
