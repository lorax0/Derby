#include "derby/population.hpp"

#include <array>
#include <charconv>
#include <format>
#include <optional>
#include <system_error>

namespace derby {

namespace {

bool isSpace(char c) {
    return c == ' ' || c == '\t' || c == '\r' || c == '\v' || c == '\f';
}

std::optional<double> parseNumber(std::string_view text) {
    double value = 0.0;
    const char* end = text.data() + text.size();
    const auto [ptr, error] = std::from_chars(text.data(), end, value);
    if (error != std::errc{} || ptr != end) {
        return std::nullopt;
    }
    return value;
}

std::size_t split(std::string_view line, std::array<std::string_view, 4>& fields) {
    std::size_t count = 0;
    std::size_t i = 0;
    while (i < line.size() && count < fields.size()) {
        while (i < line.size() && isSpace(line[i])) {
            ++i;
        }
        const std::size_t begin = i;
        while (i < line.size() && !isSpace(line[i])) {
            ++i;
        }
        if (i > begin) {
            fields.at(count++) = line.substr(begin, i - begin);
        }
    }
    return count;
}

}  // namespace

std::expected<std::vector<Fan>, ParseError> parsePopulation(std::string_view text, double size) {
    std::vector<Fan> fans;
    std::size_t lineNumber = 0;
    while (!text.empty()) {
        ++lineNumber;
        const std::size_t newline = text.find('\n');
        std::string_view line = text.substr(0, newline);
        text = newline == std::string_view::npos ? std::string_view{} : text.substr(newline + 1);

        if (const std::size_t hash = line.find('#'); hash != std::string_view::npos) {
            line = line.substr(0, hash);
        }
        std::array<std::string_view, 4> fields;
        const std::size_t count = split(line, fields);
        if (count == 0) {
            continue;
        }
        const auto fail = [&](std::string message) {
            return std::unexpected(ParseError{lineNumber, std::move(message)});
        };
        if (count != 3) {
            return fail("expected \"x y club\"");
        }
        const std::optional<double> x = parseNumber(fields[0]);
        if (!x) {
            return fail(std::format("\"{}\" is not a number", fields[0]));
        }
        const std::optional<double> y = parseNumber(fields[1]);
        if (!y) {
            return fail(std::format("\"{}\" is not a number", fields[1]));
        }
        if (const bool inside = *x >= 0.0 && *x < size && *y >= 0.0 && *y < size; !inside) {
            return fail(std::format("({}, {}) is outside the {} x {} map", fields[0], fields[1],
                                    size, size));
        }
        const std::optional<Club> club = parseClub(fields[2]);
        if (!club) {
            return fail(std::format("unknown club \"{}\" (expected Legia or Polonia)", fields[2]));
        }
        if (fans.size() == kMaxFans) {
            return fail(std::format("more than {} fans", kMaxFans));
        }
        fans.push_back({{*x, *y}, *club});
    }
    return fans;
}

std::string formatPopulation(std::span<const Fan> fans) {
    std::string out;
    for (const Fan& fan : fans) {
        std::format_to(std::back_inserter(out), "{} {} {}\n", fan.position.x, fan.position.y,
                       name(fan.club));
    }
    return out;
}

}  // namespace derby
