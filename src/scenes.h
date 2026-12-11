#ifndef SCENES_H
#define SCENES_H

#include "rtweekend.h"

#include "camera.h"
#include "bvh.h"
#include "constant_medium.h"
#include "hittable_list.h"
#include "mesh.h"
#include "quad.h"
#include "quadric.h"
#include "sphere.h"
#include "triangle.h"

#include <memory>

inline void quadric_scene() {
    hittable_list world;
    auto ground = std::make_shared<checker_texture>(0.6, color(0.7, 0.7, 0.7), color(0.18, 0.18, 0.18));
    world.add(std::make_shared<sphere>(point3(0, -1000, 0), 1000, std::make_shared<lambertian>(ground)));
    auto copper = std::make_shared<metal>(color(0.85, 0.5, 0.25), 0.15);
    auto blue = std::make_shared<lambertian>(color(0.15, 0.4, 0.8));
    auto gold = std::make_shared<lambertian>(color(0.8, 0.55, 0.12));
    // x^2 + y^2/2.25 + z^2 = 1
    auto ellipsoid = std::make_shared<quadric>(ellipsoid_coefficients(vec3(1, 1.5, 1)),
        point3(-1, -1.5, -1), point3(1, 1.5, 1), copper);
    world.add(std::make_shared<translate>(ellipsoid, vec3(-2.5, 1.5, 0)));
    // x^2 + z^2 = 1, clipped to a height of 2
    auto cylinder = std::make_shared<quadric>(cylinder_coefficients(1), point3(-1, 0, -1), point3(1, 2, 1), blue);
    world.add(cylinder);
    // x^2 + z^2 = y, clipped to a height of 2
    auto paraboloid = std::make_shared<quadric>(paraboloid_coefficients(),
        point3(-1.5, 0, -1.5), point3(1.5, 2, 1.5), gold);
    world.add(std::make_shared<translate>(paraboloid, vec3(2.5, 0, 0)));

    camera cam;
    cam.aspect_ratio = 16.0 / 9.0;
    cam.image_width = 600;
    cam.samples_per_pixel = 100;
    cam.max_depth = 20;
    cam.thread_count = 4;
    cam.vfov = 40;
    cam.lookfrom = point3(6, 4, 11);
    cam.lookat = point3(0, 1, 0);
    cam.render(world);
}

inline void cube_map_scene() {
    hittable_list world;
    auto ground = std::make_shared<lambertian>(color(1, 1, 1));
    world.add(std::make_shared<sphere>(point3(0, -1000, 0), 1000, ground));
    auto earth = std::make_shared<lambertian>(std::make_shared<image_texture>("assets/earthmap.jpg"));
    world.add(std::make_shared<translate>(load_obj("assets/pyramid.obj", earth), vec3(0, 0, -0.5)));
    world.add(std::make_shared<sphere>(point3(-2, 0.75, 0.3), 0.75, std::make_shared<metal>(color(0.9, 0.9, 0.9))));
    world.add(std::make_shared<sphere>(point3(2, 0.75, 0.3), 0.75, std::make_shared<dielectric>(1.5)));
    world.add(std::make_shared<sphere>(point3(3.9, 0.7, 0.3), 0.7, earth));
    world.add(std::make_shared<triangle>(point3(-3.5, 0.02, 2.6), point3(-2.2, 0.02, 1.73),
        point3(-2.85, 1.5, 2.16), std::make_shared<lambertian>(color(0.8, 0.2, 0.1))));

    camera cam;
    cam.aspect_ratio = 16.0 / 9.0;
    cam.image_width = 600;
    cam.samples_per_pixel = 100;
    cam.max_depth = 20;
    cam.thread_count = 4;
    cam.vfov = 40;
    cam.lookfrom = point3(6, 3.5, 9);
    cam.lookat = point3(0, 0.7, 0);
    cam.skybox = std::make_shared<cube_map>(std::array<std::string, 6>{
        "assets/cube_map/pos_x.pnm", "assets/cube_map/neg_x.pnm", "assets/cube_map/pos_y.pnm", "assets/cube_map/neg_y.pnm", "assets/cube_map/pos_z.pnm", "assets/cube_map/neg_z.pnm"});
    cam.render(world);
}

