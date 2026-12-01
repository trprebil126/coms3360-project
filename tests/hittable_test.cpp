#include "../src/hittable_list.h"
#include "../src/material.h"
#include "../src/sphere.h"

#include <cassert>
#include <cmath>
#include <limits>
#include <memory>
#include <stdexcept>

int main() {
    const auto infinity = std::numeric_limits<double>::infinity();
    auto diffuse = std::make_shared<lambertian>(color(0.5, 0.5, 0.5));
    const sphere ball(point3(0, 0, -1), 0.5, diffuse);
    hit_record record;

    const interval forward(0, infinity);
    assert(ball.hit(ray(point3(0, 0, 0), vec3(0, 0, -1)), forward, record));
    assert(std::abs(record.t - 0.5) < 1e-12);
    assert(record.mat == diffuse);
    assert(record.front_face && std::abs(record.normal.z() - 1) < 1e-12);

    assert(ball.hit(ray(point3(0, 0, -1), vec3(1, 0, 0)), forward, record));
    assert(std::abs(record.t - 0.5) < 1e-12);
    assert(!record.front_face && std::abs(record.normal.x() + 1) < 1e-12);

    assert(ball.hit(ray(point3(0.5, 0, 0), vec3(0, 0, -1)), forward, record));
    assert(std::abs(record.t - 1.0) < 1e-12);
    assert(!ball.hit(ray(point3(0, 0, 0), vec3(0, 1, 0)), forward, record));
    assert(!ball.hit(ray(point3(0, 0, 0), vec3(0, 0, 1)), forward, record));
    assert(!ball.hit(ray(point3(0, 0, -1), vec3(0, 0, 0)), forward, record));
    assert(!ball.hit(ray(point3(0, 0, 0), vec3(0, 0, -1)), interval(0, 0.5), record));
    assert(ball.hit(ray(point3(0, 0, 0), vec3(0, 0, -1)), interval(0.5, 2), record));
    assert(std::abs(record.t - 1.5) < 1e-12);

    assert(ray().time() == 0);
    assert(ray(point3(0, 0, 0), vec3(0, 0, -1)).time() == 0);
    const sphere moving(point3(0, 0, -2), point3(2, 0, -2), 0.5, diffuse);
    for (double time : {0.0, 0.5, 1.0, 1.5}) {
        const ray toward_center(point3(2 * time, 0, 0), vec3(0, 0, -1), time);
        assert(moving.hit(toward_center, forward, record));
        assert(std::abs(record.t - 1.5) < 1e-12);
        assert(record.front_face && std::abs(record.normal.z() - 1) < 1e-12);
        assert(record.mat == diffuse);
    }
    assert(!moving.hit(ray(point3(0, 0, 0), vec3(0, 0, -1), 1.0), forward, record));
    assert(ball.hit(ray(point3(0, 0, 0), vec3(0, 0, -1), 1.0), forward, record));
    assert(std::abs(record.t - 0.5) < 1e-12);

    const ray near_surface(point3(0, 0, -0.5005), vec3(0, 0, 1));
    assert(ball.hit(near_surface, forward, record));
    assert(record.t > 0 && record.t < 0.001);
    assert(!ball.hit(near_surface, interval(0.001, infinity), record));

    hittable_list world;
    world.add(std::make_shared<sphere>(point3(0, 0, -2), 0.5, diffuse));
    world.add(std::make_shared<sphere>(point3(0, 0, -1), 0.5, diffuse));
    assert(world.hit(ray(point3(0, 0, 0), vec3(0, 0, -1)), forward, record));
    assert(std::abs(record.t - 0.5) < 1e-12);

    auto glass = std::make_shared<dielectric>(1.5);
    auto air = std::make_shared<dielectric>(1.0 / 1.5);
    hittable_list hollow;
    hollow.add(std::make_shared<sphere>(point3(0, 0, -2), 0.5, glass));
    hollow.add(std::make_shared<sphere>(point3(0, 0, -2), 0.4, air));
    const ray through(point3(0, 0, 0), vec3(0, 0, -1));
    const double expected_distances[] = {1.5, 1.6, 2.4, 2.5};
    const bool expected_front_faces[] = {true, true, false, false};
    const std::shared_ptr<material> expected_materials[] = {glass, air, air, glass};
    auto minimum = 0.001;
    for (int i = 0; i < 4; ++i) {
        assert(hollow.hit(through, interval(minimum, infinity), record));
        assert(std::abs(record.t - expected_distances[i]) < 1e-12);
        assert(record.front_face == expected_front_faces[i]);
        assert(record.mat == expected_materials[i]);
        minimum = record.t + 0.001;
    }
    assert(!hollow.hit(through, interval(minimum, infinity), record));

    bool rejected = false;
    try {
        sphere invalid(point3(0, 0, 0), 0, diffuse);
    } catch (const std::invalid_argument&) {
        rejected = true;
    }
    assert(rejected);

    rejected = false;
    try {
        sphere invalid(point3(0, 0, 0), 1, nullptr);
    } catch (const std::invalid_argument&) {
        rejected = true;
    }
    assert(rejected);

    rejected = false;
    try {
        world.add(nullptr);
    } catch (const std::invalid_argument&) {
        rejected = true;
    }
    assert(rejected);
}
