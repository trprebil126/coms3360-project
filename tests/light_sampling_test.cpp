#include "../src/camera.h"
#include "../src/quad.h"
#include "../src/sphere.h"

#include <cassert>
#include <cmath>
#include <memory>
#include <sstream>

class light_observer : public hittable {
  public:
    explicit light_observer(std::shared_ptr<material> surface) : surface(std::move(surface)) {}
    mutable int calls = 0;
    mutable double primary_time = 0;
    mutable double x_sum = 0;
    mutable double z_sum = 0;

    bool hit(const ray& r, interval, hit_record& rec) const override {
        ++calls;
        if (calls % 2 == 1) {
            primary_time = r.time();
            rec.point = point3(278, 500, 279.5);
            rec.normal = vec3(0, 1, 0);
            rec.mat = surface;
        } else {
            assert(r.time() == primary_time);
            assert(r.direction().y() > 0);
            const auto p = r.at(54 / r.direction().y());
            assert(p.x() >= 213 && p.x() <= 343 && p.z() >= 227 && p.z() <= 332);
            x_sum += (p.x() - 278) / 65;
            z_sum += (p.z() - 279.5) / 52.5;
            rec.mat = std::make_shared<diffuse_light>(color(1, 1, 1));
        }
        return true;
    }

  private:
    std::shared_ptr<material> surface;
};

class specular_observer : public hittable {
  public:
    mutable int calls = 0;
    mutable double primary_time = 0;

    bool hit(const ray& r, interval, hit_record& rec) const override {
        ++calls;
        if (calls % 2 == 1) {
            primary_time = r.time();
            rec.point = point3(0, 0, 0);
            rec.normal = -unit_vector(r.direction());
            rec.mat = std::make_shared<metal>(color(1, 1, 1));
        } else {
            assert(r.direction().y() < 0);
            assert(r.time() == primary_time);
            rec.mat = std::make_shared<diffuse_light>(color(1, 1, 1));
        }
        return true;
    }
};

class mixture_observer : public hittable {
  public:
    mixture_observer(std::shared_ptr<material> surface, const hittable& light)
        : surface(std::move(surface)), light(light) {}
    mutable int calls = 0;
    mutable int light_directions = 0;
    mutable int other_directions = 0;
    mutable double primary_time = 0;

    bool hit(const ray& r, interval, hit_record& rec) const override {
        if (calls++ % 2 == 0) {
            primary_time = r.time();
            rec.point = point3(278, 500, 279.5);
            rec.normal = vec3(0, 1, 0);
            rec.mat = surface;
            return true;
        }
        assert(r.time() == primary_time);
        hit_record light_hit;
        if (light.hit(r, interval(0.001, infinity), light_hit)) ++light_directions;
        else ++other_directions;
        return false;
    }

  private:
    std::shared_ptr<material> surface;
    const hittable& light;
};

class sampling_observer : public hittable {
  public:
    explicit sampling_observer(const hittable& target) : target(target) {}
    mutable int generated = 0;
    mutable int evaluated = 0;
    bool hit(const ray& r, interval range, hit_record& rec) const override {
        return target.hit(r, range, rec);
    }
    double pdf_value(const point3& origin, const vec3& direction) const override {
        ++evaluated;
        return target.pdf_value(origin, direction);
    }
    vec3 random(const point3& origin) const override {
        ++generated;
        return target.random(origin);
    }
  private:
    const hittable& target;
};

