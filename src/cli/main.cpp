#include <chrono>
#include <cstdint>
#include <exception>
#include <filesystem>
#include <format>
#include <fstream>
#include <iostream>
#include <memory>
#include <optional>
#include <print>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

#include "derby/city.hpp"
#include "derby/image.hpp"
#include "derby/lattice.hpp"
#include "derby/population.hpp"
#include "options.hpp"

namespace {

using namespace derby;

std::string percent(double share) {
    return std::format("{:.1f}%", 100.0 * share);
}

std::string readFile(const std::string& path) {
    const std::ifstream in(path, std::ios::binary);
    if (!in) {
        throw std::runtime_error(std::format("cannot open {}", path));
    }
    std::ostringstream text;
    text << in.rdbuf();
    return std::move(text).str();
}

City makeCity(const cli::Options& options, std::uint64_t seed) {
    if (!options.load) {
        return City::random(options.params, options.fans, options.legiaShare, seed);
    }
    auto fans = parsePopulation(readFile(*options.load), options.params.size);
    if (!fans) {
        throw std::runtime_error(
            std::format("{}:{}: {}", *options.load, fans.error().line, fans.error().message));
    }
    return {options.params, std::move(*fans), seed};
}

Stats statsOf(const City& city, std::span<const Neighbourhood> survey) {
    return City::stats(survey, city.params().tolerance);
}

Stats statsOf(const Lattice& lattice, std::span<const Neighbourhood> survey) {
    return lattice.stats(survey);
}

Image imageOf(const City& city, const RenderOptions& options) {
    return render(city.fans(), city.params(), options);
}

Image imageOf(const Lattice& lattice, const RenderOptions& options) {
    return render(lattice, options);
}

class Recorder {
public:
    explicit Recorder(const cli::Options& options) : options_(options) {
        if (options.frames) {
            std::filesystem::create_directories(*options.frames);
        }
        if (options.gif) {
            gifFile_.open(*options.gif, std::ios::binary);
            if (!gifFile_) {
                throw std::runtime_error(std::format("cannot write {}", *options.gif));
            }
            const int pixels = options.render.pixels;
            gif_ =
                std::make_unique<GifWriter>(gifFile_, pixels, pixels, (options.delayMs + 5) / 10);
        }
    }

    template <typename Model>
    void record(const Model& model) {
        if (!options_.frames && !gif_) {
            return;
        }
        const Image image = imageOf(model, options_.render);
        if (gif_) {
            gif_->add(image);
        }
        if (options_.frames) {
            const auto path = std::filesystem::path(*options_.frames) /
                              std::format("year-{:03}.ppm", model.year());
            std::ofstream out(path, std::ios::binary);
            writePpm(out, image);
            if (!out) {
                throw std::runtime_error(std::format("cannot write {}", path.string()));
            }
        }
    }

