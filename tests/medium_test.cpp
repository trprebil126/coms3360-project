#include "scatter_helper.h"
#include "../src/bvh.h"
#include "../src/constant_medium.h"
#include "../src/quad.h"
#include "../src/sphere.h"

#include <cassert>
#include <cmath>
#include <limits>
#include <memory>
#include <stdexcept>

class position_texture : public texture {
  public:
    color value(double u, double v, const point3& p) const override {
        return color(u, v, p.z());
    }
};

int main() {
    auto mat = std::make_shared<lambertian>(color(1, 1, 1));
    auto boundary = std::make_shared<sphere>(point3(0, 0, 0), 1, mat);
    auto medium = std::make_shared<constant_medium>(boundary, 1, color(0.2, 0.4, 0.6));
    const ray through(point3(0, 0, -2), vec3(0, 0, 1), 0.37);
    hit_record hit;
    int collisions = 0;
    for (int i = 0; i < 20000; ++i) {
        if (medium->hit(through, interval(0.001, infinity), hit)) {
            ++collisions;
            assert(hit.t >= 1 && hit.t < 3);
            assert(hit.u == 0 && hit.v == 0);
            color attenuation;
            ray scattered;
            assert(sample_scatter(*hit.mat, through, hit, attenuation, scattered));
            assert((attenuation - color(0.2, 0.4, 0.6)).length_squared() == 0);
            assert(std::abs(scattered.direction().length() - 1) < 1e-12);
            assert(scattered.time() == through.time());
        }
    }
    assert(collisions > 16900 && collisions < 17700);
    assert(!medium->hit(ray(point3(3, 0, -2), vec3(0, 0, 1)), interval(0, infinity), hit));
    assert(!medium->hit(ray(point3(0, 0, 0), vec3(0, 0, 0)), interval(0, infinity), hit));
    assert(!medium->hit(through, interval(0, 0.5), hit));
    assert(!medium->hit(ray(point3(0, 0, 2), vec3(0, 0, 1)), interval::universe, hit));

    int clipped_collisions = 0;
    for (int i = 0; i < 20000; ++i) {
        if (medium->hit(through, interval(1.5, 2.0), hit)) {
            ++clipped_collisions;
            assert(hit.t >= 1.5 && hit.t < 2.0);
        }
    }
    assert(clipped_collisions > 7400 && clipped_collisions < 8400);

    constant_medium dense(boundary, 1000, std::make_shared<position_texture>());
    assert(dense.hit(ray(point3(0, 0, 0), vec3(0, 0, 2), 0.5), interval(0, infinity), hit));
    assert(hit.t >= 0 && hit.t < 0.5);
    color attenuation;
    ray scattered;
    assert(sample_scatter(*hit.mat, through, hit, attenuation, scattered));
    assert(attenuation.x() == 0 && attenuation.y() == 0 && attenuation.z() == hit.point.z());

    hit.u = 0.25;
    hit.v = 0.75;
    isotropic phase(std::make_shared<position_texture>());
    assert(sample_scatter(phase, through, hit, attenuation, scattered));
    assert(attenuation.x() == 0.25 && attenuation.y() == 0.75 && attenuation.z() == hit.point.z());
    int positive = 0;
    hit.normal = vec3(0, 0, 1);
    for (int i = 0; i < 10000; ++i) {
        assert(sample_scatter(phase, through, hit, attenuation, scattered));
        if (scattered.direction().z() > 0) ++positive;
    }
    assert(positive > 4700 && positive < 5300);

    auto cube = box(point3(-1, -1, -1), point3(1, 1, 1), mat);
    auto cube_medium = std::make_shared<constant_medium>(cube, 1000, color(1, 1, 1));
    hittable_list world;
    world.add(cube_medium);
    bvh_node tree(world);
    assert(tree.hit(through, interval(0.001, infinity), hit));
    assert(hit.t >= 1 && hit.t < 3);
    const auto bounds = cube_medium->bounding_box();
    assert(bounds.x.min == -1 && bounds.x.max == 1);
    assert(bounds.y.min == -1 && bounds.y.max == 1);
    assert(bounds.z.min == -1 && bounds.z.max == 1);

    hittable_list occluded;
    occluded.add(cube_medium);
    occluded.add(std::make_shared<sphere>(point3(0, 0, -1.5), 0.25, mat));
    for (int i = 0; i < 100; ++i) {
        assert(occluded.hit(through, interval(0.001, infinity), hit));
        assert(std::abs(hit.t - 0.25) < 1e-12 && hit.mat == mat);
    }

    for (double invalid : {0.0, -1.0, infinity, std::numeric_limits<double>::quiet_NaN(),
                           std::numeric_limits<double>::denorm_min()}) {
        bool rejected = false;
        try { constant_medium bad(boundary, invalid, color(1, 1, 1)); }
        catch (const std::invalid_argument&) { rejected = true; }
        assert(rejected);
    }
    bool rejected = false;
    try { constant_medium bad(nullptr, 1, color(1, 1, 1)); }
    catch (const std::invalid_argument&) { rejected = true; }
    assert(rejected);
    rejected = false;
    try { constant_medium bad(boundary, 1, std::shared_ptr<texture>()); }
    catch (const std::invalid_argument&) { rejected = true; }
    assert(rejected);
}
