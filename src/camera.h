#ifndef CAMERA_H
#define CAMERA_H

#include "color.h"
#include "cube_map.h"
#include "hittable.h"
#include "material.h"
#include "rtweekend.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <exception>
#include <iostream>
#include <limits>
#include <mutex>
#include <optional>
#include <stdexcept>
#include <thread>
#include <vector>

class camera {
  public:
    double aspect_ratio = 1.0;
    int image_width = 100;
    int samples_per_pixel = 10;
    int max_depth = 50;
    int thread_count = 1;
    bool stratified_sampling = false;
    double vfov = 90;
    point3 lookfrom = point3(0, 0, 0);
    point3 lookat = point3(0, 0, -1);
    vec3 vup = vec3(0, 1, 0);
    double defocus_angle = 0;
    double focus_dist = 10;
    std::optional<color> background;
    std::shared_ptr<cube_map> skybox;
    bool light_only_sampling = false;
    bool mixture_sampling = false;

    void render(const hittable& world, std::ostream& out = std::cout,
                std::ostream& progress = std::clog) {
        render_world(world, nullptr, out, progress);
    }

    void render(const hittable& world, const hittable& lights, std::ostream& out = std::cout,
                std::ostream& progress = std::clog) {
        render_world(world, &lights, out, progress);
    }

  private:
    void render_world(const hittable& world, const hittable* lights,
                      std::ostream& out, std::ostream& progress) {
        if (mixture_sampling && (!lights || light_only_sampling)) {
            throw std::invalid_argument("Mixture sampling needs a light and no light-only mode");
        }
        initialize();

        if (thread_count == 1) {
            out << "P3\n" << image_width << ' ' << image_height << "\n255\n";
            for (int j = 0; j < image_height; ++j) {
                progress << "\rScanlines remaining: " << (image_height - j) << ' ' << std::flush;
                for (int i = 0; i < image_width; ++i) {
                    write_color(out, render_pixel(i, j, world, lights), progress);
                }
            }
        } else {
            render_parallel(world, lights, out, progress);
        }
        progress << "\rDone.                 \n";
    }

    color render_pixel(int i, int j, const hittable& world, const hittable* lights) const {
        color pixel_color(0, 0, 0);
        if (stratified_sampling) {
            for (int s_j = 0; s_j < sqrt_spp; ++s_j) {
                for (int s_i = 0; s_i < sqrt_spp; ++s_i) {
                    pixel_color += ray_color(get_ray(i, j, sample_square_stratified(s_i, s_j)),
                                             max_depth, world, lights);
                }
            }
        } else {
            for (int sample = 0; sample < samples_per_pixel; ++sample) {
                pixel_color += ray_color(get_ray(i, j, sample_square()), max_depth, world, lights);
            }
        }
        return pixel_samples_scale * pixel_color;
    }

    void render_parallel(const hittable& world, const hittable* lights,
                         std::ostream& out, std::ostream& progress) const {
        const auto width = static_cast<std::size_t>(image_width);
        const auto height = static_cast<std::size_t>(image_height);
        if (width > std::vector<color>().max_size() / height) {
            throw std::length_error("Image is too large to buffer");
        }
        std::vector<color> pixels(width * height);
        std::atomic<std::size_t> next_row(0);
        std::atomic<bool> failed(false);
        std::mutex mutex;
        std::exception_ptr error;
        int completed = 0;
        std::vector<std::thread> workers;
        const auto count = std::min(thread_count, image_height);
        workers.reserve(count);
        auto render_rows = [&]() {
            try {
                while (!failed) {
                    const auto row = next_row.fetch_add(1);
                    if (row >= height) break;
                    for (int i = 0; i < image_width; ++i) {
                        pixels[row * width + static_cast<std::size_t>(i)] =
                            render_pixel(i, static_cast<int>(row), world, lights);
                    }
                    std::lock_guard<std::mutex> lock(mutex);
                    ++completed;
                    progress << "\rScanlines remaining: " << (image_height - completed)
                             << ' ' << std::flush;
                }
            } catch (...) {
                failed = true;
                std::lock_guard<std::mutex> lock(mutex);
                if (!error) error = std::current_exception();
            }
        };
        try {
            for (int i = 0; i < count; ++i) workers.emplace_back(render_rows);
        } catch (...) {
            failed = true;
            for (auto& worker : workers) worker.join();
            throw;
        }
        for (auto& worker : workers) worker.join();
        if (error) std::rethrow_exception(error);

        out << "P3\n" << image_width << ' ' << image_height << "\n255\n";
        for (const auto& pixel : pixels) write_color(out, pixel, progress);
    }

