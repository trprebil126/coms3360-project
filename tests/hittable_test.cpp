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
    assert(std::abs(record.u - 0.25) < 1e-12 && std::abs(record.v - 0.5) < 1e-12);

    assert(ball.hit(ray(point3(0, 0, -1), vec3(1, 0, 0)), forward, record));
    assert(std::abs(record.t - 0.5) < 1e-12);
    assert(!record.front_face && std::abs(record.normal.x() + 1) < 1e-12);
    assert(std::abs(record.u - 0.5) < 1e-12 && std::abs(record.v - 0.5) < 1e-12);

    const sphere uv_ball(point3(3, 4, 5), 2, diffuse);
    const vec3 directions[] = {vec3(1, 0, 0), vec3(0, 0, 1), vec3(0, 0, -1),
                               vec3(0, 1, 0), vec3(0, -1, 0)};
    const double expected_u[] = {0.5, 0.25, 0.75, 0.5, 0.5};
    const double expected_v[] = {0.5, 0.5, 0.5, 1.0, 0.0};
    for (int i = 0; i < 5; ++i) {
        const ray inside(point3(3, 4, 5), directions[i]);
        assert(uv_ball.hit(inside, forward, record));
        assert(!record.front_face);
        assert(std::abs(record.u - expected_u[i]) < 1e-12);
        assert(std::abs(record.v - expected_v[i]) < 1e-12);
        const ray outside(point3(3, 4, 5) + 4 * directions[i], -directions[i]);
        assert(uv_ball.hit(outside, forward, record));
        assert(record.front_face);
        assert(std::abs(record.u - expected_u[i]) < 1e-12);
        assert(std::abs(record.v - expected_v[i]) < 1e-12);
    }
    assert(uv_ball.hit(ray(point3(3, 4, 5), vec3(-1, 0, 0)), forward, record));
    assert((std::abs(record.u) < 1e-12 || std::abs(record.u - 1) < 1e-12)
           && std::abs(record.v - 0.5) < 1e-12);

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
        assert(std::abs(record.u - 0.25) < 1e-12 && std::abs(record.v - 0.5) < 1e-12);
        assert(record.mat == diffuse);
    }
    assert(!moving.hit(ray(point3(0, 0, 0), vec3(0, 0, -1), 1.0), forward, record));
    assert(ball.hit(ray(point3(0, 0, 0), vec3(0, 0, -1), 1.0), forward, record));
    assert(std::abs(record.t - 0.5) < 1e-12);

    const point3 origin(0, 0, 0);
    const auto expected_pdf = 1 / (2 * pi * (1 - std::sqrt(0.75)));
    assert(std::abs(ball.pdf_value(origin, vec3(0, 0, -1)) - expected_pdf) < 1e-12);
    assert(std::abs(ball.pdf_value(origin, vec3(0, 0, -10)) - expected_pdf) < 1e-12);
    assert(ball.pdf_value(origin, vec3(0, 1, 0)) == 0);
    assert(ball.pdf_value(origin, vec3(0, 0, 1)) == 0);
    double cosine_sum = 0;
    for (int i = 0; i < 20000; ++i) {
        const auto direction = ball.random(origin);
        assert(std::abs(direction.length() - 1) < 1e-12);
        assert(ball.hit(ray(origin, direction), forward, record));
        assert(std::abs(ball.pdf_value(origin, direction) - expected_pdf) < 1e-12);
        cosine_sum += -direction.z();
    }
    assert(std::abs(cosine_sum / 20000 - (1 + std::sqrt(0.75)) / 2) < 0.003);
    const point3 inside(0, 0, -1);
    vec3 inside_sum;
    for (int i = 0; i < 20000; ++i) {
        const auto direction = ball.random(inside);
        assert(std::abs(ball.pdf_value(inside, direction) - 1 / (4 * pi)) < 1e-12);
        inside_sum += direction;
    }
    assert((inside_sum / 20000).length() < 0.03);
    const point3 surface(0, 0, -0.5);
    assert(std::abs(ball.pdf_value(surface, vec3(0, 0, -1)) - 1 / (2 * pi)) < 1e-12);
    assert(ball.pdf_value(surface, vec3(0, 0, 1)) == 0);
    for (int i = 0; i < 1000; ++i) {
        const auto direction = ball.random(surface);
        assert(direction.z() <= 0);
        assert(std::abs(ball.pdf_value(surface, direction) - 1 / (2 * pi)) < 1e-12);
    }
    const sphere distant(point3(0, 0, -1000000), 1, diffuse);
    const auto distant_pdf = distant.pdf_value(origin, vec3(0, 0, -1));
    assert(std::isfinite(distant_pdf) && std::abs(distant_pdf / (1e12 / pi) - 1) < 1e-10);
    for (const auto invalid : {vec3(0, 0, 0), vec3(infinity, 0, 0),
                               vec3(std::numeric_limits<double>::quiet_NaN(), 0, 0)}) {
        bool invalid_rejected = false;
        try { ball.pdf_value(origin, invalid); }
        catch (const std::invalid_argument&) { invalid_rejected = true; }
        assert(invalid_rejected);
    }
    bool moving_rejected = false;
    try { moving.random(origin); }
    catch (const std::logic_error&) { moving_rejected = true; }
    assert(moving_rejected);
    moving_rejected = false;
    try { moving.pdf_value(origin, vec3(0, 0, -1)); }
    catch (const std::logic_error&) { moving_rejected = true; }
    assert(moving_rejected);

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
