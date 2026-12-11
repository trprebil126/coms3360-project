#ifndef QUADRIC_H
#define QUADRIC_H

#include "hittable.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <memory>
#include <stdexcept>
#include <utility>

// ax^2 + by^2 + cz^2 + dxy + exz + fyz + gx + hy + iz + j = 0
struct quadric_coefficients {
    double a, b, c, d, e, f, g, h, i, j;
};

inline quadric_coefficients ellipsoid_coefficients(const vec3& radii) {
    std::array<double, 3> inverse_squares;
    for (int axis = 0; axis < 3; ++axis) {
        const auto radius = radii[axis];
        if (!(radius > 0) || !std::isfinite(radius)) {
            throw std::invalid_argument("Ellipsoid radii must be positive and finite");
        }
        inverse_squares[axis] = 1.0 / radius / radius;
        if (!(inverse_squares[axis] > 0) || !std::isfinite(inverse_squares[axis])) {
            throw std::invalid_argument("Ellipsoid radii must have finite inverse squares");
        }
    }
    return {inverse_squares[0], inverse_squares[1], inverse_squares[2], 0, 0, 0, 0, 0, 0, -1};
}

inline quadric_coefficients cylinder_coefficients(double radius) {
    const auto squared = radius * radius;
    if (!(radius > 0) || !std::isfinite(squared) || squared == 0) {
        throw std::invalid_argument("Cylinder radius must be positive with a finite square");
    }
    return {1, 0, 1, 0, 0, 0, 0, 0, 0, -squared};
}

inline quadric_coefficients paraboloid_coefficients() {
    return {1, 0, 1, 0, 0, 0, 0, -1, 0, 0};
}

class quadric : public hittable {
  public: quadric(const quadric_coefficients& coefficients, const point3& minimum,
            const point3& maximum, std::shared_ptr<material> mat)
        : q(coefficients), bbox(minimum, maximum), mat(std::move(mat)) {
        if (!this->mat) throw std::invalid_argument("Quadric material can't be null");
        const std::array<double, 10> values = {q.a, q.b, q.c, q.d, q.e, q.f, q.g, q.h, q.i, q.j};
        for (const auto value : values) {
            if (!std::isfinite(value)) throw std::invalid_argument("Quadric coefficients must be finite");
        }
        if (q.a == 0 && q.b == 0 && q.c == 0 && q.d == 0 && q.e == 0 && q.f == 0) {
            throw std::invalid_argument("Quadric needs a quadratic coefficient");
        }
        for (int axis = 0; axis < 3; ++axis) {
            if (!std::isfinite(minimum[axis]) || !std::isfinite(maximum[axis]) || minimum[axis] >= maximum[axis]) {
                throw std::invalid_argument("Quadric bounds must be finite and ordered");
            }
        }
    }

    bool hit(const ray& r, interval ray_t, hit_record& rec) const override {
        // plug ray into equation
        const auto coefficients = ray_coefficients(r);
        const auto a = coefficients.a;
        const auto b = coefficients.b;
        const auto c = coefficients.c;
        if (!std::isfinite(a) || !std::isfinite(b) || !std::isfinite(c)) {
            throw std::logic_error("Quadric intersection coefficients must be finite");
        }
        if (a == 0) {
            return b != 0 && try_root(-c / b, r, ray_t, rec);
        }
        const auto discriminant = b * b - 4 * a * c;
        if (!std::isfinite(discriminant)) {
            throw std::logic_error("Quadric discriminant must be finite");
        }
        if (discriminant < 0) return false;
        const auto root = std::sqrt(discriminant);
        // This form avoids losing precision when b and the square root are close.
        const auto stable_root = -0.5 * (b + std::copysign(root, b));
        if (stable_root == 0) return try_root(-b / (2 * a), r, ray_t, rec);
        auto first_root = stable_root / a;
        auto second_root = c / stable_root;
        if (first_root > second_root) std::swap(first_root, second_root);
        return try_root(first_root, r, ray_t, rec) || try_root(second_root, r, ray_t, rec);
    }

    aabb bounding_box() const override { return bbox; }

  private:
    struct ray_equation {
        double a, b, c;
    };

    ray_equation ray_coefficients(const ray& r) const {
        const auto& p = r.origin();
        const auto& v = r.direction();
        const auto a = quadratic(v);
        const auto b = 2 * q.a * p.x() * v.x() + 2 * q.b * p.y() * v.y() + 2 * q.c * p.z() * v.z()
                     + q.d * (p.x() * v.y() + p.y() * v.x()) + q.e * (p.x() * v.z() + p.z() * v.x())
                     + q.f * (p.y() * v.z() + p.z() * v.y()) + q.g * v.x() + q.h * v.y() + q.i * v.z();
        const auto c = quadratic(p) + q.g * p.x() + q.h * p.y() + q.i * p.z() + q.j;
        return {a, b, c};
    }

    double quadratic(const vec3& p) const {
        return q.a * p.x() * p.x() + q.b * p.y() * p.y() + q.c * p.z() * p.z()
             + q.d * p.x() * p.y() + q.e * p.x() * p.z() + q.f * p.y() * p.z();
    }

    vec3 gradient_at(const point3& p) const {
        return vec3(2 * q.a * p.x() + q.d * p.y() + q.e * p.z() + q.g,
                    2 * q.b * p.y() + q.d * p.x() + q.f * p.z() + q.h,
                    2 * q.c * p.z() + q.e * p.x() + q.f * p.y() + q.i);
    }

    bool try_root(double t, const ray& r, interval ray_t, hit_record& rec) const {
        if (!std::isfinite(t) || !ray_t.contains(t)) return false;
        const auto p = r.at(t);
        // clip to the box
        for (int axis = 0; axis < 3; ++axis) {
            if (!std::isfinite(p[axis]) || !bbox.axis_interval(axis).contains(p[axis])) return false;
        }
        const auto gradient = gradient_at(p);
        const auto length = gradient.length();
        if (!std::isfinite(length)) throw std::logic_error("Quadric normal must be finite");
        if (length == 0) return false;
        rec.t = t;
        rec.p = p;
        rec.mat = mat;
        rec.u = 0;
        rec.v = 0;
        rec.set_face_normal(r, gradient / length);
        return true;
    }

    quadric_coefficients q;
    aabb bbox;
    std::shared_ptr<material> mat;
};

#endif
