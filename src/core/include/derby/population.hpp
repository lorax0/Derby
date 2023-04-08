#pragma once

#include <cstddef>
#include <expected>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "derby/city.hpp"

namespace derby {

struct ParseError {
    std::size_t line = 0;
    std::string message;
};

std::expected<std::vector<Fan>, ParseError> parsePopulation(std::string_view text, double size);

std::string formatPopulation(std::span<const Fan> fans);

}  // namespace derby
