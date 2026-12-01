#define STB_IMAGE_IMPLEMENTATION
#include "../src/bvh.h"
#include "../src/material.h"
#include "../src/triangle.h"

#include <cassert>
#include <cmath>
#include <limits>
#include <memory>
#include <stdexcept>

int main() {
    auto image = std::make_shared<image_texture>("tests/image_fixture.pnm");
    auto surface = std::make_shared<lambertian>(image);
    auto tri = std::make_shared<triangle>(
        point3(0, 0, -2), point3(2, 0, -2), point3(0, 2, -2),
        triangle::uv{0.1, 0.2}, triangle::uv{0.9, 0.2}, triangle::uv{0.1, 1.0}, surface);
    const interval forward(0.001, infinity);
    hit_record hit;
    const ray front(point3(0.5, 0.5, 0), vec3(0, 0, -1), 0.4);
    assert(tri->hit(front, forward, hit));
    assert(hit.t == 2 && hit.front_face && hit.mat == surface);
    assert((hit.normal - vec3(0, 0, 1)).length_squared() == 0);
    assert(std::abs(hit.u - 0.3) < 1e-12 && std::abs(hit.v - 0.4) < 1e-12);
    scatter_record scattered;
    assert(hit.mat->scatter(front, hit, scattered));
    assert((scattered.attenuation - image->value(0.3, 0.4, hit.point)).length_squared() == 0);
    assert(tri->hit(ray(point3(0.5, 0.5, -4), vec3(0, 0, 1)), forward, hit));
    assert(!hit.front_face && hit.normal.z() == -1);
    assert(std::abs(hit.u - 0.3) < 1e-12 && std::abs(hit.v - 0.4) < 1e-12);
    const point3 vertices[] = {point3(0, 0, 0), point3(2, 0, 0), point3(0, 2, 0)};
    const triangle::uv uvs[] = {{0.1, 0.2}, {0.9, 0.2}, {0.1, 1.0}};
    for (int i = 0; i < 3; ++i) {
        assert(tri->hit(ray(vertices[i], vec3(0, 0, -1)), forward, hit));
        assert(std::abs(hit.u - uvs[i][0]) < 1e-12);
        assert(std::abs(hit.v - uvs[i][1]) < 1e-12);
    }
    assert(tri->hit(ray(point3(1, 1, 0), vec3(0, 0, -1)), forward, hit));
    assert(!tri->hit(ray(point3(1.1, 1.1, 0), vec3(0, 0, -1)), forward, hit));
    assert(!tri->hit(ray(point3(-0.1, 0.1, 0), vec3(0, 0, -1)), forward, hit));
    assert(!tri->hit(ray(point3(0, 0, 0), vec3(1, 0, 0)), forward, hit));
    assert(!tri->hit(ray(point3(0, 0, 0), vec3(0, 0, 0)), forward, hit));
    assert(!tri->hit(front, interval(0.001, 1.9), hit));
    assert(tri->hit(front, interval(2, 2), hit));
    assert(tri->hit(ray(point3(0.5, 0.5, 0), vec3(0, 0, -1e-10)), forward, hit));
    assert(std::abs(hit.t - 2e10) < 1e-4);

    const auto bounds = tri->bounding_box();
    assert(bounds.x.min == 0 && bounds.x.max == 2);
    assert(bounds.y.min == 0 && bounds.y.max == 2);
    assert(bounds.z.min == -2 && bounds.z.max == -2);
    hittable_list world;
    world.add(tri);
    world.add(std::make_shared<triangle>(point3(0, 0, -4), point3(2, 0, -4),
                                         point3(0, 2, -4), surface));
    const bvh_node tree(world);
    for (int x = -2; x <= 22; ++x) {
        for (int y = -2; y <= 22; ++y) {
            const ray r(point3(x / 10.0, y / 10.0, 0), vec3(0, 0, -1));
            hit_record direct, accelerated;
            const auto direct_hit = world.hit(r, forward, direct);
            assert(tree.hit(r, forward, accelerated) == direct_hit);
            if (direct_hit) {
                assert(direct.t == accelerated.t);
                assert(direct.u == accelerated.u && direct.v == accelerated.v);
            }
        }
    }
    const translate moved(tri, vec3(5, 0, 0));
    assert(moved.hit(ray(point3(5.5, 0.5, 0), vec3(0, 0, -1)), forward, hit));
    assert(std::abs(hit.u - 0.3) < 1e-12 && std::abs(hit.v - 0.4) < 1e-12);
    triangle default_uv(point3(0, 0, -2), point3(2, 0, -2), point3(0, 2, -2), surface);
    assert(default_uv.hit(front, forward, hit));
    assert(hit.u == 0.25 && hit.v == 0.25);
    triangle tilted(point3(0, 0, 0), point3(1, 0, 1), point3(0, 1, 1), surface);
    assert(tilted.hit(ray(point3(0.25, 0.25, 2), vec3(0, 0, -1)), forward, hit));
    assert(std::abs(hit.t - 1.5) < 1e-12 && hit.u == 0.25 && hit.v == 0.25);

    bool rejected = false;
    try { triangle bad(point3(0, 0, 0), point3(1, 0, 0), point3(2, 0, 0), surface); }
    catch (const std::invalid_argument&) { rejected = true; }
    assert(rejected);
    rejected = false;
    try { triangle bad(point3(0, 0, 0), point3(1, 0, 0), point3(0, 1, 0), nullptr); }
    catch (const std::invalid_argument&) { rejected = true; }
    assert(rejected);
    rejected = false;
    try { triangle bad(point3(infinity, 0, 0), point3(1, 0, 0), point3(0, 1, 0), surface); }
    catch (const std::invalid_argument&) { rejected = true; }
    assert(rejected);
    rejected = false;
    try {
        triangle bad(point3(0, 0, 0), point3(1, 0, 0), point3(0, 1, 0),
                     triangle::uv{0, 0}, triangle::uv{infinity, 0}, triangle::uv{0, 1}, surface);
    } catch (const std::invalid_argument&) { rejected = true; }
    assert(rejected);
}
