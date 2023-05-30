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

namespace {

double offset(double a, double b, double size, bool wraps) {
    return wraps ? torusOffset(a, b, size) : std::abs(a - b);
}

double signedOffset(double from, double to, double size, bool wraps) {
    double d = to - from;
    if (wraps) {
        if (d > size / 2.0) {
            d -= size;
        } else if (d < -size / 2.0) {
            d += size;
        }
    }
    return d;
}

}  // namespace

Vec2 displacement(Vec2 from, Vec2 to, double size, bool wraps) {
    return {signedOffset(from.x, to.x, size, wraps), signedOffset(from.y, to.y, size, wraps)};
}

double distance(Vec2 a, Vec2 b, double size, Metric metric, bool wraps) {
    const double dx = offset(a.x, b.x, size, wraps);
    const double dy = offset(a.y, b.y, size, wraps);
    if (metric == Metric::Square) {
        return std::max(dx, dy);
    }
    return std::sqrt(dx * dx + dy * dy);
}

bool withinRadius(Vec2 a, Vec2 b, double radius, double size, Metric metric, bool wraps) {
    const double dx = offset(a.x, b.x, size, wraps);
    const double dy = offset(a.y, b.y, size, wraps);
    if (metric == Metric::Square) {
        return dx <= radius && dy <= radius;
    }
    return dx * dx + dy * dy <= radius * radius;
}

}  // namespace derby
