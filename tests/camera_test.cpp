#include "../src/camera.h"
#include "../src/hittable_list.h"

#include <cassert>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>

int main() {
    hittable_list world;
    camera cam;
    cam.image_width = 2;
    cam.aspect_ratio = 1.0;
    std::ostringstream image;
    std::ostringstream progress;
    cam.render(world, image, progress);

    std::istringstream input(image.str());
    std::string format;
    int width, height, maximum;
    input >> format >> width >> height >> maximum;
    assert(format == "P3" && width == 2 && height == 2 && maximum == 255);

    int red[4], green[4], blue[4];
    for (int i = 0; i < 4; ++i) {
        assert(input >> red[i] >> green[i] >> blue[i]);
        assert(blue[i] == 255);
    }
    assert(red[0] == red[1] && green[0] == green[1]);
    assert(red[2] == red[3] && green[2] == green[3]);
    assert(red[0] < red[2] && green[0] < green[2]);
    assert(progress.str().find("Done.") != std::string::npos);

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
}
