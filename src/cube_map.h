#ifndef CUBE_MAP_H
#define CUBE_MAP_H

#include "color.h"
#include "rtw_stb_image.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <stdexcept>
#include <string>

class cube_map {
  public:
    // Faces are +X, -X, +Y, -Y, +Z, -Z.
    explicit cube_map(const std::array<std::string, 6>& files)
        : faces{rtw_image(files[0]), rtw_image(files[1]), rtw_image(files[2]),
                rtw_image(files[3]), rtw_image(files[4]), rtw_image(files[5])} {
        const auto size = faces[0].width();
        for (const auto& face : faces) {
            if (face.width() != size || face.height() != size) {
                throw std::invalid_argument("Cube map images must be square and the same size");
            }
        }
    }

    color value(const vec3& direction) const {
        const auto x = direction.x(), y = direction.y(), z = direction.z();
        if (!std::isfinite(x) || !std::isfinite(y) || !std::isfinite(z)) {
            throw std::invalid_argument("Cube map direction must be finite and nonzero");
        }
        const auto ax = std::fabs(x), ay = std::fabs(y), az = std::fabs(z);
        const auto largest = std::max({ax, ay, az});
        if (largest == 0) {
            throw std::invalid_argument("Cube map direction must be finite and nonzero");
        }

        int face;
        double u, v;
        if (ax >= ay && ax >= az) {
            face = x > 0 ? 0 : 1;
            u = x > 0 ? -z : z;
            v = y;
        } else if (ay >= az) {
            face = y > 0 ? 2 : 3;
            u = x;
            v = y > 0 ? -z : z;
        } else {
            face = z > 0 ? 4 : 5;
            u = z > 0 ? x : -x;
            v = y;
        }

        const auto size = faces[face].width();
        const auto pixel_x = std::min(int((0.5 * (u / largest) + 0.5) * size), size - 1);
        const auto pixel_y = std::min(int((0.5 - 0.5 * (v / largest)) * size), size - 1);
        const auto pixel = faces[face].pixel_data(pixel_x, pixel_y);
        return color(pixel[0], pixel[1], pixel[2]);
    }

  private:
    std::array<rtw_image, 6> faces;
};

#endif
