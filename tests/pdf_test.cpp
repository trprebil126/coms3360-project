#include "../src/pdf.h"
#include "../src/hittable_list.h"

#include <cassert>
#include <cmath>
#include <limits>
#include <memory>
#include <stdexcept>

class fixed_pdf : public pdf {
  public:
    fixed_pdf(const vec3& direction, double density) : direction(direction), density(density) {}
    double value(const vec3&) const override { return density; }
    vec3 generate() const override { return direction; }
  private:
    vec3 direction;
    double density;
};

class fixed_target : public hittable {
  public:
    fixed_target(const vec3& direction, double density) : direction(direction), density(density) {}
    bool hit(const ray&, interval, hit_record&) const override { return false; }
    double pdf_value(const point3& origin, const vec3& query) const override {
        assert(origin.x() == 4 && query.y() == 2);
        return density;
    }
    vec3 random(const point3& origin) const override {
        assert(origin.x() == 4);
        return direction;
    }
  private:
    vec3 direction;
    double density;
};

int main() {
    sphere_pdf sphere;
    cosine_pdf cosine(vec3(1, 2, 3));
    const auto normal = unit_vector(vec3(1, 2, 3));
    assert(std::abs(sphere.value(normal) - 1 / (4 * pi)) < 1e-12);
    assert(std::abs(cosine.value(2 * normal) - 1 / pi) < 1e-12);
    assert(cosine.value(-normal) == 0);
    assert(cosine.value(vec3(2, -1, 0)) == 0);
    for (const auto direction : {vec3(0, 0, 0), vec3(infinity, 0, 0),
                                  vec3(std::numeric_limits<double>::quiet_NaN(), 0, 0)}) {
        bool rejected = false;
        try { cosine.value(direction); }
        catch (const std::invalid_argument&) { rejected = true; }
        assert(rejected);

        hittable_list targets;
        const point3 origin(4, 0, 0);
        rejected = false;
        try { targets.pdf_value(origin, vec3(0, 2, 0)); }
        catch (const std::logic_error&) { rejected = true; }
        assert(rejected);
        rejected = false;
        try { targets.random(origin); }
        catch (const std::logic_error&) { rejected = true; }
        assert(rejected);
        targets.add(std::make_shared<fixed_target>(vec3(1, 0, 0), 0.3));
        assert(std::abs(targets.pdf_value(origin, vec3(0, 2, 0)) - 0.3) < 1e-12);
        assert(targets.random(origin).x() == 1);
        targets.add(std::make_shared<fixed_target>(vec3(0, 1, 0), 0.6));
        targets.add(std::make_shared<fixed_target>(vec3(0, 0, 1), 0.9));
        hittable_pdf target_pdf(targets, origin);
        assert(std::abs(target_pdf.value(vec3(0, 2, 0)) - 0.6) < 1e-12);
        int counts[3] = {0, 0, 0};
        for (int i = 0; i < 60000; ++i) {
            const auto d = target_pdf.generate();
            assert(d.x() + d.y() + d.z() == 1);
            if (d.x() == 1) ++counts[0];
            else if (d.y() == 1) ++counts[1];
            else ++counts[2];
        }
        for (int count : counts) assert(count > 19000 && count < 21000);
    }

    vec3 sphere_sum;
    double cosine_sum = 0;
    for (int i = 0; i < 50000; ++i) {
        const auto a = sphere.generate();
        const auto b = cosine.generate();
        assert(std::abs(a.length() - 1) < 1e-12);
        assert(std::abs(b.length() - 1) < 1e-12);
        sphere_sum += a;
        const auto c = dot(b, normal);
        assert(c >= -1e-12);
        assert(std::abs(cosine.value(b) - c / pi) < 1e-12);
        cosine_sum += c;
    }
    assert((sphere_sum / 50000).length() < 0.02);
    assert(std::abs(cosine_sum / 50000 - 2.0 / 3.0) < 0.01);

    auto first = std::make_shared<fixed_pdf>(vec3(1, 0, 0), 0.2);
    auto second = std::make_shared<fixed_pdf>(vec3(0, 1, 0), 0.8);
    mixture_pdf mixture(first, second);
    assert(std::abs(mixture.value(normal) - 0.5) < 1e-12);
    int first_count = 0;
    for (int i = 0; i < 50000; ++i) {
        const auto direction = mixture.generate();
        assert(direction.x() + direction.y() == 1 && direction.z() == 0);
        first_count += int(direction.x());
    }
    assert(first_count > 24000 && first_count < 26000);
    bool rejected = false;
    try { mixture_pdf invalid(first, nullptr); }
    catch (const std::invalid_argument&) { rejected = true; }
    assert(rejected);
}
