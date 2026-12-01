#define STB_IMAGE_IMPLEMENTATION
#include "scatter_helper.h"
#include "../src/material.h"
#include "../src/sphere.h"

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

    const image_texture image("tests/image_fixture.pnm");
    const auto expected = [](int channel) {
        return std::pow(channel / 255.0, 2.2);
    };
    const auto top_left = image.value(0, 1, point3(0, 0, 0));
    const auto top_right = image.value(1, 1, point3(0, 0, 0));
    const auto bottom_left = image.value(0, 0, point3(0, 0, 0));
    const auto bottom_right = image.value(2, -1, point3(0, 0, 0));
    assert(std::abs(top_left.x() - expected('A')) < 1e-6);
    assert(std::abs(top_left.z() - expected('C')) < 1e-6);
    assert(std::abs(top_right.x() - expected('D')) < 1e-6);
    assert(std::abs(bottom_left.y() - expected('H')) < 1e-6);
    assert(std::abs(bottom_right.z() - expected('L')) < 1e-6);
    const image_texture earth("assets/earthmap.jpg");
    const auto earth_color = earth.value(0.5, 0.5, point3(0, 0, 0));
    assert(std::isfinite(earth_color.x()) && std::isfinite(earth_color.y()) &&
           std::isfinite(earth_color.z()));
    bool image_rejected = false;
    try {
        image_texture missing("tests/nonexistent-image-file.png");
    } catch (const std::runtime_error&) {
        image_rejected = true;
    }
    assert(image_rejected);
    image_rejected = false;
    try {
        image.value(std::numeric_limits<double>::quiet_NaN(), 0, point3(0, 0, 0));
    } catch (const std::invalid_argument&) {
        image_rejected = true;
    }
    assert(image_rejected);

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
    assert(sample_scatter(diffuse, ray(point3(0, 0, 0), vec3(0, -1, 0), 0.4),
                           record, attenuation, scattered));
    assert((attenuation - color(0.25, 0.75, 0.4)).length_squared() == 0);
    assert(scattered.time() == 0.4);
    record.point = point3(1.1, 0.1, 0.4);
    assert(sample_scatter(diffuse, ray(point3(0, 0, 0), vec3(0, -1, 0)),
                           record, attenuation, scattered));
    assert((attenuation - white).length_squared() == 0);

    auto uv_material = std::make_shared<lambertian>(coordinate);
    sphere mapped(point3(0, 0, -2), 1, uv_material);
    const ray incoming(point3(0, 0, 0), vec3(0, 0, -1), 0.6);
    assert(mapped.hit(incoming, interval(0.001, infinity), record));
    assert(sample_scatter(*record.mat, incoming, record, attenuation, scattered));
    assert(std::abs(attenuation.x() - 0.25) < 1e-12);
    assert(std::abs(attenuation.y() - 0.5) < 1e-12);
    assert(std::abs(attenuation.z() + 1.0) < 1e-12);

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