    int image_height;
    double pixel_samples_scale;
    int sqrt_spp;
    double recip_sqrt_spp;
    point3 center;
    point3 pixel00_loc;
    vec3 pixel_delta_u;
    vec3 pixel_delta_v;
    vec3 defocus_disk_u;
    vec3 defocus_disk_v;

    void initialize() {
        if (thread_count <= 0) throw std::invalid_argument("Thread count must be positive");
        if (image_width <= 0 || samples_per_pixel <= 0 || max_depth < 0 ||
            !std::isfinite(aspect_ratio) || aspect_ratio <= 0) {
            throw std::invalid_argument(
                "Width and samples must be positive, depth can't be negative, "
                "and aspect ratio must be positive and finite");
        }
        const auto height = image_width / aspect_ratio;
        if (height > std::numeric_limits<int>::max()) {
            throw std::invalid_argument("Image height is too large");
        }
        if (!std::isfinite(vfov) || vfov <= 0 || vfov >= 180) {
            throw std::invalid_argument("Field of view must be between 0 and 180 degrees");
        }
        if (!std::isfinite(defocus_angle) || defocus_angle < 0 || defocus_angle >= 180 ||
            !std::isfinite(focus_dist) || focus_dist <= 0) {
            throw std::invalid_argument("Defocus angle must be at least 0 and less than 180; focus distance must be positive and finite");
        }
        for (int i = 0; i < 3; ++i) {
            if (!std::isfinite(lookfrom[i]) || !std::isfinite(lookat[i]) ||
                !std::isfinite(vup[i])) {
                throw std::invalid_argument("Camera position and orientation must be finite");
            }
            if (background && (!std::isfinite((*background)[i]) || (*background)[i] < 0)) {
                throw std::invalid_argument("Background color must be nonnegative and finite");
            }
        }
        const auto view = lookfrom - lookat;
        const auto view_length = view.length();
        const auto up_length = vup.length();
        if (!std::isfinite(view_length) || view_length <= 0 ||
            !std::isfinite(up_length) || up_length <= 0) {
            throw std::invalid_argument("Camera view and up vectors must be nonzero and finite");
        }
        const auto w = view / view_length;
        const auto right = cross(vup / up_length, w);
        const auto right_length = right.length();
        if (!std::isfinite(right_length) || right_length < 1e-8) {
            throw std::invalid_argument("Camera up vector can't be parallel to the view");
        }
        const auto u = right / right_length;
        const auto v = cross(w, u);
        image_height = height < 1 ? 1 : int(height);
        sqrt_spp = int(std::sqrt(samples_per_pixel));
        recip_sqrt_spp = 1.0 / sqrt_spp;
        pixel_samples_scale = stratified_sampling
                            ? 1.0 / (sqrt_spp * sqrt_spp)
                            : 1.0 / samples_per_pixel;

        const auto viewport_height = 2 * std::tan(degrees_to_radians(vfov) / 2) * focus_dist;
        const auto viewport_width = viewport_height * (double(image_width) / image_height);
        const auto defocus_radius = focus_dist * std::tan(degrees_to_radians(defocus_angle / 2));
        if (!std::isfinite(viewport_width) || !std::isfinite(viewport_height) ||
            !std::isfinite(defocus_radius)) {
            throw std::invalid_argument("Camera viewport size must be finite");
        }
        center = lookfrom;
        const vec3 viewport_u = viewport_width * u;
        const vec3 viewport_v = -viewport_height * v;
        pixel_delta_u = viewport_u / image_width;
        pixel_delta_v = viewport_v / image_height;
        const auto upper_left = center - focus_dist * w
                              - viewport_u / 2 - viewport_v / 2;
        pixel00_loc = upper_left + 0.5 * (pixel_delta_u + pixel_delta_v);
        defocus_disk_u = defocus_radius * u;
        defocus_disk_v = defocus_radius * v;
    }

    vec3 sample_square() const {
        return vec3(random_double() - 0.5, random_double() - 0.5, 0);
    }

