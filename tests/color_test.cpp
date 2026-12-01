#include "../src/color.h"

#include <cassert>
#include <limits>
#include <sstream>
#include <stdexcept>

int main() {
    assert(linear_to_gamma(0.25) == 0.5);
    assert(linear_to_gamma(0) == 0);
    assert(linear_to_gamma(-1) == 0);

    std::ostringstream output;
    write_color(output, color(0.25, 1, 0));
    assert(output.str() == "128 255 0\n");

    std::ostringstream clamped;
    write_color(clamped, color(-1, 4, 0.0625));
    assert(clamped.str() == "0 255 64\n");

    const auto nan = std::numeric_limits<double>::quiet_NaN();
    for (const auto input : {color(nan, 0.25, 1), color(0.25, nan, 1),
                             color(0.25, 1, nan), color(nan, nan, nan)}) {
        std::ostringstream stream, warnings;
        write_color(stream, input, warnings);
        assert(!warnings.str().empty());
        if (std::isnan(input.x()) && std::isnan(input.y())) {
            assert(stream.str() == "0 0 0\n");
        } else if (std::isnan(input.x())) {
            assert(stream.str() == "0 128 255\n");
        } else if (std::isnan(input.y())) {
            assert(stream.str() == "128 0 255\n");
        } else {
            assert(stream.str() == "128 255 0\n");
        }
    }
    std::ostringstream quiet_output, quiet_warnings;
    write_color(quiet_output, color(0.25, 1, 0), quiet_warnings);
    assert(quiet_warnings.str().empty());
    bool gamma_rejected = false;
    try { linear_to_gamma(nan); }
    catch (const std::invalid_argument&) { gamma_rejected = true; }
    assert(gamma_rejected);

    for (double invalid : {std::numeric_limits<double>::infinity(),
                           -std::numeric_limits<double>::infinity()}) {
        bool rejected = false;
        try {
            std::ostringstream stream;
            write_color(stream, color(invalid, 0, 0));
        } catch (const std::invalid_argument&) {
            rejected = true;
        }
        assert(rejected);
    }
}
