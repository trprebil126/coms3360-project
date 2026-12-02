#ifndef HITTABLE_H
#define HITTABLE_H

#include "aabb.h"

#include <memory>
#include <stdexcept>

class material;

struct hit_record {
    point3 point;
    vec3 normal;
    std::shared_ptr<material> mat;
    double t;
    double u = 0;
    double v = 0;
    bool front_face;

    void set_face_normal(const ray& r, const vec3& outward_normal) {
        front_face = dot(r.direction(), outward_normal) < 0;
        normal = front_face ? outward_normal : -outward_normal;
    }
};

class hittable {
  public: virtual ~hittable() = default;
    virtual bool hit(const ray& r, interval ray_t, hit_record& record) const = 0;
    virtual aabb bounding_box() const {
        return aabb(interval::universe, interval::universe, interval::universe);
    }
    virtual double pdf_value(const point3&, const vec3&) const {
        throw std::logic_error("Object doesn't support PDF sampling");
    }
    virtual vec3 random(const point3&) const {
        throw std::logic_error("Object doesn't support PDF sampling");
    }
};

#endif
