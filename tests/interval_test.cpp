#include "../src/interval.h"

#include <cassert>

int main() {
    const interval range(1, 3);
    assert(range.size() == 2);
    assert(range.contains(1) && range.contains(3));
    assert(!range.contains(0) && !range.contains(4));
    assert(range.surrounds(2));
    assert(!range.surrounds(1) && !range.surrounds(3));
    assert(!interval().contains(0));
    assert(!interval::empty.contains(0));
    assert(interval::universe.contains(0));
    assert(interval::universe.surrounds(0));
}
