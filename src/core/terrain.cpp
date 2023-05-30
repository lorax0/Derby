#include "derby/terrain.hpp"

#include <cmath>
#include <format>

#include "derby/city.hpp"

namespace derby {

double River::centreAt(double y) const {
    if (course.empty()) {
        return 0.0;
    }
    if (y <= course.front().y) {
        return course.front().x;
    }
    for (std::size_t i = 1; i < course.size(); ++i) {
        const Vec2 a = course[i - 1];
        const Vec2 b = course[i];
        if (y <= b.y) {
            const double t = (y - a.y) / (b.y - a.y);
            return a.x + (t * (b.x - a.x));
        }
    }
    return course.back().x;
}

int River::bank(Vec2 point) const {
    const double d = point.x - centreAt(point.y);
    if (std::abs(d) < halfWidth) {
        return 0;
    }
    return d < 0.0 ? -1 : 1;
}

const Stadium* Terrain::stadiumOf(Club club) const {
    for (const Stadium& stadium : stadiums) {
        if (stadium.club == club) {
            return &stadium;
        }
    }
    return nullptr;
}

std::optional<std::string> Terrain::validate(double size, bool wraps) const {
    if (std::isnan(pull) || pull < 0.0 || pull > 1.0) {
        return std::format("pull must be between 0 and 1, got {}", pull);
    }
    if (river) {
        if (wraps) {
            return std::string("a river needs a map with edges, not a torus");
        }
        if (river->course.size() < 2 || river->course.front().y > 0.0 ||
            river->course.back().y < size) {
            return std::string("the river must run from the top edge of the map to the bottom");
        }
        for (std::size_t i = 1; i < river->course.size(); ++i) {
            if (!(river->course[i].y > river->course[i - 1].y)) {
                return std::string("the river's course must go down the map");
            }
        }
        if (std::isnan(river->halfWidth) || river->halfWidth <= 0.0 ||
            river->halfWidth >= size / 4.0) {
            return std::format("river half-width must be in (0, {}), got {}", size / 4.0,
                               river->halfWidth);
        }
    }
    for (const Stadium& stadium : stadiums) {
        const Vec2 p = stadium.position;
        if (const bool inside = p.x >= 0.0 && p.x < size && p.y >= 0.0 && p.y < size; !inside) {
            return std::format("{}'s stadium is outside the map", name(stadium.club));
        }
        if (river && river->bank(p) == 0) {
            return std::format("{}'s stadium is in the river", name(stadium.club));
        }
    }
    return std::nullopt;
}

Terrain warsaw(double size) {
    Terrain terrain;
    River vistula;
    for (const Vec2 point : {Vec2{0.30, 0.00}, Vec2{0.42, 0.20}, Vec2{0.50, 0.35}, Vec2{0.56, 0.48},
                             Vec2{0.60, 0.62}, Vec2{0.66, 0.78}, Vec2{0.76, 1.00}}) {
        vistula.course.push_back({point.x * size, point.y * size});
    }
    vistula.halfWidth = 0.015 * size;
    terrain.river = vistula;
    terrain.stadiums = {{Club::Polonia, {0.46 * size, 0.38 * size}},
                        {Club::Legia, {0.52 * size, 0.56 * size}}};
    return terrain;
}

}  // namespace derby