    vec3 sample_square_stratified(int s_i, int s_j) const {
        const auto px = (s_i + random_double()) * recip_sqrt_spp - 0.5;
        const auto py = (s_j + random_double()) * recip_sqrt_spp - 0.5;
        return vec3(px, py, 0);
    }

    ray get_ray(int i, int j, const vec3& offset) const {
        const auto pixel_sample = pixel00_loc
                                + ((i + offset.x()) * pixel_delta_u)
                                + ((j + offset.y()) * pixel_delta_v);
        const auto p = defocus_angle == 0 ? vec3(0, 0, 0) : random_in_unit_disk();
        const auto origin = center + p.x() * defocus_disk_u + p.y() * defocus_disk_v;
        return ray(origin, pixel_sample - origin, random_double());
    }

    bool sample_scattering(const ray& incoming, const hit_record& record,
                           const scatter_record& srec, const hittable* lights,
                           ray& scattered, double& pdf_value) const {
        if (mixture_sampling) {
            auto light_pdf = std::make_shared<hittable_pdf>(*lights, record.point);
            mixture_pdf mixed_pdf(light_pdf, srec.pdf_ptr);
            scattered = ray(record.point, mixed_pdf.generate(), incoming.time());
            pdf_value = mixed_pdf.value(scattered.direction());
        } else if (lights) {
            hittable_pdf light_pdf(*lights, record.point);
            scattered = ray(record.point, light_pdf.generate(), incoming.time());
            pdf_value = light_pdf.value(scattered.direction());
        } else if (light_only_sampling) {
            auto on_light = point3(random_double(213, 343), 554, random_double(227, 332));
            auto to_light = on_light - record.point;
            auto distance_squared = to_light.length_squared();
            if (!std::isfinite(distance_squared)) {
                throw std::logic_error("Light sampling distance must be finite");
            }
            if (distance_squared == 0) return false;
            to_light = unit_vector(to_light);
            const auto light_area = (343 - 213) * (332 - 227);
            const auto light_cosine = std::fabs(to_light.y());
            if (light_cosine < 0.000001) return false;
            pdf_value = distance_squared / (light_cosine * light_area);
            scattered = ray(record.point, to_light, incoming.time());
        } else {
            scattered = ray(record.point, srec.pdf_ptr->generate(), incoming.time());
            pdf_value = srec.pdf_ptr->value(scattered.direction());
        }
        return true;
    }

    color ray_color(const ray& r, int depth, const hittable& world, const hittable* lights) const {
        if (depth <= 0) {
            return color(0, 0, 0);
        }

        hit_record record;
        if (world.hit(r, interval(0.001, infinity), record)) {
            if (!record.mat) {
                throw std::logic_error("Hit record has no material");
            }
            scatter_record srec;
            const auto emitted = record.mat->emitted(r, record, record.u, record.v, record.point);
            if (!record.mat->scatter(r, record, srec)) return emitted;
            if (srec.skip_pdf) {
                return emitted + srec.attenuation * ray_color(srec.skip_pdf_ray, depth - 1, world, lights);
            }
            if (!srec.pdf_ptr) throw std::logic_error("Scattering PDF is missing");
            ray scattered;
            double pdf_value;
            if (!sample_scattering(r, record, srec, lights, scattered, pdf_value)) return emitted;
            const auto scattering_pdf = record.mat->scattering_pdf(r, record, scattered);
            if (!std::isfinite(scattering_pdf) || scattering_pdf < 0) {
                throw std::logic_error("Scattering PDF must be nonnegative and finite");
            }
            if (scattering_pdf == 0) return emitted;
            if (!(pdf_value > 0) || !std::isfinite(pdf_value)) {
                throw std::logic_error("Sampling PDF must be positive and finite");
            }
            return emitted + (scattering_pdf / pdf_value) * srec.attenuation
                           * ray_color(scattered, depth - 1, world, lights);
        }

        if (skybox) return skybox->value(r.direction());
        if (background) return *background;
        const auto direction = unit_vector(r.direction());
        const auto blend = 0.5 * (direction.y() + 1.0);
        return (1.0 - blend) * color(1.0, 1.0, 1.0) + blend * color(0.5, 0.7, 1.0);
    }
};

#endif
