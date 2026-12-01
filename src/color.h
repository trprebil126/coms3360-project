#ifndef COLOR_H
#define COLOR_H

#include "interval.h"
#include "vec3.h"

#include <cmath>
#include <iostream>
#include <stdexcept>

using color = vec3;

inline double linear_to_gamma(double linear_component) {
    if (!std::isfinite(linear_component)) {
        throw std::invalid_argument("Color must be finite");
    }
    return linear_component > 0 ? std::sqrt(linear_component) : 0;
}

inline void write_color(std::ostream& out, const color& pixel_color,
                        std::ostream& warnings = std::clog) {
    auto r = pixel_color.x();
    auto g = pixel_color.y();
    auto b = pixel_color.z();
    if (std::isnan(r) || std::isnan(g) || std::isnan(b)) {
        warnings << "\nWarning: NaN color replaced with zero.\n";
        if (std::isnan(r)) r = 0;
        if (std::isnan(g)) g = 0;
        if (std::isnan(b)) b = 0;
    }

    r = linear_to_gamma(r);
    g = linear_to_gamma(g);
    b = linear_to_gamma(b);

    const interval intensity(0.0, 0.999);
    int rbyte = int(256 * intensity.clamp(r));
    int gbyte = int(256 * intensity.clamp(g));
    int bbyte = int(256 * intensity.clamp(b));

    // Write out the pixel color components.
    out << rbyte << ' ' << gbyte << ' ' << bbyte << '\n';
}

#endif