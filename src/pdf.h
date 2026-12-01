#ifndef PDF_H
#define PDF_H

#include "onb.h"
#include "hittable.h"

#include <cmath>
#include <memory>
#include <stdexcept>
#include <utility>

class pdf {
  public:
    virtual ~pdf() = default;
    virtual double value(const vec3& direction) const = 0;
    virtual vec3 generate() const = 0;
};

class sphere_pdf : public pdf {
  public:
    double value(const vec3&) const override {
        return 1 / (4 * pi);
    }

    vec3 generate() const override {
        return random_unit_vector();
    }
};

class cosine_pdf : public pdf {
  public:
    cosine_pdf(const vec3& w) : uvw(w) {}

    double value(const vec3& direction) const override {
        const auto length = direction.length();
        if (!(length > 0) || !std::isfinite(length)) {
            throw std::invalid_argument("PDF direction must be nonzero and finite");
        }
        auto cosine_theta = dot(direction / length, uvw.w());
        return std::fmax(0, cosine_theta / pi);
    }

    vec3 generate() const override {
        return uvw.transform(random_cosine_direction());
    }

  private:
    onb uvw;
};

class hemisphere_pdf : public pdf {
  public:
    explicit hemisphere_pdf(const vec3& normal) : normal(normal) {}

    double value(const vec3& direction) const override {
        const auto length = direction.length();
        if (!(length > 0) || !std::isfinite(length)) {
            throw std::invalid_argument("PDF direction must be nonzero and finite");
        }
        return dot(normal, direction) < 0 ? 0 : 1 / (2 * pi);
    }

    vec3 generate() const override {
        return random_on_hemisphere(normal);
    }

  private:
    vec3 normal;
};

class hittable_pdf : public pdf {
  public:
    hittable_pdf(const hittable& objects, const point3& origin)
        : objects(objects), origin(origin) {}

    double value(const vec3& direction) const override {
        return objects.pdf_value(origin, direction);
    }

    vec3 generate() const override {
        return objects.random(origin);
    }

  private:
    const hittable& objects;
    point3 origin;
};

class mixture_pdf : public pdf {
  public:
    mixture_pdf(std::shared_ptr<pdf> p0, std::shared_ptr<pdf> p1)
        : p{std::move(p0), std::move(p1)} {
        if (!p[0] || !p[1]) throw std::invalid_argument("Mixture PDFs can't be null");
    }

    double value(const vec3& direction) const override {
        return 0.5 * p[0]->value(direction) + 0.5 * p[1]->value(direction);
    }

    vec3 generate() const override {
        return p[random_double() < 0.5 ? 0 : 1]->generate();
    }

  private:
    std::shared_ptr<pdf> p[2];
};

#endif