    void finish() {
        if (gif_) {
            gif_->finish();
            if (!gifFile_) {
                throw std::runtime_error(std::format("cannot write {}", options_.gif.value_or("")));
            }
        }
    }

private:
    const cli::Options& options_;
    std::ofstream gifFile_;
    std::unique_ptr<GifWriter> gif_;
};

void printHeader(const City& city, std::uint64_t seed) {
    std::size_t legia = 0;
    for (const Fan& fan : city.fans()) {
        legia += fan.club == Club::Legia ? 1 : 0;
    }
    const Params& p = city.params();
    std::println("Derby: {} fans ({} Legia, {} Polonia) on a {} x {} map, seed {}",
                 city.fans().size(), legia, city.fans().size() - legia, p.size, p.size, seed);
    std::println("radius {}, step {}, tolerance {}, {} neighbourhood", p.radius, p.step,
                 percent(p.tolerance), name(p.metric));
    if (p.terrain.river) {
        std::println("Warsaw: the Vistula splits the city, stadium pull {}",
                     percent(p.terrain.pull));
    }
}

void printHeader(const Lattice& lattice, std::uint64_t seed) {
    std::size_t legia = 0;
    std::size_t polonia = 0;
    for (const Cell cell : lattice.cells()) {
        legia += cell == Cell::Legia ? 1 : 0;
        polonia += cell == Cell::Polonia ? 1 : 0;
    }
    const LatticeParams& p = lattice.params();
    std::println("Derby lattice: {} x {} cells, {} Legia and {} Polonia fans, {} empty, seed {}",
                 p.width, p.width, legia, polonia, percent(p.vacancy), seed);
    std::println("radius {} {}, tolerance {}", p.radius, p.radius == 1 ? "cell" : "cells",
                 percent(p.tolerance));
}

void printTableHeader() {
    std::println();
    std::println("{:>5}  {:>8}  {:>6}  {:>11}  {:>6}", "year", "unhappy", "moved", "segregation",
                 "alone");
}

template <typename Model>
Stats simulate(Model& model, const cli::Options& options) {
    Recorder recorder(options);
    if (!options.quiet) {
        printTableHeader();
    }
    std::optional<double> startSegregation;
    std::optional<std::size_t> moved;
    Stats stats;
    while (true) {
        const std::vector<Neighbourhood> survey = model.survey();
        stats = statsOf(model, survey);
        startSegregation = startSegregation.value_or(stats.segregation);
        recorder.record(model);
        if (!options.quiet) {
            const double unhappy = stats.fans == 0 ? 0.0
                                                   : static_cast<double>(stats.unhappy) /
                                                         static_cast<double>(stats.fans);
            std::println("{:>5}  {:>8}  {:>6}  {:>11}  {:>6}", model.year(), percent(unhappy),
                         moved ? std::to_string(*moved) : "-", percent(stats.segregation),
                         stats.alone);
        }
        if (stats.unhappy == 0 || model.year() >= options.years) {
            break;
        }
        moved = model.step(survey);
    }
    recorder.finish();

    if (!options.quiet) {
        std::println();
    }
    if (stats.unhappy == 0) {
        std::println("Year {}: everybody is happy, nobody moves any more.", model.year());
    } else {
        std::println("Year {}: {} of {} fans still want to move.", model.year(), stats.unhappy,
                     stats.fans);
    }
    std::println("Segregation: {} at the start, {} now.", percent(*startSegregation),
                 percent(stats.segregation));
    return stats;
}

int run(const cli::Options& options) {
    const std::uint64_t seed = options.seed.value_or(
        static_cast<std::uint64_t>(std::chrono::system_clock::now().time_since_epoch().count()));
    if (options.lattice) {
        Lattice lattice(*options.lattice, seed);
        if (!options.quiet) {
            printHeader(lattice, seed);
        }
        simulate(lattice, options);
        return 0;
    }

    City city = makeCity(options, seed);
    if (!options.quiet) {
        printHeader(city, seed);
    }
    simulate(city, options);
    if (options.save) {
        std::ofstream out(*options.save, std::ios::binary);
        out << "# derby population, year " << city.year() << ", seed " << seed << '\n'
            << formatPopulation(city.fans());
        if (!out) {
            throw std::runtime_error(std::format("cannot write {}", *options.save));
        }
    }
    return 0;
}

}  // namespace

int main(int argc, char** argv) try {
    const std::vector<std::string_view> args(argv + 1, argv + argc);
    const auto options = derby::cli::parseOptions(args);
    if (!options) {
        std::println(std::cerr, "derby: {}\nTry derby --help.", options.error());
        return 2;
    }
    if (options->help) {
        std::print("{}", derby::cli::kUsage);
        return 0;
    }
    if (options->version) {
        std::println("derby {}", DERBY_VERSION);
        return 0;
    }
    return run(*options);
} catch (const std::exception& error) {
    std::cerr << "derby: " << error.what() << '\n';
    return 1;
} catch (...) {
    std::cerr << "derby: unexpected error\n";
    return 1;
}