inline void snowman_scene() {
    hittable_list world;
    auto snow = std::make_shared<lambertian>(color(0.88, 0.93, 1.0));
    auto ground = std::make_shared<lambertian>(color(0.82, 0.9, 1.0));
    auto coal = std::make_shared<lambertian>(color(0.025, 0.035, 0.05));
    auto scarf = std::make_shared<lambertian>(color(0.72, 0.08, 0.12));
    auto carrot = std::make_shared<lambertian>(color(1.0, 0.32, 0.04));
    auto twigs = std::make_shared<lambertian>(color(0.22, 0.1, 0.045));
    auto hat = std::make_shared<lambertian>(color(0.035, 0.045, 0.07));

    world.add(std::make_shared<sphere>(point3(0, -1000, 0), 1000, ground));
    world.add(std::make_shared<sphere>(point3(0, 0.95, 0), 0.95, snow));
    world.add(std::make_shared<sphere>(point3(0, 2.35, 0), 0.72, snow));
    world.add(std::make_shared<sphere>(point3(0, 3.38, 0), 0.5, snow));

    auto scarf_band = std::make_shared<quadric>(cylinder_coefficients(0.67),
        point3(-0.67, 0, -0.67), point3(0.67, 0.16, 0.67), scarf);
    world.add(std::make_shared<translate>(scarf_band, vec3(0, 2.9, 0)));

    auto hat_brim = std::make_shared<quadric>(cylinder_coefficients(0.62),
        point3(-0.62, 0, -0.62), point3(0.62, 0.12, 0.62), hat);
    world.add(std::make_shared<translate>(hat_brim, vec3(0, 3.78, 0)));
    auto hat_crown = std::make_shared<quadric>(cylinder_coefficients(0.38),
        point3(-0.38, 0, -0.38), point3(0.38, 0.72, 0.38), hat);
    world.add(std::make_shared<translate>(hat_crown, vec3(0, 3.86, 0)));

    world.add(std::make_shared<sphere>(point3(-0.17, 3.46, 0.46), 0.065, coal));
    world.add(std::make_shared<sphere>(point3(0.17, 3.46, 0.46), 0.065, coal));
    auto nose = std::make_shared<quadric>(ellipsoid_coefficients(vec3(0.11, 0.1, 0.36)),
        point3(-0.11, -0.1, -0.36), point3(0.11, 0.1, 0.36), carrot);
    world.add(std::make_shared<translate>(nose, vec3(0, 3.34, 0.55)));

    for (const auto y : {2.65, 2.35, 2.05}) {
        world.add(std::make_shared<sphere>(point3(0, y, 0.69), 0.075, coal));
    }

    auto left_arm = std::make_shared<quadric>(ellipsoid_coefficients(vec3(0.72, 0.085, 0.09)),
        point3(-0.72, -0.085, -0.09), point3(0.72, 0.085, 0.09), twigs);
    world.add(std::make_shared<translate>(std::make_shared<rotate_y>(left_arm, -18), vec3(-0.9, 2.63, 0)));
    auto right_arm = std::make_shared<quadric>(ellipsoid_coefficients(vec3(0.72, 0.085, 0.09)),
        point3(-0.72, -0.085, -0.09), point3(0.72, 0.085, 0.09), twigs);
    world.add(std::make_shared<translate>(std::make_shared<rotate_y>(right_arm, 18), vec3(0.9, 2.63, 0)));

    auto rock = std::make_shared<lambertian>(std::make_shared<noise_texture>(2));
    hittable_list rocks;
    rocks.add(std::make_shared<sphere>(point3(-3.2, 0.45, -2), 0.55, rock));
    rocks.add(std::make_shared<sphere>(point3(-4.2, 0.35, -3), 0.45, rock));
    rocks.add(std::make_shared<sphere>(point3(2.4, 0.4, -3), 0.5, rock));
    rocks.add(std::make_shared<sphere>(point3(3.2, 0.3, -3.5), 0.4, rock));
    world.add(std::make_shared<bvh_node>(rocks));

    auto moon = std::make_shared<diffuse_light>(color(0.8, 0.85, 1.0));
    world.add(std::make_shared<sphere>(point3(1.5, 5.2, -9), 0.8, moon));

    auto tree_texture = std::make_shared<image_texture>("assets/handpainted-pine-tree/textures/PineTree_001.png");
    auto tree_material = std::make_shared<lambertian>(tree_texture);
    auto tree = load_obj("assets/handpainted-pine-tree/tree.obj", tree_material);
    world.add(std::make_shared<translate>(tree, vec3(-6.6, 0, -3.0)));
    world.add(std::make_shared<translate>(tree, vec3(-4.8, 0, -4.0)));
    world.add(std::make_shared<translate>(tree, vec3(3.0, 0, -5.5)));

    auto creeper_texture = std::make_shared<image_texture>("assets/minecraft-creeper/textures/gltf_embedded_0.png");
    auto creeper_material = std::make_shared<lambertian>(creeper_texture);
    auto creeper = load_obj("assets/minecraft-creeper/creeper.obj", creeper_material);
    world.add(std::make_shared<translate>(std::make_shared<rotate_y>(creeper, 180), vec3(2.2, 0, -2.4)));

    hittable_list flakes;
    for (int i = 0; i < 100; ++i) {
        point3 position(random_double(-6, 6), random_double(0.3, 5.5), random_double(-1, 5));
        flakes.add(std::make_shared<sphere>(position, random_double(0.02, 0.045), snow));
    }
    world.add(std::make_shared<bvh_node>(flakes));

    auto torch_texture = std::make_shared<image_texture>("assets/minecraft-torch/textures/Diffuse.png");
    auto torch_material = std::make_shared<lambertian>(torch_texture);
    auto torch = load_obj("assets/minecraft-torch/torch.obj", torch_material);
    world.add(std::make_shared<translate>(torch, vec3(1.65, 0.624303, 1.35)));
    auto torch_light = std::make_shared<diffuse_light>(color(100, 55, 22));
    auto light = std::make_shared<sphere>(point3(1.65, 1.36, 1.35), 0.16, torch_light);
    world.add(light);

    auto smoke1 = std::make_shared<sphere>(point3(1.7, 1.68, 1.35), 0.18, snow);
    auto smoke2 = std::make_shared<sphere>(point3(1.8, 1.96, 1.35), 0.23, snow);
    auto smoke3 = std::make_shared<sphere>(point3(1.95, 2.26, 1.35), 0.28, snow);
    world.add(std::make_shared<constant_medium>(smoke1, 1.3, color(0.45, 0.45, 0.45)));
    world.add(std::make_shared<constant_medium>(smoke2, 1.0, color(0.45, 0.45, 0.45)));
    world.add(std::make_shared<constant_medium>(smoke3, 0.7, color(0.45, 0.45, 0.45)));

    camera cam;
    cam.aspect_ratio = 16.0 / 9.0;
    cam.image_width = 600;
    cam.samples_per_pixel = 1500;
    cam.max_depth = 20;
    cam.thread_count = 4;
    cam.background = color(0.012, 0.02, 0.055);
    cam.mixture_sampling = true;
    cam.vfov = 35;
    cam.lookfrom = point3(4.5, 4.2, 10);
    cam.lookat = point3(0, 2.25, 0);
    cam.render(world, *light);
}

