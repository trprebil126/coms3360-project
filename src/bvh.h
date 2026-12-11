#ifndef BVH_H
#define BVH_H

#include "hittable_list.h"

#include <algorithm>
#include <memory>
#include <stdexcept>
#include <vector>

class bvh_node : public hittable {
  public: explicit bvh_node(const hittable_list& list) {
        auto objects = list.get_objects();
        if (objects.empty()) {
            throw std::invalid_argument("Can't build a BVH from empty list");
        }
        build(objects, 0, objects.size());
    }

    bool hit(const ray& r, interval ray_t, hit_record& rec) const override {
        // Moving-sphere bounds cover the shutter interval only.
        if (r.time() >= 0 && r.time() <= 1 && !bounds.hit(r, ray_t)) return false;
        const bool hit_left = left->hit(r, ray_t, rec);
        // dont look past a closer hit on the left
        const bool hit_right = right && right->hit(r, interval(ray_t.min, hit_left ? rec.t : ray_t.max), rec);
        return hit_left || hit_right;
    }

    aabb bounding_box() const override { return bounds; }

  private: bvh_node(std::vector<std::shared_ptr<hittable>>& objects, size_t start, size_t end) {
        build(objects, start, end);
    }

    void build(std::vector<std::shared_ptr<hittable>>& objects, size_t start, size_t end) {
        for (auto i = start; i < end; ++i) {
            bounds = aabb(bounds, objects[i]->bounding_box());
        }
        const auto span = end - start;
        if (span == 1) {
            left = objects[start];
            return;
        }
        const auto axis = bounds.longest_axis();
        auto begin = objects.begin() + start;
        auto middle = begin + span / 2;
        auto finish = objects.begin() + end;
        //split along the longest axis
        std::nth_element(begin, middle, finish, [axis](const auto& a, const auto& b) {
            return a->bounding_box().axis_interval(axis).min < b->bounding_box().axis_interval(axis).min;
        });
        if (span == 2) {
            left = objects[start];
            right = objects[start + 1];
        } else {
            const auto mid = start + span / 2;
            left = std::shared_ptr<bvh_node>(new bvh_node(objects, start, mid));
            right = std::shared_ptr<bvh_node>(new bvh_node(objects, mid, end));
        }
    }

    std::shared_ptr<hittable> left;
    std::shared_ptr<hittable> right;
    aabb bounds;
};

#endif
