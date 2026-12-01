#ifndef RTW_STB_IMAGE_H
#define RTW_STB_IMAGE_H

#define STBI_FAILURE_USERMSG
#include "external/stb_image.h"

#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

class rtw_image {
  public:
    explicit rtw_image(const std::string& filename) : image_width(0), image_height(0) {
        int channels = 0;
        std::unique_ptr<float, decltype(&stbi_image_free)> data(
            stbi_loadf(filename.c_str(), &image_width, &image_height, &channels, 3),
            &stbi_image_free);
        if (!data) {
            const char* reason = stbi_failure_reason();
            throw std::runtime_error("Can't load image '" + filename + "': " +
                                     (reason ? reason : "unknown error"));
        }
        const auto count = static_cast<std::size_t>(image_width) *
                           static_cast<std::size_t>(image_height) * 3;
        pixels.assign(data.get(), data.get() + count);
    }

    int width() const { return image_width; }
    int height() const { return image_height; }
    const float* pixel_data(int x, int y) const {
        return &pixels[(static_cast<std::size_t>(y) * image_width + x) * 3];
    }

  private:
    int image_width;
    int image_height;
    std::vector<float> pixels;
};

#endif
