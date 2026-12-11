#ifndef TRIANGLE_H
#define TRIANGLE_H

#include "hittable.h"

#include <array>
#include <cmath>
#include <memory>
#include <stdexcept>
#include <utility>

class triangle : public hittable {
  public: using uv = std::array<double, 2>;

    triangle(const point3& a, const point3& b, const point3& c, std::shared_ptr<material> mat)
        : triangle(a, b, c, uv{0, 0}, uv{1, 0}, uv{0, 1}, std::move(mat)) {}

    triangle(const point3& a, const point3& b, const point3& c,
             const uv& ta, const uv& tb, const uv& tc, std::shared_ptr<material> mat)
        : a(a), edge_b(b - a), edge_c(c - a), ta(ta), tb(tb), tc(tc),
          mat(std::move(mat)), bbox(aabb(a, b), aabb(a, c)) {
        if (!this->mat) throw std::invalid_argument("Triangle material can't be null");
        for (int i = 0; i < 3; ++i) {
            if (!std::isfinite(a[i]) || !std::isfinite(b[i]) || !std::isfinite(c[i]) ||
                !std::isfinite(edge_b[i]) || !std::isfinite(edge_c[i])) {
                throw std::invalid_argument("Triangle coordinates must be finite");
            }
        }
        for (int i = 0; i < 2; ++i) {
            if (!std::isfinite(ta[i]) || !std::isfinite(tb[i]) || !std::isfinite(tc[i])) {
                throw std::invalid_argument("Triangle texture coordinates must be finite");
            }
        }
        const auto n = cross(edge_b, edge_c);
        const auto length_squared = n.length_squared();
        if (!(length_squared > 0) || !std::isfinite(length_squared)) {
            throw std::invalid_argument("Triangle area must be positive and finite");
        }
        normal = n / std::sqrt(length_squared);
        // w helps calculate the coordinates in hit().
        w = n / length_squared;
        if (!std::isfinite(w.x()) || !std::isfinite(w.y()) || !std::isfinite(w.z())) {
            throw std::invalid_argument("Triangle geometry must be finite");
        }
    }

    bool hit(const ray& r, interval ray_t, hit_record& rec) const override {
        const auto direction_length = r.direction().length();
        if (!(direction_length > 0) || !std::isfinite(direction_length)) return false;
        // First find where the ray hits the triangle's plane.
        const auto denom = dot(normal, r.direction());
        if (std::fabs(denom) < 1e-8 * direction_length) return false;
        const auto t = dot(normal, a - r.origin()) / denom;
        if (!ray_t.contains(t)) return false;

        const auto point = r.at(t);
        const auto planar = point - a;
        //coordinates say how far the point is along each edge.
        //if either is negative or sum is < 1, the point = outside.
        const auto beta = dot(w, cross(planar, edge_c));
        const auto gamma = dot(w, cross(edge_b, planar));
        if (!(beta >= 0 && gamma >= 0 && beta + gamma <= 1)) return false;

        // Use the same weights to find the texture coordinates.
        const auto alpha = 1 - beta - gamma;
        rec.u = alpha * ta[0] + beta * tb[0] + gamma * tc[0];
        rec.v = alpha * ta[1] + beta * tb[1] + gamma * tc[1];
        rec.t = t;
        rec.p = point;
        rec.mat = mat;
        rec.set_face_normal(r, normal);
        return true;
    }

    aabb bounding_box() const override { return bbox; }

  private: point3 a;
    vec3 edge_b, edge_c;
    uv ta, tb, tc;
    std::shared_ptr<material> mat;
    aabb bbox;
    vec3 normal, w;
};

#endif
