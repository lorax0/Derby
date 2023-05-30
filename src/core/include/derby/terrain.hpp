#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "derby/geometry.hpp"

namespace derby {

enum class Club : std::uint8_t;

struct River {
    std::vector<Vec2> course;
    double halfWidth = 1.0;

    [[nodiscard]] double centreAt(double y) const;
    [[nodiscard]] int bank(Vec2 point) const;
};

struct Stadium {
    Club club;
    Vec2 position;
};

struct Terrain {
    std::optional<River> river;
    std::vector<Stadium> stadiums;
    double pull = 0.0;

    [[nodiscard]] const Stadium* stadiumOf(Club club) const;
    [[nodiscard]] std::optional<std::string> validate(double size, bool wraps) const;
};

Terrain warsaw(double size);

}  // namespace derby
