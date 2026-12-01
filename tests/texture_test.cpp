#include "../src/material.h"

#include <cassert>
#include <limits>
#include <memory>
#include <stdexcept>

class coordinate_texture : public texture {
  public:
    color value(double u, double v, const point3& point) const override {
        return color(u, v, point.z());
    }
};

int main() {
    const color green(0.2, 0.3, 0.1);
    const color white(0.9, 0.9, 0.9);
    const solid_color solid(green);
    assert((solid.value(0.4, 0.7, point3(3, -2, 1)) - green).length_squared() == 0);

    const checker_texture checker(1, green, white);
    assert((checker.value(0, 0, point3(0.1, 0.1, 0.1)) - green).length_squared() == 0);
    assert((checker.value(0, 0, point3(1, 0.1, 0.1)) - white).length_squared() == 0);
    assert((checker.value(0, 0, point3(-0.1, 0.1, 0.1)) - white).length_squared() == 0);
    assert((checker.value(0, 0, point3(-1, -1, 0)) - green).length_squared() == 0);
    assert((checker.value(0, 0, point3(1, 1, 1)) - white).length_squared() == 0);
    assert((checker.value(0, 0, point3(1e20, 0, 0)) - green).length_squared() == 0);

    auto coordinate = std::make_shared<coordinate_texture>();
    auto constant = std::make_shared<solid_color>(white);
    auto nested = std::make_shared<checker_texture>(1, coordinate, constant);
    lambertian diffuse(nested);
    hit_record record;
    record.point = point3(0.1, 0.1, 0.4);
    record.normal = vec3(0, 1, 0);
    record.u = 0.25;
    record.v = 0.75;
    ray scattered;
    color attenuation;
    assert(diffuse.scatter(ray(point3(0, 0, 0), vec3(0, -1, 0), 0.4),
                           record, attenuation, scattered));
    assert((attenuation - color(0.25, 0.75, 0.4)).length_squared() == 0);
    assert(scattered.time() == 0.4);
    record.point = point3(1.1, 0.1, 0.4);
    assert(diffuse.scatter(ray(point3(0, 0, 0), vec3(0, -1, 0)),
                           record, attenuation, scattered));
    assert((attenuation - white).length_squared() == 0);

    for (double invalid : {0.0, -1.0, std::numeric_limits<double>::infinity(),
                           std::numeric_limits<double>::quiet_NaN()}) {
        bool rejected = false;
        try {
            checker_texture bad(invalid, green, white);
        } catch (const std::invalid_argument&) {
            rejected = true;
        }
        assert(rejected);
    }
    bool rejected = false;
    try {
        checker_texture bad(1, nullptr, constant);
    } catch (const std::invalid_argument&) {
        rejected = true;
    }
    assert(rejected);
    rejected = false;
    try {
        lambertian bad{std::shared_ptr<texture>()};
    } catch (const std::invalid_argument&) {
        rejected = true;
    }
    assert(rejected);
    rejected = false;
    try {
        checker.value(0, 0, point3(std::numeric_limits<double>::infinity(), 0, 0));
    } catch (const std::invalid_argument&) {
        rejected = true;
    }
    assert(rejected);
}
