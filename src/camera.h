#ifndef CAMERA_H
#define CAMERA_H

#include "color.h"
#include "hittable.h"
#include "rtweekend.h"

#include <cmath>
#include <iostream>
#include <limits>
#include <stdexcept>

class camera {
  public:
    double aspect_ratio = 1.0;
    int image_width = 100;

    void render(const hittable& world, std::ostream& out = std::cout,
                std::ostream& progress = std::clog) {
        initialize();

        out << "P3\n" << image_width << ' ' << image_height << "\n255\n";
        for (int j = 0; j < image_height; ++j) {
            progress << "\rScanlines remaining: " << (image_height - j) << ' ' << std::flush;
            for (int i = 0; i < image_width; ++i) {
                const auto pixel_center = pixel00_loc + i * pixel_delta_u + j * pixel_delta_v;
                const ray r(center, pixel_center - center);
                write_color(out, ray_color(r, world));
            }
        }
        progress << "\rDone.                 \n";
    }

  private:
    int image_height;
    point3 center;
    point3 pixel00_loc;
    vec3 pixel_delta_u;
    vec3 pixel_delta_v;

    void initialize() {
        if (image_width <= 0 || !std::isfinite(aspect_ratio) || aspect_ratio <= 0) {
            throw std::invalid_argument("Image width and aspect ratio must be positive and finite");
        }
        const auto height = image_width / aspect_ratio;
        if (height > std::numeric_limits<int>::max()) {
            throw std::invalid_argument("Image height exceeds the supported range");
        }
        image_height = height < 1 ? 1 : int(height);

        const auto focal_length = 1.0;
        const auto viewport_height = 2.0;
        const auto viewport_width = viewport_height * (double(image_width) / image_height);
        center = point3(0, 0, 0);
        const vec3 viewport_u(viewport_width, 0, 0);
        const vec3 viewport_v(0, -viewport_height, 0);
        pixel_delta_u = viewport_u / image_width;
        pixel_delta_v = viewport_v / image_height;
        const auto upper_left = center - vec3(0, 0, focal_length)
                              - viewport_u / 2 - viewport_v / 2;
        pixel00_loc = upper_left + 0.5 * (pixel_delta_u + pixel_delta_v);
    }

    color ray_color(const ray& r, const hittable& world) const {
        hit_record record;
        if (world.hit(r, interval(0.0, infinity), record)) {
            return 0.5 * (record.normal + color(1, 1, 1));
        }

        const auto direction = unit_vector(r.direction());
        const auto blend = 0.5 * (direction.y() + 1.0);
        return (1.0 - blend) * color(1.0, 1.0, 1.0) + blend * color(0.5, 0.7, 1.0);
    }
};

#endif
