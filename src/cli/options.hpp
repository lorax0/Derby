#pragma once

#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <span>
#include <string>
#include <string_view>

#include "derby/city.hpp"

namespace derby::cli {

struct Options {
    Params params;
    bool stepGiven = false;
    std::size_t fans = 2000;
    double legiaShare = 0.5;
    std::optional<std::string> load;
    std::optional<std::uint64_t> seed;
    int years = 100;

    std::optional<std::string> save;
    bool quiet = false;

    bool help = false;
    bool version = false;
};

std::expected<Options, std::string> parseOptions(std::span<const std::string_view> args);

extern const std::string_view kUsage;

}  // namespace derby::cli
