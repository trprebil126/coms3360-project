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

    for (double invalid : {std::numeric_limits<double>::quiet_NaN(),
                           std::numeric_limits<double>::infinity(),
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
