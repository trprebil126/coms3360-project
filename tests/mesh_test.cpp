#define STB_IMAGE_IMPLEMENTATION
#include "../src/material.h"
#include "../src/mesh.h"
#include "../src/transform.h"

#include <cassert>
#include <cmath>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>

int main() {
    auto texture = std::make_shared<image_texture>("tests/image_fixture.pnm");
    auto mat = std::make_shared<lambertian>(texture);
    std::istringstream input("# textured square\n"
        "o square\n"
        "v 0 0 -2\nv 2 0 -2\nv 2 2 -2\nv 0 2 -2\n"
        "vt 0 0\nvt 1 0\nvt 1 1\nvt 0 1\n"
        "f 1/1 2/2 3/3 # first face\n"
        "f -4/-4 -2/-2 -1/-1\n");
    const auto list = read_obj(input, "square", mat);
    assert(list.get_objects().size() == 2);
    bvh_node mesh(list);
    hit_record hit;
    const ray r(point3(0.5, 1.5, 0), vec3(0, 0, -1), 0.3);
    assert(mesh.hit(r, interval(0.001, infinity), hit));
    assert(hit.mat == mat && std::abs(hit.t - 2) < 1e-12);
    assert(std::abs(hit.u - 0.25) < 1e-12 && std::abs(hit.v - 0.75) < 1e-12);
    scatter_record scattered;
    assert(hit.mat->scatter(r, hit, scattered));
    assert((scattered.attenuation - texture->value(0.25, 0.75, hit.point)).length_squared() == 0);
    assert(!mesh.hit(ray(point3(3, 3, 0), vec3(0, 0, -1)), interval(0.001, infinity), hit));
    const translate moved(std::make_shared<bvh_node>(list), vec3(3, 0, 0));
    assert(moved.hit(ray(point3(3.5, 1.5, 0), vec3(0, 0, -1)), interval(0.001, infinity), hit));

    std::istringstream plain("v 0 0 -2\nv 2 0 -2\nv 0 2 -2\nf 1 2 3\n");
    const auto plain_mesh = read_obj(plain, "plain", mat);
    assert(plain_mesh.hit(ray(point3(0.5, 0.5, 0), vec3(0, 0, -1)), interval(0.001, infinity), hit));
    assert(hit.u == 0.25 && hit.v == 0.25);
    const auto pyramid = load_obj("assets/pyramid.obj", mat);
    assert(pyramid->hit(ray(point3(0, 0.5, 4), vec3(0, 0, -1)), interval(0.001, infinity), hit));

    for (const std::string bad : {
             "v 0 0\n", "vt 0\n", "v nan 0 0\n", "vn 0 0 1\n", "v 0 0 0\nv 1 0 0\nv 0 1 0\nf 1 2 3 1\n",
             "v 0 0 0\nv 1 0 0\nv 0 1 0\nf 0 2 3\n", "v 0 0 0\nv 1 0 0\nv 0 1 0\nf -4 2 3\n",
             "v 0 0 0\nv 1 0 0\nv 0 1 0\nf 1/1 2 3\n",
             "v 0 0 0\nv 1 0 0\nv 0 1 0\nf 1//1 2//1 3//1\n",
             "v 0 0 0\nv 1 0 0\nv 0 1 0\nvt 0 0\nf 1/0 2/1 3/1\n",
             "v 0 0 0\nv 1 0 0\nv 0 1 0\nvt 0 0\nf 1/-2 2/-1 3/-1\n",
             "v 0 0 0\nv 1 0 0\nv 0 1 0\nvt 0 0\nf 1/ 2/1 3/1\n", "v 0 0 0\nv 1 0 0\nv 2 0 0\nf 1 2 3\n",
             "# empty\n"}) {
        std::istringstream invalid(bad);
        bool rejected = false;
        try { read_obj(invalid, "bad", mat); }
        catch (const std::runtime_error& e) {
            rejected = std::string(e.what()).find("bad") != std::string::npos;
        }
        assert(rejected);
    }
    for (const std::string face : {"f 1 2 3 1", "f 1/1 2 3", "f 1//1 2//1 3//1",
                                   "f -4 2 3"}) {
        std::istringstream invalid("v 0 0 0\nv 1 0 0\nv 0 1 0\n" + face + "\n");
        bool has_line_number = false;
        try { read_obj(invalid, "bad-face.obj", mat); }
        catch (const std::runtime_error& e) {
            has_line_number = std::string(e.what()).find("bad-face.obj:4: ") == 0;
        }
        assert(has_line_number);
    }
    bool rejected = false;
    try { load_obj("tests/no-such-mesh.obj", mat); }
    catch (const std::runtime_error&) { rejected = true; }
    assert(rejected);
    std::istringstream valid("v 0 0 0\nv 1 0 0\nv 0 1 0\nf 1 2 3\n");
    rejected = false;
    try { read_obj(valid, "valid", nullptr); }
    catch (const std::invalid_argument&) { rejected = true; }
    assert(rejected);
}
