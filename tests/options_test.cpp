#include "options.hpp"

#include <gtest/gtest.h>

#include <initializer_list>
#include <string>
#include <string_view>
#include <vector>

namespace derby::cli {
namespace {

auto parse(std::initializer_list<std::string_view> args) {
    const std::vector<std::string_view> list(args);
    return parseOptions(list);
}

TEST(Options, Defaults) {
    const auto options = parse({});
    ASSERT_TRUE(options) << options.error();
    EXPECT_EQ(options->fans, 2000U);
    EXPECT_DOUBLE_EQ(options->legiaShare, 0.5);
    EXPECT_EQ(options->years, 100);
    EXPECT_FALSE(options->seed);
    EXPECT_FALSE(options->load);
    EXPECT_FALSE(options->quiet);
    EXPECT_DOUBLE_EQ(options->params.radius, 5.0);
    EXPECT_DOUBLE_EQ(options->params.step, 5.0);
    EXPECT_EQ(options->params.metric, Metric::Circle);
}

TEST(Options, ReadsEveryOption) {
    const auto options = parse({"--fans",      "300", "--legia",  "0.25",
                                "--size",      "50",  "--seed",   "18446744073709551615",
                                "--radius",    "3.5", "--step",   "1",
                                "--tolerance", "0.7", "--metric", "square",
                                "--years",     "12",  "--gif",    "a.gif",
                                "--frames",    "out", "--save",   "s.txt",
                                "--pixels",    "256", "--dot",    "2",
                                "--delay",     "40",  "--load",   "city.txt",
                                "-q"});
    ASSERT_TRUE(options) << options.error();
    EXPECT_EQ(options->fans, 300U);
    EXPECT_DOUBLE_EQ(options->legiaShare, 0.25);
    EXPECT_DOUBLE_EQ(options->params.size, 50.0);
    EXPECT_EQ(options->seed, 18446744073709551615ULL);
    EXPECT_DOUBLE_EQ(options->params.radius, 3.5);
    EXPECT_DOUBLE_EQ(options->params.step, 1.0);
    EXPECT_DOUBLE_EQ(options->params.tolerance, 0.7);
    EXPECT_EQ(options->params.metric, Metric::Square);
    EXPECT_EQ(options->years, 12);
    EXPECT_EQ(options->gif, "a.gif");
    EXPECT_EQ(options->frames, "out");
    EXPECT_EQ(options->save, "s.txt");
    EXPECT_EQ(options->render.pixels, 256);
    EXPECT_EQ(options->render.dotRadius, 2);
    EXPECT_EQ(options->delayMs, 40);
    EXPECT_EQ(options->load, "city.txt");
    EXPECT_TRUE(options->quiet);
}

TEST(Options, StepFollowsTheRadiusUnlessGiven) {
    EXPECT_DOUBLE_EQ(parse({"--radius", "8"})->params.step, 8.0);
    EXPECT_DOUBLE_EQ(parse({"--step", "2", "--radius", "8"})->params.step, 2.0);
    EXPECT_DOUBLE_EQ(parse({"--step", "0"})->params.step, 0.0);
}

TEST(Options, WarsawMap) {
    const auto options = parse({"--map", "warsaw", "--pull", "0.4", "--size", "60"});
    ASSERT_TRUE(options) << options.error();
    EXPECT_FALSE(options->params.wraps);
    ASSERT_TRUE(options->params.terrain.river);
    EXPECT_DOUBLE_EQ(options->params.terrain.pull, 0.4);
    EXPECT_EQ(options->params.terrain.validate(60.0, false), std::nullopt);
    EXPECT_TRUE(parse({"--map", "torus"})->params.wraps);
}

TEST(Options, Lattice) {
    const auto options = parse({"--model", "lattice", "--width", "40", "--vacancy", "0.3",
                                "--radius", "2", "--legia", "0.4", "--tolerance", "0.6"});
    ASSERT_TRUE(options) << options.error();
    ASSERT_TRUE(options->lattice);
    EXPECT_EQ(options->lattice->width, 40);
    EXPECT_DOUBLE_EQ(options->lattice->vacancy, 0.3);
    EXPECT_EQ(options->lattice->radius, 2);
    EXPECT_DOUBLE_EQ(options->lattice->legiaShare, 0.4);
    EXPECT_DOUBLE_EQ(options->lattice->tolerance, 0.6);
    EXPECT_EQ(parse({"--model", "lattice"})->lattice->radius, 1);
    EXPECT_FALSE(parse({"--model", "continuous"})->lattice);
}

TEST(Options, HelpAndVersion) {
    EXPECT_TRUE(parse({"--help"})->help);
    EXPECT_TRUE(parse({"-h"})->help);
    EXPECT_TRUE(parse({"--version"})->version);
    EXPECT_NE(kUsage.find("--tolerance"), std::string_view::npos);
}

TEST(Options, LaterValuesWin) {
    EXPECT_EQ(parse({"--fans", "10", "--fans", "20"})->fans, 20U);
}

struct BadArguments {
    std::vector<std::string_view> args;
    std::string message;
};

class OptionErrors : public ::testing::TestWithParam<BadArguments> {};

TEST_P(OptionErrors, AreExplained) {
    const auto& [args, message] = GetParam();
    const auto options = parseOptions(args);
    ASSERT_FALSE(options);
    EXPECT_EQ(options.error(), message);
}

INSTANTIATE_TEST_SUITE_P(
    Cases, OptionErrors,
    ::testing::Values(
        BadArguments{{"--colour", "red"}, "unknown option --colour"},
        BadArguments{{"--fans"}, "unknown option --fans or it needs a value"},
        BadArguments{{"stray"}, "unexpected argument \"stray\""},
        BadArguments{{"--fans", "many"}, "--fans needs a whole number, got \"many\""},
        BadArguments{{"--fans", "-5"}, "--fans needs a whole number, got \"-5\""},
        BadArguments{{"--fans", "2000000"}, "--fans must be between 0 and 1000000"},
        BadArguments{{"--legia", "1.5"}, "--legia must be between 0 and 1"},
        BadArguments{{"--tolerance", "half"}, "--tolerance needs a number, got \"half\""},
        BadArguments{{"--tolerance", "2"}, "--tolerance must be between 0 and 1"},
        BadArguments{{"--radius", "0"}, "radius must be greater than 0, got 0"},
        BadArguments{{"--step", "-1"}, "step must be 0 or more, got -1"},
        BadArguments{{"--metric", "hexagon"}, "--metric must be circle or square, got \"hexagon\""},
        BadArguments{{"--years", "-1"}, "--years must be between 0 and 1000000"},
        BadArguments{{"--pixels", "8"}, "--pixels must be between 16 and 4096"},
        BadArguments{{"--dot", "100"}, "--dot must be between 0 and 64"},
        BadArguments{{"--seed", "1.5"}, "--seed needs a whole number, got \"1.5\""},
        BadArguments{{"--map", "krakow"}, "--map must be torus or warsaw, got \"krakow\""},
        BadArguments{{"--pull", "0.5"}, "--pull needs --map warsaw, the torus has no stadiums"},
        BadArguments{{"--map", "warsaw", "--pull", "2"}, "--pull must be between 0 and 1"},
        BadArguments{{"--model", "hexes"}, "--model must be continuous or lattice, got \"hexes\""},
        BadArguments{{"--model", "lattice", "--fans", "10"},
                     "--fans does not apply to the lattice model"},
        BadArguments{{"--map", "warsaw", "--model", "lattice"},
                     "--map does not apply to the lattice model"},
        BadArguments{{"--model", "lattice", "--radius", "1.5"},
                     "--radius must be a whole number of cells on the lattice, got 1.5"},
        BadArguments{{"--model", "lattice", "--width", "5", "--radius", "3"},
                     "radius must be between 1 and 2, got 3"},
        BadArguments{{"--vacancy", "1"}, "--vacancy must be between 0 and 0.99"}));

}  // namespace
}  // namespace derby::cli
