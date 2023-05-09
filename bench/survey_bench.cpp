#include <benchmark/benchmark.h>

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "derby/city.hpp"

namespace {

using namespace derby;

City makeCity(std::int64_t fans) {
    Params params;
    params.size = 100.0 * std::sqrt(static_cast<double>(fans) / 2000.0);
    return City::random(params, static_cast<std::size_t>(fans), 0.5, 1);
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

void surveyGrid(benchmark::State& state) {
    const City city = makeCity(state.range(0));
    for (auto _ : state) {
        benchmark::DoNotOptimize(city.survey());
    }
    state.SetItemsProcessed(state.iterations() * state.range(0));
}

void surveyNaive(benchmark::State& state) {
    const City city = makeCity(state.range(0));
    for (auto _ : state) {
        benchmark::DoNotOptimize(naiveSurvey(city));
    }
    state.SetItemsProcessed(state.iterations() * state.range(0));
}

void year(benchmark::State& state) {
    City city = makeCity(state.range(0));
    for (auto _ : state) {
        const std::vector<Neighbourhood> survey = city.survey();
        benchmark::DoNotOptimize(City::stats(survey, city.params().tolerance));
        city.step(survey);
    }
    state.SetItemsProcessed(state.iterations() * state.range(0));
}

}  // namespace

BENCHMARK(surveyGrid)
    ->Arg(1'000)
    ->Arg(10'000)
    ->Arg(100'000)
    ->Arg(1'000'000)
    ->Unit(benchmark::kMillisecond);
BENCHMARK(surveyNaive)->Arg(1'000)->Arg(10'000)->Unit(benchmark::kMillisecond);
BENCHMARK(year)->Arg(2'000)->Arg(100'000)->Unit(benchmark::kMillisecond);
