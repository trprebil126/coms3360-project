#ifndef HITTABLE_LIST_H
#define HITTABLE_LIST_H

#include "hittable.h"

#include <algorithm>
#include <memory>
#include <stdexcept>
#include <utility>
#include <vector>

class hittable_list : public hittable {
  public:
    void add(std::shared_ptr<hittable> object) {
        if (!object) {
            throw std::invalid_argument("Can't add a null object");
        }
        objects.push_back(std::move(object));
    }

    bool hit(const ray& r, interval ray_t, hit_record& record) const override {
        hit_record candidate;
        bool hit_anything = false;
        auto closest = ray_t.max;

        for (const auto& object : objects) {
            if (object->hit(r, interval(ray_t.min, closest), candidate)) {
                hit_anything = true;
                closest = candidate.t;
                record = candidate;
            }
        }
        return hit_anything;
    }

    aabb bounding_box() const override {
        aabb bounds;
        for (const auto& object : objects) {
            bounds = aabb(bounds, object->bounding_box());
        }
        return bounds;
    }

    double pdf_value(const point3& origin, const vec3& direction) const override {
        if (objects.empty()) throw std::logic_error("Can't sample an empty list");
        const auto weight = 1.0 / objects.size();
        double sum = 0;
        for (const auto& object : objects) {
            sum += weight * object->pdf_value(origin, direction);
        }
        return sum;
    }

    vec3 random(const point3& origin) const override {
        if (objects.empty()) throw std::logic_error("Can't sample an empty list");
        const auto index = std::min(static_cast<std::size_t>(random_double() * objects.size()),
                                    objects.size() - 1);
        return objects[index]->random(origin);
    }

    const std::vector<std::shared_ptr<hittable>>& get_objects() const {
        return objects;
    }

  private:
    std::vector<std::shared_ptr<hittable>> objects;
};

#endif
