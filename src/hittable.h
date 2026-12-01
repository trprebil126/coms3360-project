#ifndef HITTABLE_H
#define HITTABLE_H

#include "aabb.h"

#include <algorithm>
#include <cmath>
#include <memory>
#include <stdexcept>
#include <utility>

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
  public:
    virtual ~hittable() = default;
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

class translate : public hittable {
  public:
    translate(std::shared_ptr<hittable> object, const vec3& offset)
        : object(std::move(object)), offset(offset) {
        if (!this->object) throw std::invalid_argument("Object to translate can't be null");
        for (int i = 0; i < 3; ++i) {
            if (!std::isfinite(offset[i])) {
                throw std::invalid_argument("Translation must be finite");
            }
        }
        const auto bounds = this->object->bounding_box();
        bbox = aabb(interval(bounds.x.min + offset.x(), bounds.x.max + offset.x()),
                    interval(bounds.y.min + offset.y(), bounds.y.max + offset.y()),
                    interval(bounds.z.min + offset.z(), bounds.z.max + offset.z()));
    }

    bool hit(const ray& r, interval ray_t, hit_record& record) const override {
        const ray offset_r(r.origin() - offset, r.direction(), r.time());
        if (!object->hit(offset_r, ray_t, record)) return false;
        record.point += offset;
        return true;
    }

    aabb bounding_box() const override { return bbox; }

  private:
    std::shared_ptr<hittable> object;
    vec3 offset;
    aabb bbox;
};

class rotate_y : public hittable {
  public:
    rotate_y(std::shared_ptr<hittable> object, double angle) : object(std::move(object)) {
        if (!this->object) throw std::invalid_argument("Object to rotate can't be null");
        if (!std::isfinite(angle)) throw std::invalid_argument("Rotation angle must be finite");
        const auto radians = degrees_to_radians(std::remainder(angle, 360.0));
        sin_theta = std::sin(radians);
        cos_theta = std::cos(radians);
        const auto bounds = this->object->bounding_box();
        if (bounds.x.min > bounds.x.max || bounds.y.min > bounds.y.max ||
            bounds.z.min > bounds.z.max) {
            bbox = aabb();
        } else if (!std::isfinite(bounds.x.min) || !std::isfinite(bounds.x.max) ||
                   !std::isfinite(bounds.z.min) || !std::isfinite(bounds.z.max)) {
            bbox = aabb(interval::universe, bounds.y, interval::universe);
        } else {
            double min_x = infinity, max_x = -infinity;
            double min_z = infinity, max_z = -infinity;
            for (double x : {bounds.x.min, bounds.x.max}) {
                for (double z : {bounds.z.min, bounds.z.max}) {
                    const auto rotated_x = cos_theta * x + sin_theta * z;
                    const auto rotated_z = -sin_theta * x + cos_theta * z;
                    if (!std::isfinite(rotated_x) || !std::isfinite(rotated_z)) {
                        throw std::invalid_argument("Rotated box bounds must be finite");
                    }
                    min_x = std::min(min_x, rotated_x);
                    max_x = std::max(max_x, rotated_x);
                    min_z = std::min(min_z, rotated_z);
                    max_z = std::max(max_z, rotated_z);
                }
            }
            bbox = aabb(interval(min_x, max_x), bounds.y, interval(min_z, max_z));
        }
    }

    bool hit(const ray& r, interval ray_t, hit_record& record) const override {
        const auto& p = r.origin();
        const auto& d = r.direction();
        const point3 origin(cos_theta * p.x() - sin_theta * p.z(), p.y(),
                            sin_theta * p.x() + cos_theta * p.z());
        const vec3 direction(cos_theta * d.x() - sin_theta * d.z(), d.y(),
                             sin_theta * d.x() + cos_theta * d.z());
        if (!object->hit(ray(origin, direction, r.time()), ray_t, record)) return false;

        const auto point = record.point;
        const auto normal = record.normal;
        record.point = point3(cos_theta * point.x() + sin_theta * point.z(), point.y(),
                              -sin_theta * point.x() + cos_theta * point.z());
        record.normal = vec3(cos_theta * normal.x() + sin_theta * normal.z(), normal.y(),
                             -sin_theta * normal.x() + cos_theta * normal.z());
        return true;
    }

    aabb bounding_box() const override { return bbox; }

  private:
    std::shared_ptr<hittable> object;
    double sin_theta, cos_theta;
    aabb bbox;
};

#endif
