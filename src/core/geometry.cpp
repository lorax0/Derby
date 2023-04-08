#include "derby/geometry.hpp"

#include <algorithm>
#include <cmath>

namespace derby {

std::string_view name(Metric metric) {
    switch (metric) {
        case Metric::Circle:
            return "circle";
        case Metric::Square:
            return "square";
    }
    return "?";
}

std::optional<Metric> parseMetric(std::string_view text) {
    if (text == "circle") {
        return Metric::Circle;
    }
    if (text == "square") {
        return Metric::Square;
    }
    return std::nullopt;
}

double wrap(double value, double size) {
    double result = std::fmod(value, size);
    if (result < 0.0) {
        result += size;
    }
    if (result >= size) {
        result -= size;
    }
    return result;
}

Vec2 wrap(Vec2 point, double size) {
    return {wrap(point.x, size), wrap(point.y, size)};
}

double torusOffset(double a, double b, double size) {
    const double direct = std::abs(a - b);
    return direct > size / 2.0 ? size - direct : direct;
}

double distance(Vec2 a, Vec2 b, double size, Metric metric) {
    const double dx = torusOffset(a.x, b.x, size);
    const double dy = torusOffset(a.y, b.y, size);
    if (metric == Metric::Square) {
        return std::max(dx, dy);
    }
    return std::sqrt(dx * dx + dy * dy);
}

bool withinRadius(Vec2 a, Vec2 b, double radius, double size, Metric metric) {
    const double dx = torusOffset(a.x, b.x, size);
    const double dy = torusOffset(a.y, b.y, size);
    if (metric == Metric::Square) {
        return dx <= radius && dy <= radius;
    }
    return dx * dx + dy * dy <= radius * radius;
}

}  // namespace derby
