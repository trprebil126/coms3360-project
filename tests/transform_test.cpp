#include "../src/bvh.h"
#include "../src/material.h"
#include "../src/quad.h"
#include "../src/sphere.h"

#include <cassert>
#include <cmath>
#include <limits>
#include <memory>
#include <stdexcept>

class unbounded : public hittable {
  public:
    bool hit(const ray&, interval, hit_record&) const override { return false; }
};

int main() {
    auto mat = std::make_shared<lambertian>(color(0.5, 0.5, 0.5));
    auto block = box(point3(0, 0, 0), point3(2, 3, 4), mat);
    auto rotated = std::make_shared<rotate_y>(block, 90);
    auto placed = std::make_shared<translate>(rotated, vec3(10, 2, 20));
    const auto bounds = placed->bounding_box();
    assert(std::abs(bounds.x.min - 10) < 1e-12 && std::abs(bounds.x.max - 14) < 1e-12);
    assert(bounds.y.min == 2 && bounds.y.max == 5);
    assert(std::abs(bounds.z.min - 18) < 1e-12 && std::abs(bounds.z.max - 20) < 1e-12);

    hit_record hit;
    const interval forward(0.001, infinity);
    assert(placed->hit(ray(point3(16, 3, 19), vec3(-1, 0, 0), 0.5), forward, hit));
    assert(std::abs(hit.t - 2) < 1e-12 && hit.front_face);
    assert((hit.point - point3(14, 3, 19)).length() < 1e-12);
    assert((hit.normal - vec3(1, 0, 0)).length() < 1e-12);
    assert(hit.mat == mat);
    assert(std::abs(hit.u - 0.5) < 1e-12 && std::abs(hit.v - 1.0 / 3) < 1e-12);
    assert(placed->hit(ray(point3(12, 3, 19), vec3(1, 0, 0), 0.5), forward, hit));
    assert(!hit.front_face && (hit.normal - vec3(-1, 0, 0)).length() < 1e-12);

    auto moving = std::make_shared<sphere>(point3(0, 0, 0), point3(0, 0, 2), 0.5, mat);
    auto moved = std::make_shared<translate>(std::make_shared<rotate_y>(moving, 90),
                                             vec3(10, 0, 0));
    for (double time : {0.0, 0.5, 1.0, 1.5}) {
        assert(moved->hit(ray(point3(10 + 2 * time, 0, 3), vec3(0, 0, -1), time),
                          forward, hit));
        assert(std::abs(hit.t - 2.5) < 1e-12 && hit.front_face);
    }

    hittable_list objects;
    objects.add(placed);
    objects.add(moved);
    const bvh_node tree(objects);
    for (int x = 0; x <= 30; ++x) {
        for (int y = -5; y <= 15; ++y) {
            const ray r(point3(x * 0.5, y * 0.5, 30), vec3(0, 0, -1), 0.5);
            hit_record direct, accelerated;
            const bool first = objects.hit(r, forward, direct);
            const bool second = tree.hit(r, forward, accelerated);
            assert(first == second);
            if (first) {
                assert(std::abs(direct.t - accelerated.t) < 1e-12);
                assert((direct.normal - accelerated.normal).length() < 1e-12);
                assert(direct.mat == accelerated.mat);
            }
        }
    }
    const rotate_y infinite(std::make_shared<unbounded>(), 45);
    assert(std::isinf(infinite.bounding_box().x.min));
    assert(std::isinf(infinite.bounding_box().z.max));
    const rotate_y empty(std::make_shared<hittable_list>(), 45);
    assert(empty.bounding_box().x.min > empty.bounding_box().x.max);

    bool rejected = false;
    try { rotate_y invalid(nullptr, 0); } catch (const std::invalid_argument&) { rejected = true; }
    assert(rejected);
    rejected = false;
    try { translate invalid(nullptr, vec3(0, 0, 0)); }
    catch (const std::invalid_argument&) { rejected = true; }
    assert(rejected);
    rejected = false;
    try { rotate_y invalid(block, std::numeric_limits<double>::quiet_NaN()); }
    catch (const std::invalid_argument&) { rejected = true; }
    assert(rejected);
    rejected = false;
    try { translate invalid(block, vec3(infinity, 0, 0)); }
    catch (const std::invalid_argument&) { rejected = true; }
    assert(rejected);
}
