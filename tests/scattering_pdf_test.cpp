#include "../src/camera.h"
#include "scatter_helper.h"

#include <cassert>
#include <cmath>
#include <memory>
#include <sstream>

class coordinate_texture : public texture {
  public:
    color value(double u, double v, const point3& p) const override {
        return color(u, v, p.z());
    }
};

class fixed_direction_pdf : public pdf {
  public:
    explicit fixed_direction_pdf(double density) : density(density) {}
    double value(const vec3&) const override { return density; }
    vec3 generate() const override { return vec3(0, 1, 0); }
  private:
    double density;
};

class fixed_pdf_material : public material {
  public:
    explicit fixed_pdf_material(double pdf, double sampling = 0.25)
        : pdf(pdf), sampling(sampling) {}
    bool scatter(const ray&, const hit_record&, scatter_record& srec) const override {
        srec.attenuation = color(0.25, 0.25, 0.25);
        srec.pdf_ptr = std::make_shared<fixed_direction_pdf>(sampling);
        srec.skip_pdf = false;
        return true;
    }
    double scattering_pdf(const ray&, const hit_record&, const ray&) const override {
        return pdf;
    }
  private:
    double pdf;
    double sampling;
};

class mixed_scatter_material : public material {
  public:
    mutable int pdf_count = 0;
    mutable int specular_count = 0;
    bool scatter(const ray& incoming, const hit_record& rec, scatter_record& srec) const override {
        srec.attenuation = color(0.25, 0.25, 0.25);
        srec.skip_pdf = (pdf_count == specular_count);
        if (srec.skip_pdf) {
            ++specular_count;
            srec.skip_pdf_ray = ray(rec.point, vec3(0, 1, 0), incoming.time());
        } else {
            ++pdf_count;
            srec.pdf_ptr = std::make_shared<fixed_direction_pdf>(0.25);
        }
        return true;
    }
    double scattering_pdf(const ray&, const hit_record&, const ray&) const override {
        return 0.25;
    }
};

class missing_pdf_material : public material {
  public:
    bool scatter(const ray&, const hit_record&, scatter_record&) const override { return true; }
};

class one_bounce_world : public hittable {
  public:
    explicit one_bounce_world(std::shared_ptr<material> mat) : mat(std::move(mat)) {}
    bool hit(const ray&, interval, hit_record& rec) const override {
        if (calls++ % 2 != 0) return false;
        rec.point = point3(0, 0, 0);
        rec.normal = vec3(0, 1, 0);
        rec.mat = mat;
        return true;
    }
    mutable int calls = 0;
  private:
    std::shared_ptr<material> mat;
};

