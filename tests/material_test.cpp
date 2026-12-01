#include "scatter_helper.h"
#include "../src/material.h"

#include <cassert>
#include <cmath>
#include <limits>
#include <stdexcept>

int main() {
    lambertian diffuse(color(0.2, 0.4, 0.6));
    hit_record record;
    record.point = point3(1, 2, 3);
    record.normal = vec3(0, 1, 0);
    ray scattered;
    color attenuation;
    for (int i = 0; i < 1000; ++i) {
        assert(sample_scatter(diffuse, ray(point3(0, 0, 0), vec3(0, -1, 0), 0.37),
                               record, attenuation, scattered));
        assert(scattered.time() == 0.37);
        assert(attenuation.x() == 0.2 && attenuation.y() == 0.4 && attenuation.z() == 0.6);
        assert(scattered.origin().x() == 1 && scattered.origin().y() == 2 &&
               scattered.origin().z() == 3);
        assert(scattered.direction().length_squared() > 0);
        assert(dot(scattered.direction(), record.normal) >= 0);
    }

    metal mirror(color(0.8, 0.6, 0.2));
    assert(sample_scatter(mirror, ray(point3(0, 0, 0), vec3(1, -2, 0), 0.37),
                          record, attenuation, scattered));
    assert(scattered.time() == 0.37);
    assert(std::abs(scattered.direction().x() - 1 / std::sqrt(5.0)) < 1e-12);
    assert(std::abs(scattered.direction().y() - 2 / std::sqrt(5.0)) < 1e-12);
    assert(scattered.direction().z() == 0);
    assert(scattered.origin().x() == 1 && scattered.origin().y() == 2 &&
           scattered.origin().z() == 3);
    assert(attenuation.x() == 0.8 && attenuation.y() == 0.6 && attenuation.z() == 0.2);
    assert(!sample_scatter(mirror, ray(point3(0, 0, 0), vec3(1, 1, 0)),
                           record, attenuation, scattered));

    metal fuzzy(color(0.8, 0.6, 0.2), 0.3);
    const vec3 reflected(0, 1, 0);
    for (int i = 0; i < 1000; ++i) {
        assert(sample_scatter(fuzzy, ray(point3(0, 0, 0), vec3(0, -5, 0)),
                             record, attenuation, scattered));
        assert(std::abs((scattered.direction() - reflected).length() - 0.3) < 1e-12);
    }

    metal capped(color(1, 1, 1), 2.0);
    for (int i = 0; i < 1000; ++i) {
        sample_scatter(capped, ray(point3(0, 0, 0), vec3(0, -1, 0)),
                       record, attenuation, scattered);
        assert(std::abs((scattered.direction() - reflected).length() - 1.0) < 1e-12);
    }

    for (double invalid : {-0.1, std::numeric_limits<double>::infinity(),
                           std::numeric_limits<double>::quiet_NaN()}) {
        bool rejected = false;
        try {
            metal invalid_metal(color(1, 1, 1), invalid);
        } catch (const std::invalid_argument&) {
            rejected = true;
        }
        assert(rejected);
    }

    const auto incident = vec3(0.5, -std::sqrt(0.75), 0);
    const auto bent = refract(incident, vec3(0, 1, 0), 1.0 / 1.5);
    assert(std::abs(bent.x() - 1.0 / 3.0) < 1e-12);
    assert(std::abs(bent.length() - 1.0) < 1e-12);
    assert(bent.y() < 0);

    dielectric glass(1.5);
    record.front_face = true;
    int reflected_count = 0;
    int refracted_count = 0;
    const auto reflected_incident = reflect(incident, record.normal);
    for (int i = 0; i < 10000; ++i) {
        assert(sample_scatter(glass, ray(point3(0, 0, 0), incident, 0.37), record, attenuation, scattered));
        assert(scattered.time() == 0.37);
        if (scattered.direction().y() > 0) {
            ++reflected_count;
            assert((scattered.direction() - reflected_incident).length() < 1e-12);
        } else {
            ++refracted_count;
            assert((scattered.direction() - bent).length() < 1e-12);
        }
        assert(attenuation.x() == 1 && attenuation.y() == 1 && attenuation.z() == 1);
        assert(scattered.origin().x() == 1 && scattered.origin().y() == 2 &&
               scattered.origin().z() == 3);
    }
    assert(reflected_count > 300 && reflected_count < 500);
    assert(reflected_count + refracted_count == 10000);

    record.front_face = true;
    const vec3 grazing(std::sqrt(1.0 - 0.1 * 0.1), -0.1, 0);
    int grazing_reflections = 0;
    for (int i = 0; i < 10000; ++i) {
        assert(sample_scatter(glass, ray(point3(0, 0, 0), grazing), record, attenuation, scattered));
        if (scattered.direction().y() > 0) ++grazing_reflections;
    }
    assert(grazing_reflections > 5800 && grazing_reflections < 6300);

    record.front_face = false;
    const vec3 inside_direction(0.9, -std::sqrt(0.19), 0);
    assert(sample_scatter(glass, ray(point3(0, 0, 0), inside_direction),
                         record, attenuation, scattered));
    const auto expected_reflection = reflect(inside_direction, record.normal);
    assert((scattered.direction() - expected_reflection).length() < 1e-12);

    for (double invalid : {0.0, -1.0, std::numeric_limits<double>::infinity(),
                           std::numeric_limits<double>::quiet_NaN()}) {
        bool rejected = false;
        try {
            dielectric invalid_glass(invalid);
        } catch (const std::invalid_argument&) {
            rejected = true;
        }
        assert(rejected);
    }
}
