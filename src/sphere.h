#ifndef SPHERE_H
#define SPHERE_H

#include "hittable.h"

#include <cmath>
#include <memory>
#include <stdexcept>
#include <utility>

class sphere : public hittable {
  public:
    sphere(const point3& center, double radius, std::shared_ptr<material> mat)
        : sphere(center, center, radius, std::move(mat)) {}

    sphere(const point3& center1, const point3& center2, double radius,
           std::shared_ptr<material> mat)
        : center(center1, center2 - center1), radius(radius), mat(std::move(mat)) {
        if (!(radius > 0) || !std::isfinite(radius)) {
            throw std::invalid_argument("Sphere radius must be positive and finite");
        }
        if (!this->mat) {
            throw std::invalid_argument("Sphere material must not be null");
        }
    }

    bool hit(const ray& r, interval ray_t, hit_record& record) const override {
        const auto current_center = center.at(r.time());
        auto oc = r.origin() - current_center;
        auto a = r.direction().length_squared();
        if (a == 0) {
            return false;
        }

        auto half_b = dot(oc, r.direction());
        auto c = oc.length_squared() - radius * radius;
        auto discriminant = half_b * half_b - a * c;
        if (discriminant < 0) {
            return false;
        }

        auto root = std::sqrt(discriminant);
        auto t = (-half_b - root) / a;
        if (!ray_t.surrounds(t)) {
            t = (-half_b + root) / a;
            if (!ray_t.surrounds(t)) {
                return false;
            }
        }

        record.t = t;
        record.point = r.at(t);
        record.mat = mat;
        auto outward_normal = (record.point - current_center) / radius;
        record.set_face_normal(r, outward_normal);
        return true;
    }

    aabb bounding_box() const override {
        const vec3 extent(radius, radius, radius);
        const auto start = center.at(0);
        const auto end = center.at(1);
        return aabb(aabb(start - extent, start + extent),
                    aabb(end - extent, end + extent));
    }

  private:
    ray center;
    double radius;
    std::shared_ptr<material> mat;
};

#endif
