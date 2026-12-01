#ifndef INTERVAL_H
#define INTERVAL_H

#include "rtweekend.h"

class interval {
  public:
    double min;
    double max;

    interval() : min(infinity), max(-infinity) {}
    interval(double minimum, double maximum) : min(minimum), max(maximum) {}

    double size() const {
        return max - min;
    }

    bool contains(double value) const {
        return min <= value && value <= max;
    }

    bool surrounds(double value) const {
        return min < value && value < max;
    }

    double clamp(double value) const {
        if (value < min) return min;
        if (value > max) return max;
        return value;
    }

    static const interval empty;
    static const interval universe;
};

inline const interval interval::empty;
inline const interval interval::universe(-infinity, infinity);

#endif