inline void mesh_scene() {
    hittable_list world;
    auto texture = std::make_shared<image_texture>("assets/earthmap.jpg");
    auto surface = std::make_shared<lambertian>(texture);
    world.add(load_obj("assets/pyramid.obj", surface));
    world.add(std::make_shared<sphere>(point3(0, -1000, 0), 1000, std::make_shared<lambertian>(color(0.7, 0.7, 0.7))));
    camera cam;
    cam.aspect_ratio = 1;
    cam.image_width = 600;
    cam.samples_per_pixel = 100;
    cam.max_depth = 20;
    cam.vfov = 35;
    cam.lookfrom = point3(4, 3, 6);
    cam.lookat = point3(0, 0.8, 0);
    cam.vup = vec3(0, 1, 0);
    cam.render(world);
}

inline void textured_triangles() {
    auto texture = std::make_shared<image_texture>("assets/earthmap.jpg");
    auto surface = std::make_shared<diffuse_light>(texture);
    hittable_list world;
    world.add(std::make_shared<triangle>(point3(-1, -1, -1), point3(1, 0, -1), point3(-1, 1, -1),
        triangle::uv{0, 0}, triangle::uv{1, 1}, triangle::uv{0, 1}, surface));
    world.add(std::make_shared<triangle>(point3(-1, -1, -1), point3(1, -1, -1), point3(1, 1, -1),
        triangle::uv{0, 0}, triangle::uv{1, 0}, triangle::uv{1, 1}, surface));

    camera cam;
    cam.aspect_ratio = 1;
    cam.image_width = 600;
    cam.samples_per_pixel = 100;
    cam.max_depth = 1;
    cam.vfov = 90;
    cam.lookfrom = point3(0, 0, 0);
    cam.lookat = point3(0, 0, -1);
    cam.background = color(0, 0, 0);
    cam.render(world);
}

