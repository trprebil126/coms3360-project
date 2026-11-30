#ifndef SPHERE_H
#define SPHERE_H

#include "hittable.h"

#include <cmath>
#include <stdexcept>

class sphere : public hittable {
  public:
    sphere(const point3& center, double radius) : center(center), radius(radius) {
        if (!(radius > 0) || !std::isfinite(radius)) {
            throw std::invalid_argument("Sphere radius must be positive and finite");
        }
    }

    bool hit(const ray& r, interval ray_t, hit_record& record) const override {
        auto oc = r.origin() - center;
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
        auto outward_normal = (record.point - center) / radius;
        record.set_face_normal(r, outward_normal);
        return true;
    }

  private:
    point3 center;
    double radius;
};

#endif
