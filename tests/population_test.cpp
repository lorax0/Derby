#include "derby/population.hpp"

#include <gtest/gtest.h>

#include <string>

namespace derby {
namespace {

TEST(Population, ParsesFansCommentsAndBlankLines) {
    const auto fans = parsePopulation(
        "# a comment\n"
        "12.5 80 Legia\n"
        "\n"
        "  3\t4   polonia   # trailing comment\r\n"
        "0 0 LEGIA",
        100.0);
    ASSERT_TRUE(fans) << fans.error().message;
    ASSERT_EQ(fans->size(), 3U);
    EXPECT_EQ((*fans)[0], (Fan{{12.5, 80.0}, Club::Legia}));
    EXPECT_EQ((*fans)[1], (Fan{{3.0, 4.0}, Club::Polonia}));
    EXPECT_EQ((*fans)[2], (Fan{{0.0, 0.0}, Club::Legia}));
}

TEST(Population, EmptyTextHasNoFans) {
    const auto fans = parsePopulation("", 100.0);
    ASSERT_TRUE(fans);
    EXPECT_TRUE(fans->empty());
}

struct BadLine {
    std::string text;
    std::size_t line;
    std::string message;
};

class PopulationErrors : public ::testing::TestWithParam<BadLine> {};

TEST_P(PopulationErrors, PointAtTheLine) {
    const auto& [text, line, message] = GetParam();
    const auto fans = parsePopulation(text, 100.0);
    ASSERT_FALSE(fans);
    EXPECT_EQ(fans.error().line, line);
    EXPECT_NE(fans.error().message.find(message), std::string::npos) << fans.error().message;
}

INSTANTIATE_TEST_SUITE_P(
    Cases, PopulationErrors,
    ::testing::Values(BadLine{"1 2\n", 1, "expected \"x y club\""},
                      BadLine{"1 2 Legia extra\n", 1, "expected"},
                      BadLine{"1 2 Legia\nabc 2 Legia\n", 2, "\"abc\" is not a number"},
                      BadLine{"1 2x Legia\n", 1, "\"2x\" is not a number"},
                      BadLine{"\n\n100 5 Legia\n", 3, "outside the 100 x 100 map"},
                      BadLine{"-1 5 Legia\n", 1, "outside"}, BadLine{"nan 5 Legia\n", 1, "outside"},
                      BadLine{"inf 5 Legia\n", 1, "outside"},
                      BadLine{"1 2 Wisla\n", 1, "unknown club \"Wisla\""}));

TEST(Population, FormatRoundTripsExactly) {
    const std::vector<Fan> fans{{{0.1, 99.99999999999999}, Club::Legia},
                                {{1.0 / 3.0, 2.0 / 3.0}, Club::Polonia},
                                {{0.0, 50.0}, Club::Legia}};
    const std::string text = formatPopulation(fans);
    EXPECT_EQ(text.substr(0, text.find('\n')), "0.1 99.99999999999999 Legia");
    const auto parsed = parsePopulation(text, 100.0);
    ASSERT_TRUE(parsed);
    EXPECT_EQ(*parsed, fans);
}

}  // namespace
}  // namespace derby
