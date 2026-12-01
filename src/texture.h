#ifndef TEXTURE_H
#define TEXTURE_H

#include "color.h"

#include <cmath>
#include <memory>
#include <stdexcept>
#include <utility>

class texture {
  public:
    virtual ~texture() = default;
    virtual color value(double u, double v, const point3& point) const = 0;
};

class solid_color : public texture {
  public:
    explicit solid_color(const color& albedo) : albedo(albedo) {}

    color value(double, double, const point3&) const override { return albedo; }

  private:
    color albedo;
};

class checker_texture : public texture {
  public:
    checker_texture(double scale, std::shared_ptr<texture> even, std::shared_ptr<texture> odd)
        : scale(scale), even(std::move(even)), odd(std::move(odd)) {
        if (!std::isfinite(scale) || scale <= 0) {
            throw std::invalid_argument("Checker scale must be positive and finite");
        }
        if (!this->even || !this->odd) {
            throw std::invalid_argument("Checker textures must not be null");
        }
    }

    checker_texture(double scale, const color& even, const color& odd)
        : checker_texture(scale, std::make_shared<solid_color>(even),
                          std::make_shared<solid_color>(odd)) {}

    color value(double u, double v, const point3& point) const override {
        bool is_odd = false;
        for (int i = 0; i < 3; ++i) {
            const auto coordinate = point[i] / scale;
            if (!std::isfinite(coordinate)) {
                throw std::invalid_argument("Checker coordinates must be finite");
            }
            if (std::fmod(std::floor(coordinate), 2.0) != 0) is_odd = !is_odd;
        }
        return (is_odd ? odd : even)->value(u, v, point);
    }

  private:
    double scale;
    std::shared_ptr<texture> even;
    std::shared_ptr<texture> odd;
};

#endif
