#include "../src/hittable_list.h"
#include "../src/sphere.h"

#include <cassert>
#include <cmath>
#include <limits>
#include <memory>
#include <stdexcept>

int main() {
    const auto infinity = std::numeric_limits<double>::infinity();
    const sphere ball(point3(0, 0, -1), 0.5);
    hit_record record;

    const interval forward(0, infinity);
    assert(ball.hit(ray(point3(0, 0, 0), vec3(0, 0, -1)), forward, record));
    assert(std::abs(record.t - 0.5) < 1e-12);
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

    hittable_list world;
    world.add(std::make_shared<sphere>(point3(0, 0, -2), 0.5));
    world.add(std::make_shared<sphere>(point3(0, 0, -1), 0.5));
    assert(world.hit(ray(point3(0, 0, 0), vec3(0, 0, -1)), forward, record));
    assert(std::abs(record.t - 0.5) < 1e-12);

    bool rejected = false;
    try {
        sphere invalid(point3(0, 0, 0), 0);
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
