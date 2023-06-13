#include "options.hpp"

#include <charconv>
#include <cmath>
#include <format>
#include <limits>
#include <system_error>
#include <type_traits>
#include <vector>

namespace derby::cli {

const std::string_view kUsage = R"(Usage: derby [options]

Schelling's segregation model in Warsaw: Legia and Polonia fans move around the city until
enough of their neighbours support the same club.

Model:
  --model M        continuous: fans anywhere on the map (default)
                   lattice: Schelling's original grid of cells, some of them empty

City:
  --fans N         number of fans in a random city (default 2000)
  --legia SHARE    share of Legia fans, 0 to 1 (default 0.5)
  --load FILE      read the fans from FILE instead, one "x y club" per line
  --size S         side of the square map (default 100)
  --map M          torus: an empty map that wraps around at the edges (default)
                   warsaw: a map with edges, the Vistula and both clubs' stadiums
  --seed N         random seed (default: picked from the clock and printed)

Behaviour:
  --radius R       how far a fan looks around (default 5)
  --step D         how far an unhappy fan moves in a year (default: the radius)
  --tolerance T    smallest share of fellow fans nearby that keeps a fan in place,
                   0 to 1 (default 0.5)
  --metric M       neighbourhood shape: circle or square (default circle)
  --pull P         with --map warsaw, how much moving fans head for their club's
                   stadium instead of a random direction, 0 to 1 (default 0)
  --years Y        stop after Y years (default 100); stops earlier once nobody moves

Lattice (with --model lattice; --legia, --tolerance, --seed and --years work too):
  --width N        cells per side; the lattice wraps around (default 60)
  --vacancy V      share of empty cells, 0 to 1 (default 0.1)
  --radius R       neighbours within R cells in every direction (default 1)

Output:
  --gif FILE       animated GIF of the run
  --frames DIR     one PPM image per year: DIR/year-000.ppm, DIR/year-001.ppm, ...
  --pixels N       image size in pixels (default 512)
  --dot R          dot radius in pixels (default 3)
  --delay MS       time between GIF frames in milliseconds (default 100)
  --save FILE      write the final city as a population file
  --quiet          print only the summary

  --help           show this help
  --version        show the version
)";

namespace {

template <typename T>
std::expected<T, std::string> parseValue(std::string_view option, std::string_view text) {
    T value{};
    const char* end = text.data() + text.size();
    const auto [ptr, error] = std::from_chars(text.data(), end, value);
    if (error != std::errc{} || ptr != end) {
        if constexpr (std::is_floating_point_v<T>) {
            return std::unexpected(std::format("{} needs a number, got \"{}\"", option, text));
        } else {
            return std::unexpected(
                std::format("{} needs a whole number, got \"{}\"", option, text));
        }
    }
    return value;
}

template <typename T>
std::expected<T, std::string> parseInRange(std::string_view option, std::string_view text, T min,
                                           T max) {
    auto value = parseValue<T>(option, text);
    if (value && (*value < min || *value > max)) {
        return std::unexpected(std::format("{} must be between {} and {}", option, min, max));
    }
    return value;
}

}  // namespace

