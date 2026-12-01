#include "../src/camera.h"
#include "../src/hittable_list.h"

#include <cassert>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>

class counting_hittable : public hittable {
  public:
    explicit counting_hittable(int& count) : count(count) {}

    bool hit(const ray&, interval ray_t, hit_record&) const override {
        assert(ray_t.min == 0.001);
        assert(std::isinf(ray_t.max) && ray_t.max > 0);
        ++count;
        return false;
    }

  private:
    int& count;
};

class always_hit_hittable : public hittable {
  public:
    explicit always_hit_hittable(int& count) : count(count) {}

    bool hit(const ray& r, interval ray_t, hit_record& record) const override {
        assert(ray_t.min == 0.001);
        assert(std::isinf(ray_t.max) && ray_t.max > 0);
        ++count;
        if (!ray_t.surrounds(1.0)) {
            return false;
        }
        record.t = 1.0;
        record.point = r.at(record.t);
        record.set_face_normal(r, vec3(0, 1, 0));
        record.mat = std::make_shared<lambertian>(color(0.5, 0.5, 0.5));
        return true;
    }

  private:
    int& count;
};

class scatter_observer : public hittable {
  public:
    mutable int calls = 0;
    mutable double cosine_sum = 0;

    bool hit(const ray& r, interval, hit_record& record) const override {
        ++calls;
        if (calls % 2 == 1) {
            record.point = point3(0, 0, 0);
            record.normal = vec3(0, 1, 0);
            record.mat = std::make_shared<lambertian>(color(0.5, 0.5, 0.5));
            return true;
        }

        assert(r.direction().length_squared() > 0);
        const auto direction = unit_vector(r.direction());
        assert(direction.y() >= 0);
        cosine_sum += direction.y();
        return false;
    }
};

class black_material_world : public hittable {
  public:
    mutable int calls = 0;

    bool hit(const ray&, interval, hit_record& record) const override {
        ++calls;
        if (calls % 2 == 0) return false;
        record.point = point3(0, 0, 0);
        record.normal = vec3(0, 1, 0);
        record.mat = std::make_shared<lambertian>(color(0, 0, 0));
        return true;
    }
};

class ray_capture : public hittable {
  public:
    mutable ray last_ray;

    bool hit(const ray& r, interval, hit_record&) const override {
        last_ray = r;
        return false;
    }
};

class time_observer : public hittable {
  public:
    mutable int count = 0;
    mutable double sum = 0;
    mutable int first_half = 0;

    bool hit(const ray& r, interval, hit_record&) const override {
        assert(r.time() >= 0 && r.time() < 1);
        ++count;
        sum += r.time();
        if (r.time() < 0.5) ++first_half;
        return false;
    }
};

class lens_observer : public hittable {
  public:
    mutable int count = 0;
    mutable double radius_squared_sum = 0;

    bool hit(const ray& r, interval, hit_record&) const override {
        ++count;
        const auto origin = r.origin();
        const auto radius_squared = origin.x() * origin.x() + origin.y() * origin.y();
        assert(std::abs(origin.z()) < 1e-12);
        assert(radius_squared < 1.0);
        radius_squared_sum += radius_squared;
        const auto t = (-2.0 - origin.z()) / r.direction().z();
        const auto focus_point = r.at(t);
        assert(std::abs(focus_point.z() + 2.0) < 1e-12);
        assert(std::abs(focus_point.x()) <= 2.0);
        assert(std::abs(focus_point.y()) <= 2.0);
        return false;
    }
};

