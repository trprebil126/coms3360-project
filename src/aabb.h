#ifndef AABB_H
#define AABB_H

#include "interval.h"
#include "ray.h"

#include <algorithm>

class aabb {
  public: interval x, y, z;

    aabb() = default;
    aabb(const interval& x, const interval& y, const interval& z) : x(x), y(y), z(z) {}
    aabb(const point3& a, const point3& b) : x(std::min(a.x(), b.x()), std::max(a.x(), b.x())),
          y(std::min(a.y(), b.y()), std::max(a.y(), b.y())), z(std::min(a.z(), b.z()), std::max(a.z(), b.z())) {}
    aabb(const aabb& a, const aabb& b) : x(std::min(a.x.min, b.x.min), std::max(a.x.max, b.x.max)),
          y(std::min(a.y.min, b.y.min), std::max(a.y.max, b.y.max)),
          z(std::min(a.z.min, b.z.min), std::max(a.z.max, b.z.max)) {
            
          }

    const interval& axis_interval(int index) const {
        return index == 0 ? x : (index == 1 ? y : z);
    }

    int longest_axis() const {
        if (x.size() > y.size()) return x.size() > z.size() ? 0 : 2;
        return y.size() > z.size() ? 1 : 2;
    }

    bool hit(const ray& r, interval ray_t) const {
        if (ray_t.max < ray_t.min) return false;
        for (int i = 0; i < 3; ++i) {
            const auto& slab = axis_interval(i);
            if (slab.min > slab.max) return false;
            const auto direction = r.direction()[i];
            const auto origin = r.origin()[i];
            if (direction == 0) {
                if (!slab.contains(origin)) return false;
                continue;
            }
            auto t0 = (slab.min - origin) / direction;
            auto t1 = (slab.max - origin) / direction;
            if (t0 > t1) std::swap(t0, t1);
            ray_t.min = std::max(ray_t.min, t0);
            ray_t.max = std::min(ray_t.max, t1);
            if (ray_t.max < ray_t.min) return false;
        }
        return true;
    }
};

#endif
