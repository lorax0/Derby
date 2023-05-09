#include <algorithm>
#include <charconv>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <format>
#include <iostream>
#include <print>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "derby/city.hpp"

namespace {

using namespace derby;

struct Outcome {
    double startSegregation = 0.0;
    double endSegregation = 0.0;
    double unhappy = 0.0;
    int years = 0;
    bool settled = false;
};

Outcome simulate(const Params& params, std::size_t fans, int maxYears, std::uint64_t seed) {
    City city = City::random(params, fans, 0.5, seed);
    Outcome outcome;
    std::vector<Neighbourhood> survey = city.survey();
    Stats stats = City::stats(survey, params.tolerance);
    outcome.startSegregation = stats.segregation;
    while (stats.unhappy > 0 && city.year() < maxYears) {
        city.step(survey);
        survey = city.survey();
        stats = City::stats(survey, params.tolerance);
    }
    outcome.endSegregation = stats.segregation;
    outcome.unhappy = static_cast<double>(stats.unhappy) / static_cast<double>(stats.fans);
    outcome.years = city.year();
    outcome.settled = stats.unhappy == 0;
    return outcome;
}

std::string years(double average) {
    const auto rounded = std::format("{:.0f}", average);
    return rounded + (rounded == "1" ? " year" : " years");
}

int intArg(std::span<char*> args, std::string_view name, int fallback) {
    for (std::size_t i = 0; i + 1 < args.size(); ++i) {
        if (args[i] == name) {
            int value = fallback;
            const std::string_view text = args[i + 1];
            std::from_chars(text.data(), text.data() + text.size(), value);
            return std::max(1, value);
        }
    }
    return fallback;
}

}  // namespace

int main(int argc, char** argv) try {
    const std::span<char*> args(argv, static_cast<std::size_t>(argc));
    const auto fans = static_cast<std::size_t>(intArg(args, "--fans", 2000));
    const int runs = intArg(args, "--runs", 5);
    const int maxYears = intArg(args, "--years", 300);

    std::println("{} fans, half of them Legia, radius 5 on a 100 x 100 map, {} runs each.\n", fans,
                 runs);
    std::println(
        "| Tolerance | Segregation at the start | Segregation at the end | Still unhappy | "
        "Settled in |");
    std::println("|---:|---:|---:|---:|---:|");
    for (int t = 1; t <= 9; ++t) {
        Params params;
        params.tolerance = t / 10.0;
        Outcome sum;
        int settledRuns = 0;
        int settledYears = 0;
        for (int run = 0; run < runs; ++run) {
            const Outcome o = simulate(params, fans, maxYears, static_cast<std::uint64_t>(run) + 1);
            sum.startSegregation += o.startSegregation;
            sum.endSegregation += o.endSegregation;
            sum.unhappy += o.unhappy;
            if (o.settled) {
                ++settledRuns;
                settledYears += o.years;
            }
        }
        const double n = runs;
        const std::string settled = settledRuns == runs
                                        ? years(static_cast<double>(settledYears) / n)
                                        : std::format("{} of {} runs", settledRuns, runs);
        std::println("| {:.0f}% | {:.1f}% | {:.1f}% | {:.1f}% | {} |", 100.0 * params.tolerance,
                     100.0 * sum.startSegregation / n, 100.0 * sum.endSegregation / n,
                     100.0 * sum.unhappy / n, settled);
        std::cout.flush();
    }
} catch (const std::exception& error) {
    std::cerr << "derby-sweep: " << error.what() << '\n';
    return 1;
} catch (...) {
    std::cerr << "derby-sweep: unexpected error\n";
    return 1;
}