std::expected<Options, std::string> parseOptions(std::span<const std::string_view> args) {
    Options options;
    bool lattice = false;
    LatticeParams latticeParams;
    std::vector<std::string_view> continuousOnly;
    bool radiusGiven = false;
    for (std::size_t i = 0; i < args.size(); ++i) {
        const std::string_view option = args[i];
        if (option == "--help" || option == "-h") {
            options.help = true;
            continue;
        }
        if (option == "--version") {
            options.version = true;
            continue;
        }
        if (option == "--quiet" || option == "-q") {
            options.quiet = true;
            continue;
        }
        if (i + 1 == args.size()) {
            if (!option.starts_with("--")) {
                return std::unexpected(std::format("unexpected argument \"{}\"", option));
            }
            return std::unexpected(std::format("unknown option {} or it needs a value", option));
        }
        const std::string_view value = args[++i];
        std::expected<void, std::string> result;
        const auto assign = [&](auto& target, auto parsed) {
            if (parsed) {
                target = *parsed;
            } else {
                result = std::unexpected(parsed.error());
            }
        };

        if (option == "--fans" || option == "--load" || option == "--size" || option == "--step" ||
            option == "--metric" || option == "--map" || option == "--pull" || option == "--save") {
            continuousOnly.push_back(option);
        }
        if (option == "--model") {
            if (value == "continuous" || value == "lattice") {
                lattice = value == "lattice";
            } else {
                result = std::unexpected(
                    std::format("--model must be continuous or lattice, got \"{}\"", value));
            }
        } else if (option == "--width") {
            assign(latticeParams.width, parseInRange(option, value, 3, 2000));
        } else if (option == "--vacancy") {
            assign(latticeParams.vacancy, parseInRange(option, value, 0.0, 0.99));
        } else if (option == "--fans") {
            assign(options.fans, parseInRange<std::size_t>(option, value, 0, kMaxFans));
        } else if (option == "--legia") {
            assign(options.legiaShare, parseInRange(option, value, 0.0, 1.0));
        } else if (option == "--load") {
            options.load = std::string(value);
        } else if (option == "--size") {
            assign(options.params.size, parseInRange(option, value, 1e-6, 1e9));
        } else if (option == "--seed") {
            std::uint64_t seed = 0;
            assign(seed, parseValue<std::uint64_t>(option, value));
            options.seed = seed;
        } else if (option == "--radius") {
            assign(options.params.radius, parseValue<double>(option, value));
            radiusGiven = true;
        } else if (option == "--step") {
            assign(options.params.step, parseValue<double>(option, value));
            options.stepGiven = true;
        } else if (option == "--tolerance") {
            assign(options.params.tolerance, parseInRange(option, value, 0.0, 1.0));
        } else if (option == "--metric") {
            if (const auto metric = parseMetric(value)) {
                options.params.metric = *metric;
            } else {
                result = std::unexpected(
                    std::format("--metric must be circle or square, got \"{}\"", value));
            }
        } else if (option == "--map") {
            if (value == "torus" || value == "warsaw") {
                options.warsaw = value == "warsaw";
            } else {
                result = std::unexpected(
                    std::format("--map must be torus or warsaw, got \"{}\"", value));
            }
        } else if (option == "--pull") {
            double pull = 0.0;
            assign(pull, parseInRange(option, value, 0.0, 1.0));
            options.pull = pull;
        } else if (option == "--years") {
            assign(options.years, parseInRange(option, value, 0, 1'000'000));
        } else if (option == "--gif") {
            options.gif = std::string(value);
        } else if (option == "--frames") {
            options.frames = std::string(value);
        } else if (option == "--save") {
            options.save = std::string(value);
        } else if (option == "--pixels") {
            assign(options.render.pixels, parseInRange(option, value, 16, kMaxPixels));
        } else if (option == "--dot") {
            assign(options.render.dotRadius, parseInRange(option, value, 0, kMaxDotRadius));
        } else if (option == "--delay") {
            assign(options.delayMs, parseInRange(option, value, 0, 600'000));
        } else {
            return std::unexpected(std::format("unknown option {}", option));
        }
        if (!result) {
            return std::unexpected(result.error());
        }
    }
    if (lattice) {
        if (!continuousOnly.empty()) {
            return std::unexpected(
                std::format("{} does not apply to the lattice model", continuousOnly.front()));
        }
        if (radiusGiven) {
            const double radius = options.params.radius;
            if (radius != std::floor(radius) || radius < 1.0 || radius > 1000.0) {
                return std::unexpected(std::format(
                    "--radius must be a whole number of cells on the lattice, got {}", radius));
            }
            latticeParams.radius = static_cast<int>(radius);
        }
        latticeParams.legiaShare = options.legiaShare;
        latticeParams.tolerance = options.params.tolerance;
        if (auto error = latticeParams.validate()) {
            return std::unexpected(*error);
        }
        options.lattice = latticeParams;
        return options;
    }
    if (!options.stepGiven) {
        options.params.step = options.params.radius;
    }
    if (options.warsaw) {
        options.params.wraps = false;
        options.params.terrain = warsaw(options.params.size);
        options.params.terrain.pull = options.pull.value_or(0.0);
    } else if (options.pull) {
        return std::unexpected(std::string("--pull needs --map warsaw, the torus has no stadiums"));
    }
    if (auto error = options.params.validate()) {
        return std::unexpected(*error);
    }
    return options;
}

}  // namespace derby::cli
