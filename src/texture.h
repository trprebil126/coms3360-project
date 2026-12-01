#ifndef TEXTURE_H
#define TEXTURE_H

#include "color.h"
#include "perlin.h"
#include "rtw_stb_image.h"

#include <algorithm>
#include <cmath>
#include <memory>
#include <stdexcept>
#include <string>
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
            throw std::invalid_argument("Checker textures can't be null");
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

class image_texture : public texture {
  public:
    explicit image_texture(const std::string& filename) : image(filename) {}

    color value(double u, double v, const point3&) const override {
        if (!std::isfinite(u) || !std::isfinite(v)) {
            throw std::invalid_argument("Image texture coordinates must be finite");
        }
        u = std::clamp(u, 0.0, 1.0);
        v = 1.0 - std::clamp(v, 0.0, 1.0);
        const auto x = std::min(static_cast<int>(u * image.width()), image.width() - 1);
        const auto y = std::min(static_cast<int>(v * image.height()), image.height() - 1);
        const auto pixel = image.pixel_data(x, y);
        return color(pixel[0], pixel[1], pixel[2]);
    }

  private:
    rtw_image image;
};

class noise_texture : public texture {
  public:
    explicit noise_texture(double scale) : scale(scale) {
        if (!std::isfinite(scale)) {
            throw std::invalid_argument("Noise scale must be finite");
        }
    }

    color value(double, double, const point3& point) const override {
        const auto phase = scale * point.z() + 10 * noise.turbulence(point);
        if (!std::isfinite(phase)) {
            throw std::invalid_argument("Noise texture phase must be finite");
        }
        return color(0.5, 0.5, 0.5) * (1 + std::sin(phase));
    }

  private:
    perlin noise;
    double scale;
};

#endif
