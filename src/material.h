#ifndef MATERIAL_H
#define MATERIAL_H

#include "color.h"
#include "hittable.h"
#include "pdf.h"
#include "texture.h"

#include <cmath>
#include <stdexcept>

struct scatter_record {
    color attenuation;
    std::shared_ptr<pdf> pdf_ptr;
    bool skip_pdf = false;
    ray skip_pdf_ray;
};

class material {
  public:
    virtual ~material() = default;
    virtual color emitted(const ray&, const hit_record&, double, double, const point3&) const {
        return color(0, 0, 0);
    }
    virtual bool scatter(const ray& incoming, const hit_record& record,
                         scatter_record& srec) const = 0;
    virtual double scattering_pdf(const ray&, const hit_record&, const ray&) const {
        return 0;
    }
};

class diffuse_light : public material {
  public:
    explicit diffuse_light(const color& emit, bool one_sided = false)
        : tex(std::make_shared<solid_color>(emit)), one_sided(one_sided) {}
    explicit diffuse_light(std::shared_ptr<texture> tex, bool one_sided = false)
        : tex(std::move(tex)), one_sided(one_sided) {
        if (!this->tex) throw std::invalid_argument("Light texture can't be null");
    }

    color emitted(const ray&, const hit_record& rec, double u, double v,
                  const point3& point) const override {
        if (one_sided && !rec.front_face) return color(0, 0, 0);
        return tex->value(u, v, point);
    }

    bool scatter(const ray&, const hit_record&, scatter_record&) const override {
        return false;
    }

  private:
    std::shared_ptr<texture> tex;
    bool one_sided;
};

class isotropic : public material {
  public:
    explicit isotropic(const color& albedo) : tex(std::make_shared<solid_color>(albedo)) {}
    explicit isotropic(std::shared_ptr<texture> tex) : tex(std::move(tex)) {
        if (!this->tex) throw std::invalid_argument("Isotropic texture can't be null");
    }

    bool scatter(const ray&, const hit_record& record, scatter_record& srec) const override {
        srec.attenuation = tex->value(record.u, record.v, record.point);
        srec.pdf_ptr = std::make_shared<sphere_pdf>();
        srec.skip_pdf = false;
        return true;
    }

    double scattering_pdf(const ray&, const hit_record&, const ray& scattered) const override {
        return sphere_pdf().value(scattered.direction());
    }

  private:
    std::shared_ptr<texture> tex;
};

inline double uniform_hemisphere_pdf(const hit_record& record, const ray& scattered) {
    return hemisphere_pdf(record.normal).value(scattered.direction());
}

class lambertian : public material {
  public:
    explicit lambertian(const color& albedo, bool uniform_sampling = false)
        : lambertian(std::make_shared<solid_color>(albedo), uniform_sampling) {}
    explicit lambertian(std::shared_ptr<texture> tex, bool uniform_sampling = false)
        : tex(std::move(tex)), uniform_sampling(uniform_sampling) {
        if (!this->tex) {
            throw std::invalid_argument("Lambertian texture can't be null");
        }
    }

    bool scatter(const ray&, const hit_record& record, scatter_record& srec) const override {
        srec.attenuation = tex->value(record.u, record.v, record.point);
        if (uniform_sampling) srec.pdf_ptr = std::make_shared<hemisphere_pdf>(record.normal);
        else srec.pdf_ptr = std::make_shared<cosine_pdf>(record.normal);
        srec.skip_pdf = false;
        return true;
    }

    double scattering_pdf(const ray&, const hit_record& record, const ray& scattered) const override {
        return cosine_pdf(record.normal).value(scattered.direction());
    }

  private:
    std::shared_ptr<texture> tex;
    bool uniform_sampling;
};

class uniform_diffuse : public lambertian {
  public:
    explicit uniform_diffuse(const color& albedo) : lambertian(albedo, true) {}
    explicit uniform_diffuse(std::shared_ptr<texture> tex)
        : lambertian(std::move(tex), true) {}

    double scattering_pdf(const ray&, const hit_record& record, const ray& scattered) const override {
        return uniform_hemisphere_pdf(record, scattered);
    }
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

    bool scatter(const ray& incoming, const hit_record& record, scatter_record& srec) const override {
        const auto reflected = reflect(unit_vector(incoming.direction()), record.normal);
        const auto direction = fuzz == 0 ? reflected : reflected + fuzz * random_unit_vector();
        srec.skip_pdf_ray = ray(record.point, direction, incoming.time());
        srec.attenuation = albedo;
        srec.pdf_ptr = nullptr;
        srec.skip_pdf = true;
        return dot(direction, record.normal) > 0;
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
            throw std::invalid_argument("Refraction index must be positive and finite, with a finite reciprocal");
        }
    }

    bool scatter(const ray& incoming, const hit_record& record, scatter_record& srec) const override {
        srec.attenuation = color(1.0, 1.0, 1.0);
        srec.pdf_ptr = nullptr;
        srec.skip_pdf = true;
        const auto ratio = record.front_face ? 1.0 / refraction_index : refraction_index;
        const auto unit_direction = unit_vector(incoming.direction());
        const auto cos_theta = std::fmin(dot(-unit_direction, record.normal), 1.0);
        const auto sin_theta = std::sqrt(std::fmax(0.0, 1.0 - cos_theta * cos_theta));

        const auto direction = (ratio * sin_theta > 1.0 ||
                                reflectance(cos_theta, ratio) > random_double())
                             ? reflect(unit_direction, record.normal)
                             : refract(unit_direction, record.normal, ratio);
        srec.skip_pdf_ray = ray(record.point, direction, incoming.time());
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
