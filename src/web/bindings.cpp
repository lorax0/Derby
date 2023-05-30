#include <emscripten/bind.h>
#include <emscripten/val.h>

#include <cstddef>
#include <cstdint>
#include <vector>

#include "derby/city.hpp"

namespace {

using emscripten::val;
using namespace derby;

class WebCity {
public:
    WebCity(int fans, double legiaShare, double radius, double tolerance, bool square,
            bool warsawMap, double pull, double seed)
        : city_(City::random(makeParams(radius, tolerance, square, warsawMap, pull),
                             static_cast<std::size_t>(fans), legiaShare,
                             static_cast<std::uint64_t>(seed))) {
        refresh();
    }

    int step() {
        const auto moved = static_cast<int>(city_.step(survey_));
        refresh();
        return moved;
    }

    int year() const { return city_.year(); }
    double size() const { return city_.params().size; }

    val terrain() const {
        const Terrain& terrain = city_.params().terrain;
        val result = val::object();
        if (terrain.river) {
            val course = val::array();
            for (const Vec2 point : terrain.river->course) {
                val p = val::object();
                p.set("x", point.x);
                p.set("y", point.y);
                course.call<void>("push", p);
            }
            result.set("river", course);
            result.set("halfWidth", terrain.river->halfWidth);
        }
        val stadiums = val::array();
        for (const Stadium& stadium : terrain.stadiums) {
            val s = val::object();
            s.set("x", stadium.position.x);
            s.set("y", stadium.position.y);
            s.set("club", stadium.club == Club::Legia ? 0 : 1);
            stadiums.call<void>("push", s);
        }
        result.set("stadiums", stadiums);
        return result;
    }

    val stats() const {
        val result = val::object();
        result.set("year", city_.year());
        result.set("fans", static_cast<double>(stats_.fans));
        result.set("unhappy", static_cast<double>(stats_.unhappy));
        result.set("alone", static_cast<double>(stats_.alone));
        result.set("segregation", stats_.segregation);
        return result;
    }

    val fans() const { return val(emscripten::typed_memory_view(packed_.size(), packed_.data())); }

private:
    static Params makeParams(double radius, double tolerance, bool square, bool warsawMap,
                             double pull) {
        Params params;
        if (warsawMap) {
            params.wraps = false;
            params.terrain = warsaw(params.size);
            params.terrain.pull = pull;
        }
        params.radius = radius;
        params.step = radius;
        params.tolerance = tolerance;
        params.metric = square ? Metric::Square : Metric::Circle;
        return params;
    }

    void refresh() {
        survey_ = city_.survey();
        stats_ = City::stats(survey_, city_.params().tolerance);
        const auto fans = city_.fans();
        packed_.resize(fans.size() * 4);
        for (std::size_t i = 0; i < fans.size(); ++i) {
            packed_[(i * 4) + 0] = static_cast<float>(fans[i].position.x);
            packed_[(i * 4) + 1] = static_cast<float>(fans[i].position.y);
            packed_[(i * 4) + 2] = fans[i].club == Club::Legia ? 0.0F : 1.0F;
            packed_[(i * 4) + 3] = isUnhappy(survey_[i], city_.params().tolerance) ? 1.0F : 0.0F;
        }
    }

    City city_;
    std::vector<Neighbourhood> survey_;
    Stats stats_;
    std::vector<float> packed_;
};

}  // namespace

EMSCRIPTEN_BINDINGS(derby) {
    emscripten::class_<WebCity>("City")
        .constructor<int, double, double, double, bool, bool, double, double>()
        .function("step", &WebCity::step)
        .function("year", &WebCity::year)
        .function("size", &WebCity::size)
        .function("terrain", &WebCity::terrain)
        .function("stats", &WebCity::stats)
        .function("fans", &WebCity::fans);
}