int main() {
    camera cam;
    cam.image_width = 1;
    cam.samples_per_pixel = 20000;
    cam.max_depth = 2;
    cam.background = color(0, 0, 0);
    quad lights(point3(213, 554, 227), vec3(130, 0, 0), vec3(0, 0, 105),
                std::make_shared<diffuse_light>(color(1, 1, 1)));
    light_observer world(std::make_shared<lambertian>(color(0.5, 0.5, 0.5)));
    std::ostringstream out, progress;
    cam.render(world, lights, out, progress);
    assert(world.calls == 40000);
    assert(std::abs(world.x_sum / 20000) < 0.02);
    assert(std::abs(world.z_sum / 20000) < 0.02);

    double expected = 0;
    for (int i = 0; i < 200; ++i) {
        for (int j = 0; j < 200; ++j) {
            const auto x = -65 + (i + 0.5) * 130 / 200;
            const auto z = -52.5 + (j + 0.5) * 105 / 200;
            const auto r2 = x * x + 54 * 54 + z * z;
            expected += 0.5 * 130 * 105 * 54 * 54 / (pi * r2 * r2);
        }
    }
    expected /= 40000;
    std::istringstream input(out.str());
    std::string format;
    int width, height, maximum, red, green, blue;
    assert(input >> format >> width >> height >> maximum >> red >> green >> blue);
    assert(format == "P3" && width == 1 && height == 1 && maximum == 255);
    const int expected_byte = int(256 * std::sqrt(expected));
    assert(std::abs(red - expected_byte) <= 2 && red == green && green == blue);

    bool unsupported = false;
    try { hittable_pdf(world, point3(0, 0, 0)).generate(); }
    catch (const std::logic_error&) { unsupported = true; }
    assert(unsupported);

    camera old_cam;
    old_cam.image_width = 1;
    old_cam.samples_per_pixel = 100;
    old_cam.max_depth = 2;
    old_cam.light_only_sampling = true;
    light_observer old_world(std::make_shared<lambertian>(color(0.5, 0.5, 0.5)));
    std::ostringstream old_out;
    old_cam.render(old_world, old_out, progress);
    assert(old_world.calls == 200);

    camera mixture_cam;
    mixture_cam.image_width = 1;
    mixture_cam.samples_per_pixel = 40000;
    mixture_cam.max_depth = 2;
    mixture_cam.background = color(1, 1, 1);
    mixture_cam.mixture_sampling = true;
    for (const auto& surface : {
             std::shared_ptr<material>(std::make_shared<lambertian>(color(0.5, 0.5, 0.5))),
             std::shared_ptr<material>(std::make_shared<lambertian>(color(0.5, 0.5, 0.5), true)),
             std::shared_ptr<material>(std::make_shared<uniform_diffuse>(color(0.5, 0.5, 0.5))),
             std::shared_ptr<material>(std::make_shared<isotropic>(color(0.5, 0.5, 0.5)))}) {
        mixture_observer mixed_world(surface, lights);
        std::ostringstream mixed_out;
        mixture_cam.render(mixed_world, lights, mixed_out, progress);
        assert(mixed_world.calls == 80000);
        assert(mixed_world.light_directions > 18000 && mixed_world.other_directions > 3000);
        std::istringstream mixed_input(mixed_out.str());
        assert(mixed_input >> format >> width >> height >> maximum >> red >> green >> blue);
        assert(std::abs(red - 181) <= 3 && red == green && green == blue);
    }
    sphere glass(point3(370, 545, 279.5), 10, std::make_shared<dielectric>(1.5));
    auto observed_light = std::make_shared<sampling_observer>(lights);
    auto observed_sphere = std::make_shared<sampling_observer>(glass);
    hittable_list targets;
    targets.add(observed_light);
    targets.add(observed_sphere);
    const point3 sample_origin(278, 500, 279.5);
    const vec3 toward_light(0, 1, 0);
    const vec3 toward_sphere = point3(370, 545, 279.5) - sample_origin;
    for (const auto& direction : {toward_light, toward_sphere}) {
        const auto expected_density = 0.5 * (lights.pdf_value(sample_origin, direction)
                                            + glass.pdf_value(sample_origin, direction));
        assert(std::abs(targets.pdf_value(sample_origin, direction) - expected_density) < 1e-12);
    }
    observed_light->evaluated = 0;
    observed_sphere->evaluated = 0;
    mixture_observer both_world(std::make_shared<lambertian>(color(0.5, 0.5, 0.5)), targets);
    std::ostringstream both_out;
    mixture_cam.render(both_world, targets, both_out, progress);
    assert(both_world.calls == 80000);
    assert(observed_light->generated > 9000 && observed_light->generated < 11000);
    assert(observed_sphere->generated > 9000 && observed_sphere->generated < 11000);
    assert(observed_light->evaluated == 40000 && observed_sphere->evaluated == 40000);
    std::istringstream both_input(both_out.str());
    assert(both_input >> format >> width >> height >> maximum >> red >> green >> blue);
    assert(std::abs(red - 181) <= 3 && red == green && green == blue);
    bool missing_light = false;
    try { mixture_cam.render(world, out, progress); }
    catch (const std::invalid_argument&) { missing_light = true; }
    assert(missing_light);

    camera mirror_cam;
    mirror_cam.image_width = 1;
    mirror_cam.samples_per_pixel = 100;
    mirror_cam.max_depth = 2;
    mirror_cam.vfov = 10;
    mirror_cam.lookfrom = point3(0, -2, 0);
    mirror_cam.lookat = point3(0, 0, 0);
    mirror_cam.vup = vec3(0, 0, 1);
    mirror_cam.mixture_sampling = true;
    specular_observer mirror;
    std::ostringstream mirror_out;
    mirror_cam.render(mirror, lights, mirror_out, progress);
    assert(mirror.calls == 200);
    assert(mirror_out.str() == "P3\n1 1\n255\n255 255 255\n");
}
