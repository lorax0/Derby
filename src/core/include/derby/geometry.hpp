#pragma once

#include <cstdint>
#include <optional>
#include <string_view>

namespace derby {

struct Vec2 {
    double x = 0.0;
    double y = 0.0;

    friend bool operator==(Vec2, Vec2) = default;
};

enum class Metric : std::uint8_t { Circle, Square };

std::string_view name(Metric metric);
std::optional<Metric> parseMetric(std::string_view text);

double wrap(double value, double size);
Vec2 wrap(Vec2 point, double size);

double torusOffset(double a, double b, double size);

double distance(Vec2 a, Vec2 b, double size, Metric metric, bool wraps = true);
bool withinRadius(Vec2 a, Vec2 b, double radius, double size, Metric metric, bool wraps = true);

Vec2 displacement(Vec2 from, Vec2 to, double size, bool wraps = true);

}  // namespace derby
