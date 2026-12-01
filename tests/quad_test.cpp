#include "../src/bvh.h"
#include "../src/material.h"
#include "../src/quad.h"
#include "../src/pdf.h"

#include <cassert>
#include <cmath>
#include <limits>
#include <memory>
#include <stdexcept>

int main() {
    auto mat = std::make_shared<lambertian>(color(0.5, 0.4, 0.3));
    const quad surface(point3(-1, -2, -3), vec3(2, 0, 0), vec3(1, 4, 0), mat);
    const interval forward(0.001, infinity);
    hit_record hit;
    const ray front(point3(0, 0, 0), vec3(0, 0, -1), 0.5);
    assert(surface.hit(front, forward, hit));
    assert(std::abs(hit.t - 3) < 1e-12);
    assert(std::abs(hit.u - 0.25) < 1e-12 && std::abs(hit.v - 0.5) < 1e-12);
    assert(hit.front_face && hit.normal.z() == 1 && hit.mat == mat);
    assert(std::abs(surface.pdf_value(point3(0, 0, 0), vec3(0, 0, -1)) - 9.0 / 8) < 1e-12);
    assert(std::abs(surface.pdf_value(point3(0, 0, 0), vec3(0, 0, -10)) - 9.0 / 8) < 1e-12);
    assert(std::abs(surface.pdf_value(point3(0, 0, 0), vec3(0.5, 0, -3))
                    - 9.25 * std::sqrt(9.25) / 24) < 1e-12);
    assert(surface.pdf_value(point3(0, 0, 0), vec3(0, 0, 1)) == 0);
    assert(surface.pdf_value(point3(0, 0, 0), vec3(1, 0, 0)) == 0);
    hittable_pdf sampling(surface, point3(0, 0, 0));
    double u_sum = 0, v_sum = 0;
    for (int i = 0; i < 10000; ++i) {
        const auto direction = sampling.generate();
        hit_record sampled;
        assert(surface.hit(ray(point3(0, 0, 0), direction), forward, sampled));
        assert(sampled.u >= 0 && sampled.u <= 1 && sampled.v >= 0 && sampled.v <= 1);
        assert(sampling.value(direction) > 0);
        u_sum += sampled.u;
        v_sum += sampled.v;
    }
    assert(std::abs(u_sum / 10000 - 0.5) < 0.02);
    assert(std::abs(v_sum / 10000 - 0.5) < 0.02);
    bool invalid_direction = false;
    try { surface.pdf_value(point3(0, 0, 0), vec3(0, 0, 0)); }
    catch (const std::invalid_argument&) { invalid_direction = true; }
    assert(invalid_direction);

    assert(surface.hit(ray(point3(0, 0, -5), vec3(0, 0, 1)), forward, hit));
    assert(!hit.front_face && hit.normal.z() == -1);
    assert(std::abs(hit.u - 0.25) < 1e-12 && std::abs(hit.v - 0.5) < 1e-12);
    assert(surface.hit(ray(point3(-1, -2, 0), vec3(0, 0, -1)), forward, hit));
    assert(hit.u == 0 && hit.v == 0);
    assert(surface.hit(ray(point3(2, 2, 0), vec3(0, 0, -1)), forward, hit));
    assert(hit.u == 1 && hit.v == 1);
    assert(!surface.hit(ray(point3(2.1, 2, 0), vec3(0, 0, -1)), forward, hit));
    assert(!surface.hit(ray(point3(0, 0, 0), vec3(1, 0, 0)), forward, hit));
    assert(!surface.hit(front, interval(0.001, 2.9), hit));
    assert(surface.hit(front, interval(3, 3), hit));

    const auto bounds = surface.bounding_box();
    assert(bounds.x.min == -1 && bounds.x.max == 2);
    assert(bounds.y.min == -2 && bounds.y.max == 2);
    assert(bounds.z.min == -3 && bounds.z.max == -3);
    assert(bounds.hit(front, forward));

    const auto block = box(point3(2, 3, 4), point3(0, 0, 0), mat);
    assert(block->get_objects().size() == 6);
    const auto block_bounds = block->bounding_box();
    assert(block_bounds.x.min == 0 && block_bounds.x.max == 2);
    assert(block_bounds.y.min == 0 && block_bounds.y.max == 3);
    assert(block_bounds.z.min == 0 && block_bounds.z.max == 4);
    const point3 origins[] = {point3(1, 1, 6), point3(4, 1, 2), point3(1, 1, -2),
                              point3(-2, 1, 2), point3(1, 5, 2), point3(1, -2, 2)};
    const vec3 normals[] = {vec3(0, 0, 1), vec3(1, 0, 0), vec3(0, 0, -1),
                            vec3(-1, 0, 0), vec3(0, 1, 0), vec3(0, -1, 0)};
    for (int i = 0; i < 6; ++i) {
        assert(block->hit(ray(origins[i], -normals[i]), forward, hit));
        assert(hit.front_face && (hit.normal - normals[i]).length_squared() == 0);
        assert(hit.mat == mat);
        assert(block->hit(ray(point3(1, 1, 2), normals[i]), forward, hit));
        assert(!hit.front_face && (hit.normal + normals[i]).length_squared() == 0);
    }
    assert(!block->hit(ray(point3(3, 4, 6), vec3(0, 0, -1)), forward, hit));
    const bvh_node block_tree(*block);
    assert(block_tree.hit(ray(point3(1, 1, 6), vec3(0, 0, -1), 0.5), forward, hit));
    assert(hit.front_face && hit.normal.z() == 1 && hit.t == 2);

    hittable_list world;
    world.add(std::make_shared<quad>(surface));
    world.add(std::make_shared<quad>(point3(-1, -2, -5), vec3(2, 0, 0),
                                     vec3(1, 4, 0), mat));
    const bvh_node tree(world);
    for (int x = -30; x <= 30; ++x) {
        for (int y = -30; y <= 30; ++y) {
            const ray r(point3(x * 0.1, y * 0.1, 0), vec3(0, 0, -1), 0.5);
            hit_record direct, accelerated;
            const auto direct_hit = world.hit(r, forward, direct);
            const auto tree_hit = tree.hit(r, forward, accelerated);
            assert(direct_hit == tree_hit);
            if (direct_hit) {
                assert(direct.t == accelerated.t);
                assert(direct.u == accelerated.u && direct.v == accelerated.v);
                assert(direct.mat == accelerated.mat);
            }
        }
    }

    bool rejected = false;
    try {
        quad invalid(point3(0, 0, 0), vec3(1, 0, 0), vec3(2, 0, 0), mat);
    } catch (const std::invalid_argument&) {
        rejected = true;
    }
    assert(rejected);
    rejected = false;
    try {
        box(point3(0, 0, 0), point3(1, 0, 1), mat);
    } catch (const std::invalid_argument&) {
        rejected = true;
    }
    assert(rejected);
    rejected = false;
    try {
        box(point3(0, 0, 0), point3(1, 1, 1), nullptr);
    } catch (const std::invalid_argument&) {
        rejected = true;
    }
    assert(rejected);
    rejected = false;
    try {
        quad invalid(point3(0, 0, 0), vec3(1, 0, 0), vec3(0, 1, 0), nullptr);
    } catch (const std::invalid_argument&) {
        rejected = true;
    }
    assert(rejected);
    rejected = false;
    try {
        quad invalid(point3(0, 0, 0), vec3(infinity, 0, 0), vec3(0, 1, 0), mat);
    } catch (const std::invalid_argument&) {
        rejected = true;
    }
    assert(rejected);
}