int main() {
    const ray incoming(point3(0, 0, 0), vec3(0, -1, 0));
    hit_record rec;
    rec.normal = vec3(0, 1, 0);
    lambertian diffuse(color(1, 1, 1));
    scatter_record diffuse_scatter;
    assert(diffuse.scatter(incoming, rec, diffuse_scatter));
    assert(!diffuse_scatter.skip_pdf && diffuse_scatter.pdf_ptr);
    assert(std::abs(diffuse.scattering_pdf(incoming, rec, ray(rec.point, vec3(0, 2, 0)))
                    - 1 / pi) < 1e-12);
    assert(diffuse.scattering_pdf(incoming, rec, ray(rec.point, vec3(1, 0, 0))) == 0);
    assert(diffuse.scattering_pdf(incoming, rec, ray(rec.point, vec3(0, -1, 0))) == 0);
    assert(std::abs(diffuse_scatter.pdf_ptr->value(vec3(0, 1, 0))
                    - 1 / pi) < 1e-12);
    bool rejected = false;
    try { diffuse.scattering_pdf(incoming, rec, ray(rec.point, vec3(0, 0, 0))); }
    catch (const std::invalid_argument&) { rejected = true; }
    assert(rejected);

    lambertian uniform(color(0.25, 0.5, 0.75), true);
    scatter_record uniform_scatter;
    assert(uniform.scatter(incoming, rec, uniform_scatter));
    assert(!uniform_scatter.skip_pdf && uniform_scatter.pdf_ptr);
    assert(std::abs(uniform_scatter.pdf_ptr->value(vec3(0, 1, 0))
                    - 1 / (2 * pi)) < 1e-12);
    assert(uniform_scatter.pdf_ptr->value(vec3(0, -1, 0)) == 0);
    double cosine_sum = 0;
    color attenuation;
    ray scattered;
    for (int i = 0; i < 20000; ++i) {
        assert(sample_scatter(uniform, incoming, rec, attenuation, scattered));
        assert(std::abs(scattered.direction().length() - 1) < 1e-12);
        assert(scattered.direction().y() >= 0);
        assert(attenuation.x() == 0.25 && attenuation.y() == 0.5 && attenuation.z() == 0.75);
        cosine_sum += scattered.direction().y();
    }
    assert(cosine_sum / 20000 > 0.48 && cosine_sum / 20000 < 0.52);

    uniform_diffuse uniform_material(std::make_shared<coordinate_texture>());
    rec.point = point3(1, 2, 0.5);
    rec.u = 0.2;
    rec.v = 0.4;
    const ray timed_incoming(point3(0, 0, 0), vec3(0, -1, 0), 0.37);
    cosine_sum = 0;
    for (int i = 0; i < 20000; ++i) {
        assert(sample_scatter(uniform_material, timed_incoming, rec, attenuation, scattered));
        assert((scattered.origin() - rec.point).length_squared() == 0);
        assert(scattered.time() == 0.37);
        assert(attenuation.x() == 0.2 && attenuation.y() == 0.4 && attenuation.z() == 0.5);
        assert(std::abs(scattered.direction().length() - 1) < 1e-12);
        assert(scattered.direction().y() >= 0);
        const auto pdf = uniform_material.scattering_pdf(timed_incoming, rec, scattered);
        assert(std::abs(pdf - 1 / (2 * pi)) < 1e-12);
        assert(uniform_scatter.pdf_ptr->value(scattered.direction()) == pdf);
        cosine_sum += scattered.direction().y();
    }
    assert(cosine_sum / 20000 > 0.48 && cosine_sum / 20000 < 0.52);
    assert(uniform_material.scattering_pdf(incoming, rec, ray(rec.point, vec3(0, -1, 0))) == 0);
    const ray oblique(rec.point, vec3(std::sqrt(3.0), 1, 0));
    assert(std::abs(uniform_material.scattering_pdf(incoming, rec, oblique) - 1 / (2 * pi)) < 1e-12);
    assert(std::abs(diffuse.scattering_pdf(incoming, rec, oblique) - 0.5 / pi) < 1e-12);
    const ray normal(rec.point, vec3(0, 1, 0));
    assert(diffuse.scattering_pdf(incoming, rec, normal)
           > uniform_material.scattering_pdf(incoming, rec, normal));
    rejected = false;
    try { uniform_diffuse bad{std::shared_ptr<texture>()}; }
    catch (const std::invalid_argument&) { rejected = true; }
    assert(rejected);

    isotropic medium(color(1, 1, 1));
    scatter_record medium_scatter;
    assert(medium.scatter(incoming, rec, medium_scatter));
    assert(!medium_scatter.skip_pdf && medium_scatter.pdf_ptr);
    assert(std::abs(medium.scattering_pdf(incoming, rec, incoming) - 1 / (4 * pi)) < 1e-12);
    metal mirror(color(1, 1, 1));
    dielectric glass(1.5);
    scatter_record mirror_scatter, glass_scatter;
    rec.normal = vec3(0, 1, 0);
    rec.front_face = true;
    assert(mirror.scatter(incoming, rec, mirror_scatter));
    assert(glass.scatter(incoming, rec, glass_scatter));
    assert(mirror_scatter.skip_pdf && !mirror_scatter.pdf_ptr);
    assert(glass_scatter.skip_pdf && !glass_scatter.pdf_ptr);

    camera cam;
    cam.image_width = 1;
    cam.samples_per_pixel = 1;
    cam.max_depth = 2;
    cam.background = color(1, 1, 1);
    std::ostringstream out, progress;
    one_bounce_world positive(std::make_shared<fixed_pdf_material>(0.25));
    cam.render(positive, out, progress);
    assert(out.str() == "P3\n1 1\n255\n128 128 128\n");
    assert(positive.calls == 2);

    out.str("");
    out.clear();
    one_bounce_world uniform_world(std::make_shared<uniform_diffuse>(color(0.25, 0.25, 0.25)));
    cam.render(uniform_world, out, progress);
    assert(out.str() == "P3\n1 1\n255\n128 128 128\n");
    assert(uniform_world.calls == 2);

    out.str("");
    out.clear();
    one_bounce_world weighted(std::make_shared<fixed_pdf_material>(0.5, 0.25));
    cam.render(weighted, out, progress);
    assert(out.str() == "P3\n1 1\n255\n181 181 181\n");

    out.str("");
    out.clear();
    one_bounce_world zero(std::make_shared<fixed_pdf_material>(0));
    cam.render(zero, out, progress);
    assert(out.str() == "P3\n1 1\n255\n0 0 0\n");
    assert(zero.calls == 1);

    one_bounce_world invalid(std::make_shared<fixed_pdf_material>(-1));
    rejected = false;
    try { cam.render(invalid, out, progress); }
    catch (const std::logic_error&) { rejected = true; }
    assert(rejected);

    one_bounce_world invalid_sampling(std::make_shared<fixed_pdf_material>(0.25, 0));
    rejected = false;
    try { cam.render(invalid_sampling, out, progress); }
    catch (const std::logic_error&) { rejected = true; }
    assert(rejected);

    auto mixed = std::make_shared<mixed_scatter_material>();
    one_bounce_world mixed_world(mixed);
    cam.samples_per_pixel = 100;
    out.str("");
    out.clear();
    cam.render(mixed_world, out, progress);
    assert(mixed->pdf_count == 50 && mixed->specular_count == 50);
    assert(out.str() == "P3\n1 1\n255\n128 128 128\n");

    one_bounce_world missing(std::make_shared<missing_pdf_material>());
    rejected = false;
    try { cam.render(missing, out, progress); }
    catch (const std::logic_error&) { rejected = true; }
    assert(rejected);
}
