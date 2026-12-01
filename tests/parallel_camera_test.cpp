#include "../src/camera.h"
#include "../src/constant_medium.h"
#include "../src/hittable_list.h"
#include "../src/quad.h"
#include "../src/sphere.h"

#include <atomic>
#include <cassert>
#include <chrono>
#include <condition_variable>
#include <limits>
#include <mutex>
#include <set>
#include <sstream>
#include <string>
#include <thread>

class row_world : public hittable {
  public:
    mutable std::atomic<int> calls{0};
    mutable std::mutex mutex;
    mutable std::condition_variable ready;
    mutable std::set<std::thread::id> thread_ids;

    bool hit(const ray& r, interval, hit_record& record) const override {
        ++calls;
        {
            std::unique_lock<std::mutex> lock(mutex);
            thread_ids.insert(std::this_thread::get_id());
            ready.notify_all();
            ready.wait_for(lock, std::chrono::seconds(3), [this] { return thread_ids.size() >= 2; });
        }
        const auto y = r.direction().y();
        const auto value = y > 5 ? 0.04 : y > 0 ? 0.16 : y > -5 ? 0.36 : 0.64;
        record.mat = std::make_shared<diffuse_light>(color(value, value, value));
        return true;
    }
};

class failing_world : public hittable {
  public:
    bool hit(const ray&, interval, hit_record&) const override {
        throw std::runtime_error("Worker intersection failed");
    }
};

class nan_world : public hittable {
  public:
    bool hit(const ray&, interval, hit_record& record) const override {
        record.mat = std::make_shared<diffuse_light>(
            color(std::numeric_limits<double>::quiet_NaN(), 0.25, 0.25));
        return true;
    }
};

int main() {
    camera cam;
    cam.image_width = 4;
    cam.aspect_ratio = 1;
    cam.samples_per_pixel = 10;
    cam.max_depth = 1;
    cam.thread_count = 2;
    row_world world;

    for (const bool stratified : {false, true}) {
        cam.stratified_sampling = stratified;
        world.calls = 0;
        std::ostringstream image, progress;
        cam.render(world, image, progress);
        assert(world.calls == 4 * 4 * (stratified ? 9 : 10));
        assert(world.thread_ids.size() >= 2);
        std::ostringstream expected;
        expected << "P3\n4 4\n255\n";
        for (const double value : {0.04, 0.16, 0.36, 0.64}) {
            for (int i = 0; i < 4; ++i) write_color(expected, color(value, value, value));
        }
        assert(image.str() == expected.str());
        assert(progress.str().find("Scanlines remaining: 0") != std::string::npos);
        assert(progress.str().find("Done.") != std::string::npos);
    }

    failing_world failure;
    std::ostringstream image, progress;
    bool rejected = false;
    try { cam.render(failure, image, progress); }
    catch (const std::runtime_error& e) { rejected = std::string(e.what()) == "Worker intersection failed"; }
    assert(rejected);
    assert(progress.str().find("Done.") == std::string::npos);

    nan_world nan;
    std::ostringstream nan_image, warnings;
    cam.render(nan, nan_image, warnings);
    assert(warnings.str().find("Warning: NaN color replaced with zero.") != std::string::npos);
    assert(nan_image.str().find("0 128 128\n") != std::string::npos);

    auto diffuse = std::make_shared<lambertian>(color(0.7, 0.7, 0.7));
    auto light = std::make_shared<quad>(point3(-1, 2, -3), vec3(2, 0, 0), vec3(0, 0, 2),
                                        std::make_shared<diffuse_light>(color(4, 4, 4)));
    auto boundary = std::make_shared<sphere>(point3(0, 0, -2), 0.7,
                                              std::make_shared<dielectric>(1.5));
    hittable_list scene;
    scene.add(boundary);
    scene.add(std::make_shared<constant_medium>(boundary, 0.5, color(0.8, 0.8, 0.8)));
    scene.add(std::make_shared<sphere>(point3(0, -100.7, -2), 100, diffuse));
    scene.add(light);
    camera mixture;
    mixture.image_width = 16;
    mixture.samples_per_pixel = 16;
    mixture.max_depth = 5;
    mixture.thread_count = 3;
    mixture.mixture_sampling = true;
    mixture.stratified_sampling = true;
    std::ostringstream mixture_image, mixture_progress;
    mixture.render(scene, *light, mixture_image, mixture_progress);
    std::istringstream input(mixture_image.str());
    std::string format;
    int width, height, maximum, component;
    assert(input >> format >> width >> height >> maximum);
    assert(format == "P3" && width == 16 && height == 16 && maximum == 255);
    for (int i = 0; i < width * height * 3; ++i) {
        assert(input >> component);
        assert(component >= 0 && component <= 255);
    }
    assert(!(input >> component));

    cam.thread_count = 0;
    rejected = false;
    try { cam.render(world, image, progress); }
    catch (const std::invalid_argument&) { rejected = true; }
    assert(rejected);
    cam.thread_count = -1;
    rejected = false;
    try { cam.render(world, image, progress); }
    catch (const std::invalid_argument&) { rejected = true; }
    assert(rejected);
}
