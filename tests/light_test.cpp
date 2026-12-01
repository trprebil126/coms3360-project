#include "scatter_helper.h"
#include "../src/camera.h"
#include "../src/quad.h"

#include <cassert>
#include <limits>
#include <memory>
#include <sstream>
#include <stdexcept>

class uv_light_texture : public texture {
  public:
    color value(double u, double v, const point3& p) const override {
        return color(u, v, p.z());
    }
};

class glowing_scatter : public material {
  public:
    color emitted(const ray&, const hit_record&, double, double, const point3&) const override {
        return color(0.25, 0, 0);
    }
    bool scatter(const ray& incoming, const hit_record& record, scatter_record& srec) const override {
        srec.attenuation = color(0.5, 0.5, 0.5);
        srec.skip_pdf = true;
        srec.skip_pdf_ray = ray(record.point, vec3(0, 1, 0), incoming.time());
        return true;
    }
};

class one_hit : public hittable {
  public:
    explicit one_hit(std::shared_ptr<material> mat) : mat(std::move(mat)) {}

    bool hit(const ray& r, interval, hit_record& record) const override {
        if (calls++ > 0) return false;
        record.point = r.at(1);
        record.u = 0.25;
        record.v = 0.75;
        record.front_face = true;
        record.mat = mat;
        return true;
    }

    mutable int calls = 0;
  private:
    std::shared_ptr<material> mat;
};

int main() {
    diffuse_light light(color(4, 2, 1));
    hit_record hit;
    const ray incoming(point3(0, 0, 1), vec3(0, 0, -1));
    hit.front_face = true;
    assert((light.emitted(incoming, hit, 0, 0, point3(0, 0, 0)) - color(4, 2, 1)).length_squared() == 0);
    hit.front_face = false;
    assert((light.emitted(incoming, hit, 0, 0, point3(0, 0, 0)) - color(4, 2, 1)).length_squared() == 0);
    color attenuation;
    ray scattered;
    assert(!sample_scatter(light, ray(), hit, attenuation, scattered));
    lambertian diffuse(color(1, 1, 1));
    assert(diffuse.emitted(incoming, hit, 0, 0, point3(0, 0, 0)).length_squared() == 0);
    diffuse_light textured(std::make_shared<uv_light_texture>(), true);
    assert(textured.emitted(incoming, hit, 0.25, 0.75, point3(0, 0, 0.5)).length_squared() == 0);
    hit.front_face = true;
    assert((textured.emitted(incoming, hit, 0.25, 0.75, point3(0, 0, 0.5)) -
            color(0.25, 0.75, 0.5)).length_squared() == 0);
    auto directed = std::make_shared<diffuse_light>(color(4, 2, 1), true);
    quad ceiling(point3(213, 554, 227), vec3(130, 0, 0), vec3(0, 0, 105), directed);
    const ray from_below(point3(278, 500, 279), vec3(0, 1, 0));
    assert(ceiling.hit(from_below, interval(0.001, infinity), hit));
    assert(hit.front_face);
    assert((hit.mat->emitted(from_below, hit, hit.u, hit.v, hit.point) - color(4, 2, 1)).length_squared() == 0);
    const ray from_above(point3(278, 555, 279), vec3(0, -1, 0));
    assert(ceiling.hit(from_above, interval(0.001, infinity), hit));
    assert(!hit.front_face);
    assert(hit.mat->emitted(from_above, hit, hit.u, hit.v, hit.point).length_squared() == 0);

    quad panel(point3(-10, -10, 0), vec3(20, 0, 0), vec3(0, 20, 0),
               std::make_shared<diffuse_light>(color(1, 0, 0), true));
    camera panel_camera;
    panel_camera.image_width = 1;
    panel_camera.samples_per_pixel = 1;
    panel_camera.max_depth = 1;
    panel_camera.vfov = 10;
    panel_camera.background = color(0, 0, 0);
    panel_camera.lookfrom = point3(0, 0, 1);
    panel_camera.lookat = point3(0, 0, 0);
    std::ostringstream panel_front, panel_back, panel_progress;
    panel_camera.render(panel, panel_front, panel_progress);
    assert(panel_front.str() == "P3\n1 1\n255\n255 0 0\n");
    panel_camera.lookfrom = point3(0, 0, -1);
    panel_camera.render(panel, panel_back, panel_progress);
    assert(panel_back.str() == "P3\n1 1\n255\n0 0 0\n");
    bool rejected = false;
    try {
        diffuse_light invalid{std::shared_ptr<texture>()};
    } catch (const std::invalid_argument&) {
        rejected = true;
    }
    assert(rejected);

    camera cam;
    cam.image_width = 1;
    cam.samples_per_pixel = 1;
    cam.max_depth = 2;
    cam.background = color(0.5, 0.5, 0.5);
    std::ostringstream progress;
    one_hit glowing(std::make_shared<glowing_scatter>());
    std::ostringstream combined;
    cam.render(glowing, combined, progress);
    assert(combined.str() == "P3\n1 1\n255\n181 128 128\n");
    assert(glowing.calls == 2);

    one_hit emissive(std::make_shared<diffuse_light>(color(1, 0, 0)));
    std::ostringstream direct;
    cam.render(emissive, direct, progress);
    assert(direct.str() == "P3\n1 1\n255\n255 0 0\n");
    assert(emissive.calls == 1);

    one_hit nan_light(std::make_shared<diffuse_light>(
        color(std::numeric_limits<double>::quiet_NaN(), 0.25, 1)));
    std::ostringstream nan_out, nan_progress;
    cam.render(nan_light, nan_out, nan_progress);
    assert(nan_out.str() == "P3\n1 1\n255\n0 128 255\n");
    assert(nan_progress.str().find("Warning: NaN color replaced with zero.") != std::string::npos);

    one_hit empty(std::make_shared<diffuse_light>(color(1, 1, 1)));
    empty.calls = 1;
    cam.background = color(0, 0, 0);
    std::ostringstream black;
    cam.render(empty, black, progress);
    assert(black.str() == "P3\n1 1\n255\n0 0 0\n");

    cam.background = color(std::numeric_limits<double>::quiet_NaN(), 0, 0);
    rejected = false;
    try {
        cam.render(empty, black, progress);
    } catch (const std::invalid_argument&) {
        rejected = true;
    }
    assert(rejected);
}
