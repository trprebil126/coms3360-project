#include "../src/bvh.h"
#include "../src/material.h"
#include "../src/sphere.h"

#include <cassert>
#include <cmath>
#include <memory>
#include <stdexcept>

class counted_sphere : public hittable {
  public:
    counted_sphere(const point3& center, int& count, const std::shared_ptr<material>& mat)
        : object(center, 0.4, mat), count(count) {}

    bool hit(const ray& r, interval ray_t, hit_record& record) const override {
        ++count;
        return object.hit(r, ray_t, record);
    }

    aabb bounding_box() const override { return object.bounding_box(); }

  private:
    sphere object;
    int& count;
};

int main() {
    const interval forward(0.001, infinity);
    const aabb box(point3(-1, -1, -1), point3(1, 1, 1));
    assert(box.hit(ray(point3(0, 0, 3), vec3(0, 0, -1)), forward));
    assert(box.hit(ray(point3(1, 0, 3), vec3(0, 0, -1)), forward));
    assert(box.hit(ray(point3(0, 0, 0), vec3(-1, 0, 0)), forward));
    assert(!box.hit(ray(point3(2, 0, 3), vec3(0, 0, -1)), forward));
    assert(!box.hit(ray(point3(0, 0, 3), vec3(0, 0, 1)), forward));
    assert(!box.hit(ray(point3(0, 0, 3), vec3(0, 0, -1)), interval(0, 1)));
    assert(!box.hit(ray(point3(0, 0, 0), vec3(0, 0, 0)), interval(2, 1)));
    assert(!aabb().hit(ray(point3(0, 0, 0), vec3(1, 0, 0)), forward));

    auto mat = std::make_shared<lambertian>(color(0.5, 0.5, 0.5));
    const sphere moving(point3(0, 0, -2), point3(2, 1, -2), 0.5, mat);
    const auto motion_bounds = moving.bounding_box();
    assert(motion_bounds.x.min == -0.5 && motion_bounds.x.max == 2.5);
    assert(motion_bounds.y.min == -0.5 && motion_bounds.y.max == 1.5);
    assert(motion_bounds.z.min == -2.5 && motion_bounds.z.max == -1.5);

    hittable_list empty;
    bool rejected = false;
    try {
        bvh_node invalid(empty);
    } catch (const std::invalid_argument&) {
        rejected = true;
    }
    assert(rejected);

    hittable_list objects;
    objects.add(std::make_shared<sphere>(point3(0, 0, -2), point3(2, 1, -2), 0.5, mat));
    objects.add(std::make_shared<sphere>(point3(-1, 0, -4), 0.75, mat));
    objects.add(std::make_shared<sphere>(point3(2, 0, -5), 1.0, mat));
    const bvh_node tree(objects);
    hit_record extrapolated;
    assert(tree.hit(ray(point3(3, 1.5, 0), vec3(0, 0, -1), 1.5), forward, extrapolated));
    assert(std::abs(extrapolated.t - 1.5) < 1e-12);
    for (double time : {-0.5, 0.0, 0.25, 0.5, 1.0, 1.5}) {
        for (int x = -30; x <= 30; ++x) {
            for (int y = -15; y <= 15; ++y) {
                const ray r(point3(0, 0, 0), vec3(x * 0.04, y * 0.04, -1), time);
                hit_record linear_record, tree_record;
                const bool linear_hit = objects.hit(r, forward, linear_record);
                const bool tree_hit = tree.hit(r, forward, tree_record);
                assert(linear_hit == tree_hit);
                if (linear_hit) {
                    assert(std::abs(linear_record.t - tree_record.t) < 1e-12);
                    assert(std::abs(linear_record.u - tree_record.u) < 1e-12);
                    assert(std::abs(linear_record.v - tree_record.v) < 1e-12);
                    assert((linear_record.normal - tree_record.normal).length() < 1e-12);
                    assert(linear_record.front_face == tree_record.front_face);
                    assert(linear_record.mat == tree_record.mat);
                }
            }
        }
    }

    int calls = 0;
    hittable_list many;
    for (int i = 0; i < 128; ++i) {
        many.add(std::make_shared<counted_sphere>(point3(i * 3, 0, -5), calls, mat));
    }
    const bvh_node efficient(many);
    hit_record record;
    assert(efficient.hit(ray(point3(0, 0, 0), vec3(0, 0, -1), 0.5), forward, record));
    assert(calls < 16);

    calls = 0;
    hittable_list single;
    single.add(std::make_shared<counted_sphere>(point3(0, 0, -5), calls, mat));
    const bvh_node one(single);
    assert(one.hit(ray(point3(0, 0, 0), vec3(0, 0, -1), 0.5), forward, record));
    assert(calls == 1);
}
