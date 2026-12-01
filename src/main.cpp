#include "rtweekend.h"

#include "camera.h"
#include "bvh.h"
#include "hittable_list.h"
#include "sphere.h"

#include <memory>

void bouncing_spheres() {
    // World
    hittable_list world;
    auto checker = std::make_shared<checker_texture>(0.32, color(0.2, 0.3, 0.1),
                                                     color(0.9, 0.9, 0.9));
    auto ground = std::make_shared<lambertian>(checker);
    world.add(std::make_shared<sphere>(point3(0, -1000, 0), 1000, ground));

    for (int a = -11; a < 11; ++a) {
        for (int b = -11; b < 11; ++b) {
            const auto choice = random_double();
            const point3 center(a + 0.9 * random_double(), 0.2, b + 0.9 * random_double());
            if ((center - point3(4, 0.2, 0)).length() <= 0.9) {
                continue;
            }

            std::shared_ptr<material> sphere_material;
            if (choice < 0.8) {
                const color first(random_double(), random_double(), random_double());
                const color second(random_double(), random_double(), random_double());
                sphere_material = std::make_shared<lambertian>(first * second);
                const auto end_center = center + vec3(0, random_double(0, 0.5), 0);
                world.add(std::make_shared<sphere>(center, end_center, 0.2, sphere_material));
            } else if (choice < 0.95) {
                const color albedo(random_double(0.5, 1), random_double(0.5, 1),
                                   random_double(0.5, 1));
                sphere_material = std::make_shared<metal>(albedo, random_double(0, 0.5));
                world.add(std::make_shared<sphere>(center, 0.2, sphere_material));
            } else {
                sphere_material = std::make_shared<dielectric>(1.5);
                world.add(std::make_shared<sphere>(center, 0.2, sphere_material));
            }
        }
    }

    world.add(std::make_shared<sphere>(point3(0, 1, 0), 1.0,
                                       std::make_shared<dielectric>(1.5)));
    world.add(std::make_shared<sphere>(point3(-4, 1, 0), 1.0,
                                       std::make_shared<lambertian>(color(0.4, 0.2, 0.1))));
    world.add(std::make_shared<sphere>(point3(4, 1, 0), 1.0,
                                       std::make_shared<metal>(color(0.7, 0.6, 0.5), 0.0)));

    // Camera
    camera cam;
    cam.aspect_ratio = 16.0 / 9.0;
    cam.image_width = 400;
    cam.samples_per_pixel = 100;
    cam.max_depth = 50;
    cam.vfov = 20;
    cam.lookfrom = point3(13, 2, 3);
    cam.lookat = point3(0, 0, 0);
    cam.vup = vec3(0, 1, 0);
    cam.defocus_angle = 0.6;
    cam.focus_dist = 10.0;
    const bvh_node accelerated_world(world);
    cam.render(accelerated_world);
}

void checkered_spheres() {
    hittable_list world;
    auto checker = std::make_shared<checker_texture>(0.32, color(0.2, 0.3, 0.1),
                                                     color(0.9, 0.9, 0.9));
    auto material = std::make_shared<lambertian>(checker);
    world.add(std::make_shared<sphere>(point3(0, -10, 0), 10, material));
    world.add(std::make_shared<sphere>(point3(0, 10, 0), 10, material));

    camera cam;
    cam.aspect_ratio = 16.0 / 9.0;
    cam.image_width = 400;
    cam.samples_per_pixel = 100;
    cam.max_depth = 50;
    cam.vfov = 20;
    cam.lookfrom = point3(13, 2, 3);
    cam.lookat = point3(0, 0, 0);
    cam.vup = vec3(0, 1, 0);
    cam.defocus_angle = 0;
    cam.render(world);
}

int main() {
    checkered_spheres();
}
