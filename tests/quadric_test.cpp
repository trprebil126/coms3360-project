#include "../src/bvh.h"
#include "../src/material.h"
#include "../src/quadric.h"
#include "../src/transform.h"

#include <cassert>
#include <cmath>
#include <limits>
#include <memory>
#include <stdexcept>

int main() {
    auto mat = std::make_shared<lambertian>(color(0.5, 0.5, 0.5));
    const interval forward(0.001, infinity);
    auto ellipsoid = std::make_shared<quadric>(quadric_coefficients{1, 0.25, 1, 0, 0, 0, 0, 0, 0, -1},
        point3(-1, -2, -1), point3(1, 2, 1), mat);
    const quadric ellipsoid_from_radii(ellipsoid_coefficients(vec3(1, 2, 1)), point3(-1, -2, -1), point3(1, 2, 1), mat);
    hit_record hit;
    hit_record helper_hit;
    assert(ellipsoid->hit(ray(point3(0, 0, 3), vec3(0, 0, -1)), forward, hit));
    assert(ellipsoid_from_radii.hit(ray(point3(0, 0, 3), vec3(0, 0, -1)), forward, helper_hit));
    assert(helper_hit.t == hit.t && (helper_hit.normal - hit.normal).length_squared() == 0);
    assert(hit.t == 2 && hit.front_face && hit.mat == mat);
    assert((hit.normal - vec3(0, 0, 1)).length() < 1e-12);
    assert(hit.u == 0 && hit.v == 0);
    assert(ellipsoid->hit(ray(point3(0, 0, 0), vec3(0, 1, 0)), forward, hit));
    assert(hit.t == 2 && !hit.front_face && hit.normal.y() == -1);
    assert(ellipsoid->hit(ray(point3(1, 0, 3), vec3(0, 0, -1)), forward, hit));
    assert(hit.t == 3 && std::abs(hit.normal.x() + 1) < 1e-12);
    assert(!ellipsoid->hit(ray(point3(2, 0, 3), vec3(0, 0, -1)), forward, hit));
    assert(!ellipsoid->hit(ray(point3(0, 0, 3), vec3(0, 0, -1)), interval(0.001, 1.9), hit));
    assert(!ellipsoid->hit(ray(point3(0, 0, 3), vec3(0, 0, 0)), forward, hit));

    quadric cylinder(quadric_coefficients{1, 0, 1, 0, 0, 0, 0, 0, 0, -1}, point3(-1, 0, -1), point3(1, 2, 1), mat);
    quadric wide_cylinder(cylinder_coefficients(2), point3(-2, 0, -2), point3(2, 2, 2), mat);
    assert(wide_cylinder.hit(ray(point3(0, 1, 3), vec3(0, 0, -1)), forward, hit));
    assert(hit.t == 1 && hit.normal.z() == 1);
    assert(cylinder.hit(ray(point3(0, 1, 3), vec3(0, 0, -1)), forward, hit));
    assert(hit.t == 2 && hit.normal.z() == 1);
    assert(!cylinder.hit(ray(point3(0, 3, 3), vec3(0, 0, -1)), forward, hit));
    assert(!cylinder.hit(ray(point3(0, 3, 0), vec3(0, -1, 0)), forward, hit));
    // The first intersection is clipped out, but the second is within bounds.
    assert(cylinder.hit(ray(point3(0, -3, 3), vec3(0, 1, -1)), forward, hit));
    assert(hit.t == 4 && !hit.front_face);

    quadric paraboloid(quadric_coefficients{1, 0, 1, 0, 0, 0, 0, -1, 0, 0}, point3(-2, 0, -2), point3(2, 4, 2), mat);
    quadric helper_paraboloid(paraboloid_coefficients(), point3(-2, 0, -2), point3(2, 4, 2), mat);
    assert(paraboloid.hit(ray(point3(1, 0, 0), vec3(0, 1, 0)), forward, hit));
    assert(helper_paraboloid.hit(ray(point3(1, 0, 0), vec3(0, 1, 0)), forward, helper_hit));
    assert(helper_hit.t == hit.t && (helper_hit.normal - hit.normal).length_squared() == 0);
    assert(hit.t == 1 && (hit.normal - unit_vector(vec3(2, -1, 0))).length() < 1e-12);
    assert(paraboloid.hit(ray(point3(0, 2, 0), vec3(0, -1, 0)), forward, hit));
    assert(hit.t == 2 && hit.normal.y() == 1);
    quadric cone(quadric_coefficients{1, -1, 1, 0, 0, 0, 0, 0, 0, 0}, point3(-2, -2, -2), point3(2, 2, 2), mat);
    assert(!cone.hit(ray(point3(0, 2, 0), vec3(0, -1, 0)), forward, hit));

    quadric mixed(quadric_coefficients{1, 1, 1, 1, 0, 0, 0, 0, 0, -1}, point3(-2, -2, -2), point3(2, 2, 2), mat);
    assert(mixed.hit(ray(point3(0, 0.5, 3), vec3(0, 0, -1)), forward, hit));
    const auto expected = unit_vector(vec3(0.5, 1, 2 * std::sqrt(0.75)));
    assert((hit.normal - expected).length() < 1e-12);
    quadric all_terms(quadric_coefficients{1, 1, 1, 1, 2, 3, 1, 2, 3, -4}, point3(-3, -3, -3), point3(3, 3, 3), mat);
    assert(all_terms.hit(ray(point3(0, 0, 0), vec3(1, 1, 1)), forward, hit));
    const auto t = (std::sqrt(5.0) - 1) / 3;
    const auto gradient = vec3(5 * t + 1, 6 * t + 2, 7 * t + 3);
    assert(std::abs(hit.t - t) < 1e-12 && !hit.front_face);
    assert((hit.normal + unit_vector(gradient)).length() < 1e-12);

    const translate moved(ellipsoid, vec3(3, 0, 0));
    assert(moved.hit(ray(point3(3, 0, 3), vec3(0, 0, -1)), forward, hit));
    assert(hit.t == 2 && hit.point.x() == 3);
    hittable_list list;
    list.add(ellipsoid);
    list.add(std::make_shared<translate>(ellipsoid, vec3(3, 0, 0)));
    const bvh_node tree(list);
    for (int x = -4; x <= 8; ++x) {
        const ray r(point3(x * 0.5, 0, 3), vec3(0, 0, -1));
        hit_record direct, accelerated;
        const auto found = list.hit(r, forward, direct);
        assert(tree.hit(r, forward, accelerated) == found);
        if (found) assert(std::abs(direct.t - accelerated.t) < 1e-12);
    }

    bool rejected = false;
    for (double radius : {0.0, -1.0, infinity, std::numeric_limits<double>::quiet_NaN(),
                          std::numeric_limits<double>::denorm_min(), std::numeric_limits<double>::max()}) {
        rejected = false;
        try { ellipsoid_coefficients(vec3(1, radius, 1)); }
        catch (const std::invalid_argument&) { rejected = true; }
        assert(rejected);
        rejected = false;
        try { cylinder_coefficients(radius); }
        catch (const std::invalid_argument&) { rejected = true; }
        assert(rejected);
    }
    rejected = false;
    try { quadric bad({0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, point3(-1, -1, -1), point3(1, 1, 1), mat); }
    catch (const std::invalid_argument&) { rejected = true; }
    assert(rejected);
    rejected = false;
    try { quadric bad({1, 0, 1, 0, 0, 0, 0, 0, 0, -1}, point3(1, -1, -1), point3(-1, 1, 1), mat); }
    catch (const std::invalid_argument&) { rejected = true; }
    assert(rejected);
    rejected = false;
    try { quadric bad({1, 0, 1, 0, 0, 0, 0, 0, 0, -1}, point3(-1, -1, -1), point3(1, 1, 1), nullptr); }
    catch (const std::invalid_argument&) { rejected = true; }
    assert(rejected);
    rejected = false;
    try { quadric bad({1, 0, 1, 0, 0, 0, 0, 0, 0, infinity}, point3(-1, -1, -1), point3(1, 1, 1), mat); }
    catch (const std::invalid_argument&) { rejected = true; }
    assert(rejected);
}
