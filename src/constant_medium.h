#ifndef CONSTANT_MEDIUM_H
#define CONSTANT_MEDIUM_H

#include "hittable.h"
#include "material.h"

#include <cmath>
#include <memory>
#include <stdexcept>
#include <utility>

class constant_medium : public hittable {
  public: constant_medium(std::shared_ptr<hittable> boundary, double density, std::shared_ptr<texture> tex)
        : boundary(std::move(boundary)), neg_inv_density(negative_inverse(density)),
          phase_function(std::make_shared<isotropic>(std::move(tex))) {
        if (!this->boundary) throw std::invalid_argument("Medium boundary can't be null");
    }

    constant_medium(std::shared_ptr<hittable> boundary, double density, const color& albedo)
        : boundary(std::move(boundary)), neg_inv_density(negative_inverse(density)),
          phase_function(std::make_shared<isotropic>(albedo)) {
        if (!this->boundary) throw std::invalid_argument("Medium boundary can't be null");
    }

    bool hit(const ray& r, interval ray_t, hit_record& rec) const override {
        const auto ray_length = r.direction().length();
        if (!(ray_length > 0) || !std::isfinite(ray_length)) return false;
        hit_record rec1, rec2;
        if (!boundary->hit(r, interval::universe, rec1)) return false;
        if (!boundary->hit(r, interval(rec1.t + 0.0001, infinity), rec2)) return false;

        if (rec1.t < ray_t.min) rec1.t = ray_t.min;
        if (rec2.t > ray_t.max) rec2.t = ray_t.max;
        if (rec1.t < 0) rec1.t = 0;
        if (rec1.t >= rec2.t) return false;

        const auto distance_inside_boundary = (rec2.t - rec1.t) * ray_length;
        // random distance before scattering
        const auto hit_distance = neg_inv_density * std::log(random_double());
        if (!std::isfinite(hit_distance) || hit_distance >= distance_inside_boundary) return false;

        rec.t = rec1.t + hit_distance / ray_length;
        rec.p = r.at(rec.t);
        rec.normal = vec3(1, 0, 0);
        rec.front_face = true;
        rec.u = 0;
        rec.v = 0;
        rec.mat = phase_function;
        return true;
    }

    aabb bounding_box() const override { return boundary->bounding_box(); }

  private: static double negative_inverse(double density) {
        if (!std::isfinite(density) || density <= 0 || !std::isfinite(1.0 / density)) {
            throw std::invalid_argument("Density must be positive and finite, with a finite reciprocal");
        }
        return -1.0 / density;
    }

    std::shared_ptr<hittable> boundary;
    double neg_inv_density;
    std::shared_ptr<material> phase_function;
};

#endif
