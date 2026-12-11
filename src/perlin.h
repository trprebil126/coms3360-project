#ifndef PERLIN_H
#define PERLIN_H

#include "vec3.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <stdexcept>

class perlin {
  public: perlin() {
        for (auto& gradient : gradients) gradient = random_unit_vector();
        shuffle(perm_x);
        shuffle(perm_y);
        shuffle(perm_z);
    }

    double noise(const point3& point) const {
        double fraction[3];
        int lattice[3];
        for (int axis = 0; axis < 3; ++axis) {
            if (!std::isfinite(point[axis])) {
                throw std::invalid_argument("Noise coordinates must be finite");
            }
            const auto floor = std::floor(point[axis]);
            fraction[axis] = point[axis] - floor;
            auto wrapped = std::fmod(floor, 256.0);
            if (wrapped < 0) wrapped += 256;
            lattice[axis] = static_cast<int>(wrapped);
        }

        //smooth out grid edges
        const auto smooth = [](double t) { return t * t * (3 - 2 * t); };
        const double u = fraction[0], v = fraction[1], w = fraction[2];
        const double su = smooth(u), sv = smooth(v), sw = smooth(w);
        double result = 0;
        for (int i = 0; i < 2; ++i) {
            for (int j = 0; j < 2; ++j) {
                for (int k = 0; k < 2; ++k) {
                    const auto index = perm_x[(lattice[0] + i) % 256]
                                     ^ perm_y[(lattice[1] + j) % 256]
                                     ^ perm_z[(lattice[2] + k) % 256];
                    const vec3 offset(u - i, v - j, w - k);
                    result += (i ? su : 1 - su) * (j ? sv : 1 - sv)
                            * (k ? sw : 1 - sw) * dot(gradients[index], offset);
                }
            }
        }
        return result;
    }

    double turb(const point3& point, int depth = 7) const {
        if (depth < 0) throw std::invalid_argument("Noise depth can't be negative");
        // layer noise for more detail
        double result = 0;
        double weight = 1;
        auto sample = point;
        for (int i = 0; i < depth; ++i) {
            result += weight * noise(sample);
            weight *= 0.5;
            if (i + 1 < depth) sample *= 2;
        }
        return std::fabs(result);
    }

  private: static void shuffle(std::array<int, 256>& permutation) {
        for (int i = 0; i < 256; ++i) permutation[i] = i;
        for (int i = 255; i > 0; --i) {
            const auto target = static_cast<int>(random_double() * (i + 1));
            std::swap(permutation[i], permutation[target]);
        }
    }

    std::array<vec3, 256> gradients;
    std::array<int, 256> perm_x, perm_y, perm_z;
};

#endif