inline void bouncing_spheres() {
    hittable_list world;
    auto checker = std::make_shared<checker_texture>(0.32, color(0.2, 0.3, 0.1), color(0.9, 0.9, 0.9));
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
                const color albedo(random_double(0.5, 1), random_double(0.5, 1), random_double(0.5, 1));
                sphere_material = std::make_shared<metal>(albedo, random_double(0, 0.5));
                world.add(std::make_shared<sphere>(center, 0.2, sphere_material));
            } else {
                sphere_material = std::make_shared<dielectric>(1.5);
                world.add(std::make_shared<sphere>(center, 0.2, sphere_material));
            }
        }
    }

    world.add(std::make_shared<sphere>(point3(0, 1, 0), 1.0, std::make_shared<dielectric>(1.5)));
    world.add(std::make_shared<sphere>(point3(-4, 1, 0), 1.0, std::make_shared<lambertian>(color(0.4, 0.2, 0.1))));
    world.add(std::make_shared<sphere>(point3(4, 1, 0), 1.0, std::make_shared<metal>(color(0.7, 0.6, 0.5), 0.0)));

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

inline void checkered_spheres() {
    hittable_list world;
    auto checker = std::make_shared<checker_texture>(0.32, color(0.2, 0.3, 0.1), color(0.9, 0.9, 0.9));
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

inline void earth() {
    auto texture = std::make_shared<image_texture>("assets/earthmap.jpg");
    auto surface = std::make_shared<lambertian>(texture);
    hittable_list world;
    world.add(std::make_shared<sphere>(point3(0, 0, 0), 2, surface));

    camera cam;
    cam.aspect_ratio = 16.0 / 9.0;
    cam.image_width = 400;
    cam.samples_per_pixel = 100;
    cam.max_depth = 50;
    cam.vfov = 20;
    cam.lookfrom = point3(0, 0, 12);
    cam.lookat = point3(0, 0, 0);
    cam.vup = vec3(0, 1, 0);
    cam.defocus_angle = 0;
    cam.render(world);
}

inline void perlin_spheres() {
    hittable_list world;
    auto texture = std::make_shared<noise_texture>(4);
    auto material = std::make_shared<lambertian>(texture);
    world.add(std::make_shared<sphere>(point3(0, -1000, 0), 1000, material));
    world.add(std::make_shared<sphere>(point3(0, 2, 0), 2, material));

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

inline void quads() {
    hittable_list world;
    auto left_red = std::make_shared<lambertian>(color(1.0, 0.2, 0.2));
    auto back_green = std::make_shared<lambertian>(color(0.2, 1.0, 0.2));
    auto right_blue = std::make_shared<lambertian>(color(0.2, 0.2, 1.0));
    auto upper_orange = std::make_shared<lambertian>(color(1.0, 0.5, 0.0));
    auto lower_teal = std::make_shared<lambertian>(color(0.2, 0.8, 0.8));

    world.add(std::make_shared<quad>(point3(-3, -2, 5), vec3(0, 0, -4), vec3(0, 4, 0), left_red));
    world.add(std::make_shared<quad>(point3(-2, -2, 0), vec3(4, 0, 0), vec3(0, 4, 0), back_green));
    world.add(std::make_shared<quad>(point3(3, -2, 1), vec3(0, 0, 4), vec3(0, 4, 0), right_blue));
    world.add(std::make_shared<quad>(point3(-2, 3, 1), vec3(4, 0, 0), vec3(0, 0, 4), upper_orange));
    world.add(std::make_shared<quad>(point3(-2, -3, 5), vec3(4, 0, 0), vec3(0, 0, -4), lower_teal));

    camera cam;
    cam.aspect_ratio = 1.0;
    cam.image_width = 400;
    cam.samples_per_pixel = 100;
    cam.max_depth = 50;
    cam.vfov = 80;
    cam.lookfrom = point3(0, 0, 9);
    cam.lookat = point3(0, 0, 0);
    cam.vup = vec3(0, 1, 0);
    cam.defocus_angle = 0;
    cam.render(world);
}

inline void simple_light() {
    hittable_list world;
    auto pertext = std::make_shared<noise_texture>(4);
    auto surface = std::make_shared<lambertian>(pertext);
    world.add(std::make_shared<sphere>(point3(0, -1000, 0), 1000, surface));
    world.add(std::make_shared<sphere>(point3(0, 2, 0), 2, surface));

    auto difflight = std::make_shared<diffuse_light>(color(4, 4, 4));
    world.add(std::make_shared<sphere>(point3(0, 7, 0), 2, difflight));
    world.add(std::make_shared<quad>(point3(3, 1, -2), vec3(2, 0, 0), vec3(0, 2, 0), difflight));

    camera cam;
    cam.aspect_ratio = 16.0 / 9.0;
    cam.image_width = 400;
    cam.samples_per_pixel = 100;
    cam.max_depth = 50;
    cam.background = color(0, 0, 0);
    cam.vfov = 20;
    cam.lookfrom = point3(26, 3, 6);
    cam.lookat = point3(0, 2, 0);
    cam.vup = vec3(0, 1, 0);
    cam.defocus_angle = 0;
    cam.render(world);
}

inline void cornell_box() {
    hittable_list world;
    auto red = std::make_shared<lambertian>(color(0.65, 0.05, 0.05));
    auto white = std::make_shared<lambertian>(color(0.73, 0.73, 0.73));
    auto green = std::make_shared<lambertian>(color(0.12, 0.45, 0.15));
    auto light = std::make_shared<diffuse_light>(color(15, 15, 15));

    world.add(std::make_shared<quad>(point3(555, 0, 0), vec3(0, 555, 0), vec3(0, 0, 555), green));
    world.add(std::make_shared<quad>(point3(0, 0, 0), vec3(0, 555, 0), vec3(0, 0, 555), red));
    world.add(std::make_shared<quad>(point3(343, 554, 332), vec3(-130, 0, 0), vec3(0, 0, -105), light));
    world.add(std::make_shared<quad>(point3(0, 0, 0), vec3(555, 0, 0), vec3(0, 0, 555), white));
    world.add(std::make_shared<quad>(point3(555, 555, 555), vec3(-555, 0, 0), vec3(0, 0, -555), white));
    world.add(std::make_shared<quad>(point3(0, 0, 555), vec3(555, 0, 0), vec3(0, 555, 0), white));
    std::shared_ptr<hittable> box1 = box(point3(0, 0, 0), point3(165, 330, 165), white);
    box1 = std::make_shared<rotate_y>(box1, 15);
    box1 = std::make_shared<translate>(box1, vec3(265, 0, 295));
    world.add(box1);

    std::shared_ptr<hittable> box2 = box(point3(0, 0, 0), point3(165, 165, 165), white);
    box2 = std::make_shared<rotate_y>(box2, -18);
    box2 = std::make_shared<translate>(box2, vec3(130, 0, 65));
    world.add(box2);

    camera cam;
    cam.aspect_ratio = 1.0;
    cam.image_width = 600;
    cam.samples_per_pixel = 200;
    cam.max_depth = 50;
    cam.background = color(0, 0, 0);
    cam.vfov = 40;
    cam.lookfrom = point3(278, 278, -800);
    cam.lookat = point3(278, 278, 0);
    cam.vup = vec3(0, 1, 0);
    cam.defocus_angle = 0;
    cam.render(world);
}

inline void cornell_smoke() {
    hittable_list world;
    auto red = std::make_shared<lambertian>(color(0.65, 0.05, 0.05));
    auto white = std::make_shared<lambertian>(color(0.73, 0.73, 0.73));
    auto green = std::make_shared<lambertian>(color(0.12, 0.45, 0.15));
    auto light = std::make_shared<diffuse_light>(color(7, 7, 7));
    world.add(std::make_shared<quad>(point3(555, 0, 0), vec3(0, 555, 0), vec3(0, 0, 555), green));
    world.add(std::make_shared<quad>(point3(0, 0, 0), vec3(0, 555, 0), vec3(0, 0, 555), red));
    world.add(std::make_shared<quad>(point3(113, 554, 127), vec3(330, 0, 0), vec3(0, 0, 305), light));
    world.add(std::make_shared<quad>(point3(0, 555, 0), vec3(555, 0, 0), vec3(0, 0, 555), white));
    world.add(std::make_shared<quad>(point3(0, 0, 0), vec3(555, 0, 0), vec3(0, 0, 555), white));
    world.add(std::make_shared<quad>(point3(0, 0, 555), vec3(555, 0, 0), vec3(0, 555, 0), white));

    std::shared_ptr<hittable> box1 = box(point3(0, 0, 0), point3(165, 330, 165), white);
    box1 = std::make_shared<rotate_y>(box1, 15);
    box1 = std::make_shared<translate>(box1, vec3(265, 0, 295));
    std::shared_ptr<hittable> box2 = box(point3(0, 0, 0), point3(165, 165, 165), white);
    box2 = std::make_shared<rotate_y>(box2, -18);
    box2 = std::make_shared<translate>(box2, vec3(130, 0, 65));
    world.add(std::make_shared<constant_medium>(box1, 0.01, color(0, 0, 0)));
    world.add(std::make_shared<constant_medium>(box2, 0.01, color(1, 1, 1)));

    camera cam;
    cam.aspect_ratio = 1.0;
    cam.image_width = 600;
    cam.samples_per_pixel = 200;
    cam.max_depth = 50;
    cam.background = color(0, 0, 0);
    cam.vfov = 40;
    cam.lookfrom = point3(278, 278, -800);
    cam.lookat = point3(278, 278, 0);
    cam.vup = vec3(0, 1, 0);
    cam.defocus_angle = 0;
    cam.render(world);
}

inline void final_scene(int image_width, int samples_per_pixel, int max_depth) {
    hittable_list boxes1;
    auto ground = std::make_shared<lambertian>(color(0.48, 0.83, 0.53));

    int boxes_per_side = 20;
    for (int i = 0; i < boxes_per_side; ++i) {
        for (int j = 0; j < boxes_per_side; ++j) {
            auto w = 100.0;
            auto x0 = -1000.0 + i * w;
            auto z0 = -1000.0 + j * w;
            auto y0 = 0.0;
            auto x1 = x0 + w;
            auto y1 = random_double(1, 101);
            auto z1 = z0 + w;
            boxes1.add(box(point3(x0, y0, z0), point3(x1, y1, z1), ground));
        }
    }

    hittable_list world;
    world.add(std::make_shared<bvh_node>(boxes1));

    auto light = std::make_shared<diffuse_light>(color(7, 7, 7));
    world.add(std::make_shared<quad>(point3(123, 554, 147), vec3(300, 0, 0), vec3(0, 0, 265), light));

    auto center1 = point3(400, 400, 200);
    auto center2 = center1 + vec3(30, 0, 0);
    auto sphere_material = std::make_shared<lambertian>(color(0.7, 0.3, 0.1));
    world.add(std::make_shared<sphere>(center1, center2, 50, sphere_material));
    world.add(std::make_shared<sphere>(point3(260, 150, 45), 50, std::make_shared<dielectric>(1.5)));
    world.add(std::make_shared<sphere>(point3(0, 150, 145), 50, std::make_shared<metal>(color(0.8, 0.8, 0.9), 1.0)));

    auto boundary = std::make_shared<sphere>(point3(360, 150, 145), 70, std::make_shared<dielectric>(1.5));
    world.add(boundary);
    world.add(std::make_shared<constant_medium>(boundary, 0.2, color(0.2, 0.4, 0.9)));
    boundary = std::make_shared<sphere>(point3(0, 0, 0), 5000, std::make_shared<dielectric>(1.5));
    world.add(std::make_shared<constant_medium>(boundary, 0.0001, color(1, 1, 1)));

    auto emat = std::make_shared<lambertian>(std::make_shared<image_texture>("assets/earthmap.jpg"));
    world.add(std::make_shared<sphere>(point3(400, 200, 400), 100, emat));
    auto pertext = std::make_shared<noise_texture>(0.2);
    world.add(std::make_shared<sphere>(point3(220, 280, 300), 80, std::make_shared<lambertian>(pertext)));

    hittable_list boxes2;
    auto white = std::make_shared<lambertian>(color(0.73, 0.73, 0.73));
    int ns = 1000;
    for (int j = 0; j < ns; ++j) {
        boxes2.add(std::make_shared<sphere>(point3(random_double(0, 165), random_double(0, 165), random_double(0, 165)),
            10, white));
    }
    world.add(std::make_shared<translate>(std::make_shared<rotate_y>(std::make_shared<bvh_node>(boxes2), 15),
        vec3(-100, 270, 395)));

    camera cam;
    cam.aspect_ratio = 1.0;
    cam.image_width = image_width;
    cam.samples_per_pixel = samples_per_pixel;
    cam.max_depth = max_depth;
    cam.background = color(0, 0, 0);
    cam.vfov = 40;
    cam.lookfrom = point3(478, 278, -600);
    cam.lookat = point3(278, 278, 0);
    cam.vup = vec3(0, 1, 0);
    cam.defocus_angle = 0;
    cam.render(world);
}

struct cornell_options {
    bool stratified_sampling = false;
    bool uniform_sampling = false;
    bool uniform_material = false;
    bool light_only_sampling = false;
    bool hittable_light_sampling = false;
    bool mixture_sampling = false;
    bool sphere_sampling = false;
    bool sample_sphere_and_light = false;
    bool add_triangle = false;
};

inline void cornell_box_baseline(const cornell_options& options = {}) {
    hittable_list world;

    const auto diffuse = [&options](const color& albedo)
        -> std::shared_ptr<material> {
        if (options.uniform_material) return std::make_shared<uniform_diffuse>(albedo);
        return std::make_shared<lambertian>(albedo, options.uniform_sampling);
    };
    auto red = diffuse(color(0.65, 0.05, 0.05));
    auto white = diffuse(color(0.73, 0.73, 0.73));
    auto green = diffuse(color(0.12, 0.45, 0.15));
    auto light = std::make_shared<diffuse_light>(color(15, 15, 15), true);

    world.add(std::make_shared<quad>(point3(555, 0, 0), vec3(0, 0, 555), vec3(0, 555, 0), green));
    world.add(std::make_shared<quad>(point3(0, 0, 555), vec3(0, 0, -555), vec3(0, 555, 0), red));
    world.add(std::make_shared<quad>(point3(0, 555, 0), vec3(555, 0, 0), vec3(0, 0, 555), white));
    world.add(std::make_shared<quad>(point3(0, 0, 555), vec3(555, 0, 0), vec3(0, 0, -555), white));
    world.add(std::make_shared<quad>(point3(555, 0, 555), vec3(-555, 0, 0), vec3(0, 555, 0), white));
    auto lights = std::make_shared<quad>(point3(213, 554, 227), vec3(130, 0, 0), vec3(0, 0, 105), light);
    world.add(lights);

    std::shared_ptr<hittable> box1 = box(point3(0, 0, 0), point3(165, 330, 165), white);
    box1 = std::make_shared<rotate_y>(box1, 15);
    box1 = std::make_shared<translate>(box1, vec3(265, 0, 295));
    world.add(box1);

    std::shared_ptr<sphere> glass_sphere;
    if (options.sphere_sampling || options.sample_sphere_and_light) {
        glass_sphere = std::make_shared<sphere>(point3(options.add_triangle ? 278 : 190, 90, 190), 90,
                                               std::make_shared<dielectric>(1.5));
        world.add(glass_sphere);
    } else {
        std::shared_ptr<hittable> box2 = box(point3(0, 0, 0), point3(165, 165, 165), white);
        box2 = std::make_shared<rotate_y>(box2, -18);
        box2 = std::make_shared<translate>(box2, vec3(130, 0, 65));
        world.add(box2);
    }

    if (options.add_triangle) {
        auto aluminum = std::make_shared<metal>(color(0.8, 0.85, 0.88), 0.0);
        world.add(std::make_shared<triangle>(
            point3(85, 80, 350), point3(260, 80, 288), point3(172.5, 390, 319), aluminum));
    }

    camera cam;
    cam.aspect_ratio = 1.0;
    cam.image_width = 600;
    cam.samples_per_pixel = options.mixture_sampling ? 1000
                          : (options.light_only_sampling || options.hittable_light_sampling) ? 10 : 64;
    cam.max_depth = 50;
    cam.stratified_sampling = options.stratified_sampling;
    cam.thread_count = 4;
    cam.light_only_sampling = options.light_only_sampling;
    cam.mixture_sampling = options.mixture_sampling;
    cam.background = color(0, 0, 0);
    cam.vfov = 40;
    cam.lookfrom = point3(278, 278, -800);
    cam.lookat = point3(278, 278, 0);
    cam.vup = vec3(0, 1, 0);
    cam.defocus_angle = 0;
    if (options.sample_sphere_and_light) {
        //check glass sphere and light
        hittable_list targets;
        targets.add(lights);
        targets.add(glass_sphere);
        cam.render(world, targets);
    } else if (options.sphere_sampling) cam.render(world, *glass_sphere);
    else if (options.hittable_light_sampling || options.mixture_sampling) cam.render(world, *lights);
    else cam.render(world);
}

inline void cornell_scene() {
    cornell_options options;
    options.stratified_sampling = true;
    options.mixture_sampling = true;
    options.sample_sphere_and_light = true;
    options.add_triangle = true;
    cornell_box_baseline(options);
}

#endif
