#include "scatter_helper.h"
#include "../src/material.h"

#include <cassert>
#include <cmath>
#include <limits>
#include <stdexcept>

int main() {
    for (const vec3 normal : {vec3(1, 0, 0), vec3(0, 1, 0), vec3(0, 0, -3),
                              vec3(1, 2, 3), vec3(0.95, 0.1, 0.2)}) {
        const onb basis(normal);
        assert(std::abs(basis.u().length() - 1) < 1e-12);
        assert(std::abs(basis.v().length() - 1) < 1e-12);
        assert(std::abs(basis.w().length() - 1) < 1e-12);
        assert(std::abs(dot(basis.u(), basis.v())) < 1e-12);
        assert(std::abs(dot(basis.u(), basis.w())) < 1e-12);
        assert(std::abs(dot(basis.v(), basis.w())) < 1e-12);
        assert((basis.w() - unit_vector(normal)).length() < 1e-12);
        assert((basis.transform(vec3(0, 0, 1)) - basis.w()).length() < 1e-12);
        assert((basis.transform(vec3(2, 3, 4))
                - (2 * basis.u() + 3 * basis.v() + 4 * basis.w())).length() < 1e-12);
    }

    for (const vec3 normal : {vec3(0, 0, 0), vec3(infinity, 0, 0),
                              vec3(std::numeric_limits<double>::quiet_NaN(), 0, 0)}) {
        bool rejected = false;
        try { onb invalid(normal); }
        catch (const std::invalid_argument&) { rejected = true; }
        assert(rejected);
    }

    double local_z_sum = 0;
    double cosine_sum = 0;
    double x_sum = 0;
    double y_sum = 0;
    lambertian diffuse(color(0.25, 0.5, 0.75));
    hit_record rec;
    rec.point = point3(1, 2, 3);
    rec.normal = unit_vector(vec3(1, 2, 3));
    const ray incoming(point3(0, 0, 0), vec3(0, -1, 0), 0.37);
    color attenuation;
    ray scattered;
    for (int i = 0; i < 50000; ++i) {
        const auto local = random_cosine_direction();
        assert(std::abs(local.length() - 1) < 1e-12 && local.z() >= 0);
        x_sum += local.x();
        y_sum += local.y();
        local_z_sum += local.z();

        assert(sample_scatter(diffuse, incoming, rec, attenuation, scattered));
        assert(std::abs(scattered.direction().length() - 1) < 1e-12);
        assert(scattered.time() == incoming.time());
        assert((scattered.origin() - rec.point).length_squared() == 0);
        assert((attenuation - color(0.25, 0.5, 0.75)).length_squared() == 0);
        const auto cosine = dot(rec.normal, scattered.direction());
        assert(cosine >= -1e-12);
        assert(std::abs(cosine_pdf(rec.normal).value(scattered.direction()) - cosine / pi) < 1e-12);
        cosine_sum += cosine;
    }
    assert(std::abs(x_sum / 50000) < 0.02);
    assert(std::abs(y_sum / 50000) < 0.02);
    assert(std::abs(local_z_sum / 50000 - 2.0 / 3.0) < 0.01);
    assert(std::abs(cosine_sum / 50000 - 2.0 / 3.0) < 0.01);
}
