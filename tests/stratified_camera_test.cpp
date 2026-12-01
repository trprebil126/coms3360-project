#include "../src/camera.h"

#include <cassert>
#include <cmath>
#include <sstream>
#include <vector>

class recording_world : public hittable {
  public:
    mutable std::vector<ray> rays;

    bool hit(const ray& r, interval, hit_record&) const override {
        rays.push_back(r);
        return false;
    }
};

int main() {
    camera cam;
    cam.image_width = 1;
    cam.aspect_ratio = 1;
    cam.vfov = 90;
    cam.focus_dist = 1;
    cam.samples_per_pixel = 10;
    cam.max_depth = 1;
    cam.background = color(0.25, 0.25, 0.25);
    recording_world world;
    std::ostringstream out, progress;

    cam.render(world, out, progress);
    assert(world.rays.size() == 10);
    assert(out.str() == "P3\n1 1\n255\n128 128 128\n");

    world.rays.clear();
    out.str("");
    out.clear();
    cam.stratified_sampling = true;
    cam.render(world, out, progress);
    assert(world.rays.size() == 9);
    assert(out.str() == "P3\n1 1\n255\n128 128 128\n");
    bool visited[3][3] = {};
    for (const auto& r : world.rays) {
        const auto x = (r.direction().x() + 1) / 2;
        const auto y = (1 - r.direction().y()) / 2;
        assert(x >= 0 && x < 1 && y >= 0 && y < 1);
        const auto i = int(3 * x);
        const auto j = int(3 * y);
        assert(!visited[j][i]);
        visited[j][i] = true;
        assert(r.time() >= 0 && r.time() < 1);
    }
    for (const auto& row : visited) {
        for (bool cell : row) assert(cell);
    }

    world.rays.clear();
    cam.samples_per_pixel = 64;
    cam.render(world, out, progress);
    assert(world.rays.size() == 64);

    world.rays.clear();
    cam.samples_per_pixel = 1;
    cam.render(world, out, progress);
    assert(world.rays.size() == 1);
}
