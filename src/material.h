#ifndef MATERIAL_H
#define MATERIAL_H

#include "color.h"
#include "hittable.h"
#include "texture.h"

#include <cmath>
#include <stdexcept>

class material {
  public:
    virtual ~material() = default;
    virtual bool scatter(const ray& incoming, const hit_record& record,
                         color& attenuation, ray& scattered) const = 0;
};

class lambertian : public material {
  public:
    explicit lambertian(const color& albedo) : tex(std::make_shared<solid_color>(albedo)) {}
    explicit lambertian(std::shared_ptr<texture> tex) : tex(std::move(tex)) {
        if (!this->tex) {
            throw std::invalid_argument("Lambertian texture must not be null");
        }
    }

    bool scatter(const ray& incoming, const hit_record& record,
                 color& attenuation, ray& scattered) const override {
        auto direction = record.normal + random_unit_vector();
        if (direction.length_squared() < 1e-16) {
            direction = record.normal;
        }
        scattered = ray(record.point, direction, incoming.time());
        attenuation = tex->value(record.u, record.v, record.point);
        return true;
    }

  private:
    std::shared_ptr<texture> tex;
};

class metal : public material {
  public:
    explicit metal(const color& albedo, double fuzz = 0.0) : albedo(albedo), fuzz(fuzz) {
        if (!std::isfinite(fuzz) || fuzz < 0) {
            throw std::invalid_argument("Metal fuzz must be nonnegative and finite");
        }
        if (this->fuzz > 1) {
            this->fuzz = 1;
        }
    }

    bool scatter(const ray& incoming, const hit_record& record,
                 color& attenuation, ray& scattered) const override {
        const auto reflected = reflect(unit_vector(incoming.direction()), record.normal);
        const auto direction = fuzz == 0 ? reflected : reflected + fuzz * random_unit_vector();
        scattered = ray(record.point, direction, incoming.time());
        attenuation = albedo;
        return dot(scattered.direction(), record.normal) > 0;
    }

  private:
    color albedo;
    double fuzz;
};

class dielectric : public material {
  public:
    explicit dielectric(double refraction_index) : refraction_index(refraction_index) {
        if (!std::isfinite(refraction_index) || refraction_index <= 0 ||
            !std::isfinite(1.0 / refraction_index)) {
            throw std::invalid_argument("Refraction index must be positive and finite");
        }
    }

    bool scatter(const ray& incoming, const hit_record& record,
                 color& attenuation, ray& scattered) const override {
        attenuation = color(1.0, 1.0, 1.0);
        const auto ratio = record.front_face ? 1.0 / refraction_index : refraction_index;
        const auto unit_direction = unit_vector(incoming.direction());
        const auto cos_theta = std::fmin(dot(-unit_direction, record.normal), 1.0);
        const auto sin_theta = std::sqrt(std::fmax(0.0, 1.0 - cos_theta * cos_theta));

        const auto direction = (ratio * sin_theta > 1.0 ||
                                reflectance(cos_theta, ratio) > random_double())
                             ? reflect(unit_direction, record.normal)
                             : refract(unit_direction, record.normal, ratio);
        scattered = ray(record.point, direction, incoming.time());
        return true;
    }

  private:
    static double reflectance(double cosine, double ratio) {
        const auto base = (1.0 - ratio) / (1.0 + ratio);
        const auto r0 = base * base;
        return r0 + (1.0 - r0) * std::pow(1.0 - cosine, 5);
    }

    double refraction_index;
};

#endif
