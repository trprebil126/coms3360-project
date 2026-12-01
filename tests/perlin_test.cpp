#include "scatter_helper.h"
#include "../src/material.h"
#include "../src/sphere.h"

#include <cassert>
#include <cmath>
#include <limits>
#include <memory>
#include <stdexcept>

int main() {
    const perlin field;
    const point3 p(-2.31, 0.63, 5.29);
    const auto value = field.noise(p);
    assert(value == field.noise(p));
    assert(std::abs(value - field.noise(p + vec3(256, 0, 0))) < 1e-12);
    assert(std::abs(value - field.noise(p + vec3(0, 256, 0))) < 1e-12);
    assert(std::abs(value - field.noise(p + vec3(0, 0, 256))) < 1e-12);
    assert(field.noise(point3(2, -3, 5)) == 0);
    assert(field.turbulence(p, 0) == 0);
    assert(std::abs(field.turbulence(p, 1) - std::abs(value)) < 1e-12);
    assert(std::abs(field.turbulence(p, 2) -
                    std::abs(value + 0.5 * field.noise(2 * p))) < 1e-12);
    assert(field.turbulence(p) >= 0);
    assert(std::abs(field.noise(point3(-1 - 1e-8, 0.2, 0.4)) -
                    field.noise(point3(-1 + 1e-8, 0.2, 0.4))) < 1e-6);
    assert(std::isfinite(field.noise(point3(1e100, -1e100, 0))));

    bool rejected = false;
    try {
        field.noise(point3(std::numeric_limits<double>::infinity(), 0, 0));
    } catch (const std::invalid_argument&) {
        rejected = true;
    }
    assert(rejected);
    rejected = false;
    try {
        field.turbulence(p, -1);
    } catch (const std::invalid_argument&) {
        rejected = true;
    }
    assert(rejected);
    rejected = false;
    try {
        noise_texture invalid(std::numeric_limits<double>::quiet_NaN());
    } catch (const std::invalid_argument&) {
        rejected = true;
    }
    assert(rejected);

    auto texture = std::make_shared<noise_texture>(4);
    for (int i = -20; i <= 20; ++i) {
        const auto color = texture->value(0, 0, point3(i * 0.13, -0.5, 0.7));
        assert(color.x() >= 0 && color.x() <= 1);
        assert(color.x() == color.y() && color.y() == color.z());
        assert((color - texture->value(1, 1, point3(i * 0.13, -0.5, 0.7)))
                   .length_squared() == 0);
    }
    auto material = std::make_shared<lambertian>(texture);
    sphere ball(point3(0, 0, -2), 1, material);
    const ray incoming(point3(0, 0, 0), vec3(0, 0, -1), 0.4);
    hit_record hit;
    assert(ball.hit(incoming, interval(0.001, infinity), hit));
    color attenuation;
    ray scattered;
    assert(sample_scatter(*hit.mat, incoming, hit, attenuation, scattered));
    assert((attenuation - texture->value(hit.u, hit.v, hit.point)).length_squared() == 0);
    assert(scattered.time() == incoming.time());
}
