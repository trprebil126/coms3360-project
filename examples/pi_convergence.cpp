#include "../src/rtweekend.h"

#include <cstdint>
#include <iomanip>
#include <iostream>
#include <limits>

int main() {
    std::cout << std::fixed << std::setprecision(12);

    std::uint64_t inside_circle = 0;
    std::uint64_t runs = 0;
    while (runs < std::numeric_limits<std::uint64_t>::max()) {
        runs++;
        auto x = random_double(-1, 1);
        auto y = random_double(-1, 1);
        if (x * x + y * y < 1)
            inside_circle++;

        if (runs % 100000 == 0)
            std::cout << "\rEstimate of Pi = " << (4.0 * inside_circle) / runs << std::flush;
    }

    std::cerr << "\nSample counter is full.\n";
    return 1;
}
