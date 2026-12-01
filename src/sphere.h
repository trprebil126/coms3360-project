#ifndef SPHERE_H
#define SPHERE_H

#include "hittable.h"
#include "onb.h"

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
            throw std::invalid_argument("Sphere material can't be null");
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
        get_sphere_uv(outward_normal, record.u, record.v);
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

    double pdf_value(const point3& origin, const vec3& direction) const override {
        const auto distance = sampling_distance(origin);
        const auto length = direction.length();
        if (!(length > 0) || !std::isfinite(length)) {
            throw std::invalid_argument("PDF direction must be nonzero and finite");
        }
        if (distance < radius) return 1 / (4 * pi);
        hit_record rec;
        if (!hit(ray(origin, direction / length), interval(0, infinity), rec)) return 0;
        return 1 / (2 * pi * one_minus_cos_theta_max(distance));
    }

    vec3 random(const point3& origin) const override {
        const auto distance = sampling_distance(origin);
        if (distance < radius) return random_unit_vector();
        const onb uvw(center.at(0) - origin);
        return uvw.transform(random_to_sphere(one_minus_cos_theta_max(distance)));
    }

  private:
    double sampling_distance(const point3& origin) const {
        const auto motion = center.direction();
        if (motion.x() != 0 || motion.y() != 0 || motion.z() != 0) {
            throw std::logic_error("Can't sample a moving sphere");
        }
        const auto distance = (center.at(0) - origin).length();
        if (!std::isfinite(distance)) {
            throw std::invalid_argument("Sphere sampling distance must be finite");
        }
        return distance;
    }

    double one_minus_cos_theta_max(double distance) const {
        const auto ratio = radius / distance;
        const auto sin_squared = ratio * ratio;
        const auto result = sin_squared / (1 + std::sqrt(std::fmax(0.0, 1 - sin_squared)));
        if (!(result > 0) || !std::isfinite(1 / (2 * pi * result))) {
            throw std::logic_error("Sphere sampling angle is too small");
        }
        return result;
    }

    static vec3 random_to_sphere(double one_minus_cos) {
        const auto r1 = random_double();
        const auto r2 = random_double();
        const auto z = 1 - r2 * one_minus_cos;
        const auto phi = 2 * pi * r1;
        const auto sin_theta = std::sqrt(std::fmax(0.0, 1 - z * z));
        return vec3(std::cos(phi) * sin_theta, std::sin(phi) * sin_theta, z);
    }

    static void get_sphere_uv(const vec3& normal, double& u, double& v) {
        const auto theta = std::acos(std::fmax(-1.0, std::fmin(1.0, -normal.y())));
        const auto phi = std::atan2(-normal.z(), normal.x()) + pi;
        u = phi / (2 * pi);
        v = theta / pi;
    }

    ray center;
    double radius;
    std::shared_ptr<material> mat;
};

#endif