int main() {
    int ray_count = 0;
    counting_hittable world(ray_count);
    camera cam;
    cam.image_width = 2;
    cam.aspect_ratio = 1.0;
    cam.samples_per_pixel = 10;
    std::ostringstream image;
    std::ostringstream progress;
    cam.render(world, image, progress);

    std::istringstream input(image.str());
    std::string format;
    int width, height, maximum;
    input >> format >> width >> height >> maximum;
    assert(format == "P3" && width == 2 && height == 2 && maximum == 255);
    assert(ray_count == 2 * 2 * cam.samples_per_pixel);

    int red[4], green[4], blue[4];
    for (int i = 0; i < 4; ++i) {
        assert(input >> red[i] >> green[i] >> blue[i]);
        assert(red[i] >= 0 && red[i] <= 255);
        assert(green[i] >= 0 && green[i] <= 255);
        assert(blue[i] >= 0 && blue[i] <= 255);
    }
    assert(progress.str().find("Done.") != std::string::npos);

    camera timed_camera;
    timed_camera.image_width = 1;
    timed_camera.samples_per_pixel = 10000;
    timed_camera.max_depth = 1;
    time_observer times;
    std::ostringstream timed_image;
    timed_camera.render(times, timed_image, progress);
    assert(times.count == timed_camera.samples_per_pixel);
    assert(times.sum / times.count > 0.48 && times.sum / times.count < 0.52);
    assert(times.first_half > 4700 && times.first_half < 5300);

    cam.aspect_ratio = 4;
    std::ostringstream short_image;
    cam.render(world, short_image, progress);
    assert(short_image.str().find("P3\n2 1\n255\n") == 0);

    for (double invalid : {0.0, -1.0, std::numeric_limits<double>::infinity(),
                           std::numeric_limits<double>::quiet_NaN()}) {
        cam.aspect_ratio = invalid;
        bool rejected = false;
        try {
            cam.render(world, image, progress);
        } catch (const std::invalid_argument&) {
            rejected = true;
        }
        assert(rejected);

    }
    cam.aspect_ratio = 1;
    cam.image_width = 0;
    bool rejected = false;
    try {
        cam.render(world, image, progress);
    } catch (const std::invalid_argument&) {
        rejected = true;
    }
    assert(rejected);

    camera lens;
    lens.image_width = 1;
    lens.samples_per_pixel = 10000;
    lens.max_depth = 1;
    lens.vfov = 90;
    lens.focus_dist = 2;
    lens.defocus_angle = 2 * std::atan(0.5) * 180 / pi;
    lens_observer lens_world;
    std::ostringstream lens_image;
    lens.render(lens_world, lens_image, progress);
    assert(lens_world.count == lens.samples_per_pixel);
    const auto mean_radius_squared = lens_world.radius_squared_sum / lens_world.count;
    assert(mean_radius_squared > 0.47 && mean_radius_squared < 0.53);

    for (double invalid : {-1.0, 180.0, std::numeric_limits<double>::infinity(),
                           std::numeric_limits<double>::quiet_NaN()}) {
        lens.defocus_angle = invalid;
        rejected = false;
        try {
            lens.render(lens_world, lens_image, progress);
        } catch (const std::invalid_argument&) {
            rejected = true;
        }
        assert(rejected);
    }
    lens.defocus_angle = 0;
    for (double invalid : {0.0, -1.0, std::numeric_limits<double>::infinity(),
                           std::numeric_limits<double>::quiet_NaN()}) {
        lens.focus_dist = invalid;
        rejected = false;
        try {
            lens.render(lens_world, lens_image, progress);
        } catch (const std::invalid_argument&) {
            rejected = true;
        }
        assert(rejected);
    }
    cam.image_width = 2;
    cam.samples_per_pixel = 0;
    rejected = false;
    try {
        cam.render(world, image, progress);
    } catch (const std::invalid_argument&) {
        rejected = true;
    }
    assert(rejected);

    int bounce_count = 0;
    always_hit_hittable bouncing_world(bounce_count);
    cam.image_width = 2;
    cam.samples_per_pixel = 2;
    cam.max_depth = 3;
    std::ostringstream bounced_image;
    cam.render(bouncing_world, bounced_image, progress);
    assert(bounce_count == 2 * 2 * cam.samples_per_pixel * cam.max_depth);

    cam.max_depth = -1;
    rejected = false;
    try {
        cam.render(world, image, progress);
    } catch (const std::invalid_argument&) {
        rejected = true;
    }
    assert(rejected);

    scatter_observer observer;
    cam.image_width = 1;
    cam.samples_per_pixel = 10000;
    cam.max_depth = 2;
    std::ostringstream sampled_image;
    cam.render(observer, sampled_image, progress);
    assert(observer.calls == 2 * cam.samples_per_pixel);
    const auto mean_cosine = observer.cosine_sum / cam.samples_per_pixel;
    assert(mean_cosine > 0.63 && mean_cosine < 0.70);

    black_material_world black_world;
    cam.samples_per_pixel = 1;
    std::ostringstream black_image;
    cam.render(black_world, black_image, progress);
    assert(black_world.calls == 2);
    assert(black_image.str() == "P3\n1 1\n255\n0 0 0\n");

    camera positioned;
    positioned.image_width = 1;
    positioned.samples_per_pixel = 1;
    positioned.max_depth = 1;
    positioned.lookfrom = point3(3, 4, 5);
    positioned.lookat = point3(2, 4, 5);
    positioned.vup = vec3(0, 0, 1);
    positioned.vfov = 20;
    ray_capture capture;
    std::ostringstream positioned_image;
    positioned.render(capture, positioned_image, progress);
    assert((capture.last_ray.origin() - positioned.lookfrom).length() < 1e-12);
    const auto direction = unit_vector(capture.last_ray.direction());
    assert(dot(direction, vec3(-1, 0, 0)) > 0.96);

    for (double invalid : {0.0, 180.0, -1.0, std::numeric_limits<double>::infinity(),
                           std::numeric_limits<double>::quiet_NaN()}) {
        positioned.vfov = invalid;
        rejected = false;
        try {
            positioned.render(capture, positioned_image, progress);
        } catch (const std::invalid_argument&) {
            rejected = true;
        }
        assert(rejected);
    }
    positioned.vfov = 90;
    positioned.lookat = positioned.lookfrom;
    rejected = false;
    try {
        positioned.render(capture, positioned_image, progress);
    } catch (const std::invalid_argument&) {
        rejected = true;
    }
    assert(rejected);
    positioned.lookat = point3(2, 4, 5);
    positioned.vup = vec3(1, 0, 0);
    rejected = false;
    try {
        positioned.render(capture, positioned_image, progress);
    } catch (const std::invalid_argument&) {
        rejected = true;
    }
    assert(rejected);
}
