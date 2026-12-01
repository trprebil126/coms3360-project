#include "../src/interval.h"
#include "../src/vec3.h"

#include <cassert>
#include <cmath>

int main() {
    const interval range(1, 3);
    assert(range.size() == 2);
    assert(range.contains(1) && range.contains(3));
    assert(!range.contains(0) && !range.contains(4));
    assert(range.clamp(0) == 1 && range.clamp(2) == 2 && range.clamp(4) == 3);
    assert(range.surrounds(2));
    assert(!range.surrounds(1) && !range.surrounds(3));
    assert(!interval().contains(0));
    assert(!interval::empty.contains(0));
    assert(interval::universe.contains(0));
    assert(interval::universe.surrounds(0));

    for (int i = 0; i < 1000; ++i) {
        const auto direction = random_unit_vector();
        assert(std::isfinite(direction.x()) && std::isfinite(direction.y()) &&
               std::isfinite(direction.z()));
        assert(std::abs(direction.length() - 1.0) < 1e-12);

        const auto hemisphere_direction = random_on_hemisphere(vec3(0, 1, 0));
        assert(dot(hemisphere_direction, vec3(0, 1, 0)) >= 0);
        assert(std::abs(hemisphere_direction.length() - 1.0) < 1e-12);

        const auto disk_point = random_in_unit_disk();
        assert(disk_point.z() == 0);
        assert(disk_point.length_squared() < 1);
    }
}
