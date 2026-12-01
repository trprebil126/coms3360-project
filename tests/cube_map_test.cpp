#define STB_IMAGE_IMPLEMENTATION
#include "../src/camera.h"
#include "../src/hittable_list.h"

#include <array>
#include <cassert>
#include <limits>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>

class mirror_world : public hittable {
  public:
    mutable int calls = 0;
    mutable vec3 reflected;

    bool hit(const ray& r, interval, hit_record& record) const override {
        if (calls++ == 0) {
            record.point = point3(0, 0, 0);
            record.normal = -unit_vector(r.direction());
            record.mat = std::make_shared<metal>(color(1, 1, 1));
            return true;
        }
        reflected = r.direction();
        return false;
    }
};

int main() {
    const std::array<std::string, 6> files = {
        "assets/cube_map/pos_x.pnm", "assets/cube_map/neg_x.pnm",
        "assets/cube_map/pos_y.pnm", "assets/cube_map/neg_y.pnm",
        "assets/cube_map/pos_z.pnm", "assets/cube_map/neg_z.pnm"};
    auto skybox = std::make_shared<cube_map>(files);
    const std::array<vec3, 6> axes = {vec3(1, 0, 0), vec3(-1, 0, 0),
        vec3(0, 1, 0), vec3(0, -1, 0), vec3(0, 0, 1), vec3(0, 0, -1)};
    const std::array<vec3, 6> right = {vec3(0, 0, -1), vec3(0, 0, 1),
        vec3(1, 0, 0), vec3(1, 0, 0), vec3(1, 0, 0), vec3(-1, 0, 0)};
    const std::array<vec3, 6> up = {vec3(0, 1, 0), vec3(0, 1, 0),
        vec3(0, 0, -1), vec3(0, 0, 1), vec3(0, 1, 0), vec3(0, 1, 0)};
    for (int face = 0; face < 6; ++face) {
        const image_texture image(files[face]);
        for (int horizontal : {-1, 1}) {
            for (int vertical : {-1, 1}) {
                const auto direction = axes[face] + 0.5 * horizontal * right[face]
                                                   + 0.5 * vertical * up[face];
                const auto expected = image.value(horizontal < 0 ? 0.25 : 0.75,
                                                  vertical < 0 ? 0.25 : 0.75, point3());
                assert((skybox->value(direction) - expected).length_squared() == 0);
                assert((skybox->value(10 * direction) - expected).length_squared() == 0);
            }
        }
        const auto center = image.value(0.5, 0.5, point3());
        assert((skybox->value(axes[face]) - center).length_squared() == 0);
    }
    assert((skybox->value(vec3(1, 1, 0)) -
            image_texture(files[0]).value(0.5, 1, point3())).length_squared() == 0);

    for (const auto& direction : {vec3(0, 0, 0),
                                   vec3(std::numeric_limits<double>::infinity(), 0, 0),
                                   vec3(0, std::numeric_limits<double>::quiet_NaN(), 0)}) {
        bool rejected = false;
        try { skybox->value(direction); }
        catch (const std::invalid_argument&) { rejected = true; }
        assert(rejected);
    }
    auto bad_files = files;
    bad_files[0] = "tests/nonexistent-image-file.png";
    bool rejected = false;
    try { cube_map bad(bad_files); }
    catch (const std::runtime_error&) { rejected = true; }
    assert(rejected);
    bad_files = files;
    bad_files[1] = "tests/cube_map_wrong_size.pnm";
    rejected = false;
    try { cube_map bad(bad_files); }
    catch (const std::invalid_argument&) { rejected = true; }
    assert(rejected);
    bad_files = files;
    bad_files[5] = "tests/cube_map_not_square.pnm";
    rejected = false;
    try { cube_map bad(bad_files); }
    catch (const std::invalid_argument&) { rejected = true; }
    assert(rejected);

    camera cam;
    cam.image_width = 1;
    cam.samples_per_pixel = 1;
    cam.max_depth = 2;
    cam.vfov = 0.001;
    cam.lookat = point3(0.25, 0.25, -1);
    cam.background = color(0, 0, 0);
    cam.skybox = skybox;
    hittable_list empty;
    std::ostringstream image, progress, expected;
    cam.render(empty, image, progress);
    write_color(expected, skybox->value(vec3(0.25, 0.25, -1)));
    assert(image.str() == "P3\n1 1\n255\n" + expected.str());

    mirror_world mirror;
    std::ostringstream reflected_image, reflected_expected;
    cam.render(mirror, reflected_image, progress);
    assert(mirror.calls == 2);
    write_color(reflected_expected, skybox->value(mirror.reflected));
    assert(reflected_image.str() == "P3\n1 1\n255\n" + reflected_expected.str());
}
