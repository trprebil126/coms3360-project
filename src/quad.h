#ifndef QUAD_H
#define QUAD_H

#include "hittable_list.h"

#include <cmath>
#include <memory>
#include <stdexcept>
#include <utility>

class quad : public hittable {
  public:
    quad(const point3& Q, const vec3& u, const vec3& v, std::shared_ptr<material> mat)
        : Q(Q), u(u), v(v), mat(std::move(mat)) {
        if (!this->mat) throw std::invalid_argument("Quad material can't be null");
        for (int i = 0; i < 3; ++i) {
            if (!std::isfinite(Q[i]) || !std::isfinite(u[i]) || !std::isfinite(v[i])) {
                throw std::invalid_argument("Quad coordinates must be finite");
            }
        }
        const auto n = cross(u, v);
        const auto length_squared = n.length_squared();
        if (!std::isfinite(length_squared) || length_squared <= 0) {
            throw std::invalid_argument("Quad area must be positive and finite");
        }
        area = std::sqrt(length_squared);
        normal = n / area;
        w = n / length_squared;
        D = dot(normal, Q);
        const auto opposite = Q + u + v;
        const auto vertex_u = Q + u;
        const auto vertex_v = Q + v;
        for (int i = 0; i < 3; ++i) {
            if (!std::isfinite(w[i]) || !std::isfinite(opposite[i]) ||
                !std::isfinite(vertex_u[i]) || !std::isfinite(vertex_v[i])) {
                throw std::invalid_argument("Quad geometry must be finite");
            }
        }
        if (!std::isfinite(D)) throw std::invalid_argument("Quad plane must be finite");
        bbox = aabb(aabb(Q, opposite), aabb(vertex_u, vertex_v));
    }

    bool hit(const ray& r, interval ray_t, hit_record& record) const override {
        const auto denom = dot(normal, r.direction());
        if (std::fabs(denom) < 1e-8) return false;
        const auto t = (D - dot(normal, r.origin())) / denom;
        if (!ray_t.contains(t)) return false;

        const auto intersection = r.at(t);
        const auto planar = intersection - Q;
        const auto alpha = dot(w, cross(planar, v));
        const auto beta = dot(w, cross(u, planar));
        if (!interval(0, 1).contains(alpha) || !interval(0, 1).contains(beta)) return false;

        record.u = alpha;
        record.v = beta;
        record.t = t;
        record.point = intersection;
        record.mat = mat;
        record.set_face_normal(r, normal);
        return true;
    }

    aabb bounding_box() const override { return bbox; }

    double pdf_value(const point3& origin, const vec3& direction) const override {
        const auto length = direction.length();
        if (!(length > 0) || !std::isfinite(length)) {
            throw std::invalid_argument("PDF direction must be nonzero and finite");
        }
        const auto unit_direction = direction / length;
        hit_record rec;
        if (!hit(ray(origin, unit_direction), interval(0.001, infinity), rec)) return 0;
        const auto cosine = std::fabs(dot(unit_direction, rec.normal));
        const auto pdf = rec.t * rec.t / (cosine * area);
        if (!std::isfinite(pdf)) throw std::logic_error("Quad PDF must be finite");
        return pdf;
    }

    vec3 random(const point3& origin) const override {
        auto p = Q + random_double() * u + random_double() * v;
        return p - origin;
    }

  private:
    point3 Q;
    vec3 u, v, w;
    std::shared_ptr<material> mat;
    aabb bbox;
    vec3 normal;
    double D;
    double area;
};

inline std::shared_ptr<hittable_list> box(const point3& a, const point3& b,
                                          std::shared_ptr<material> mat) {
    for (int i = 0; i < 3; ++i) {
        if (!std::isfinite(a[i]) || !std::isfinite(b[i]) || a[i] == b[i]) {
            throw std::invalid_argument("Box corners must be finite and differ on every axis");
        }
    }
    if (!mat) throw std::invalid_argument("Box material can't be null");
    const point3 min(std::fmin(a.x(), b.x()), std::fmin(a.y(), b.y()), std::fmin(a.z(), b.z()));
    const point3 max(std::fmax(a.x(), b.x()), std::fmax(a.y(), b.y()), std::fmax(a.z(), b.z()));
    const vec3 dx(max.x() - min.x(), 0, 0);
    const vec3 dy(0, max.y() - min.y(), 0);
    const vec3 dz(0, 0, max.z() - min.z());
    auto sides = std::make_shared<hittable_list>();
    sides->add(std::make_shared<quad>(point3(min.x(), min.y(), max.z()), dx, dy, mat));
    sides->add(std::make_shared<quad>(point3(max.x(), min.y(), max.z()), -dz, dy, mat));
    sides->add(std::make_shared<quad>(point3(max.x(), min.y(), min.z()), -dx, dy, mat));
    sides->add(std::make_shared<quad>(point3(min.x(), min.y(), min.z()), dz, dy, mat));
    sides->add(std::make_shared<quad>(point3(min.x(), max.y(), max.z()), dx, -dz, mat));
    sides->add(std::make_shared<quad>(point3(min.x(), min.y(), min.z()), dx, dz, mat));
    return sides;
}

#endif
