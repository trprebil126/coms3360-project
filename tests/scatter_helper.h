#ifndef SCATTER_HELPER_H
#define SCATTER_HELPER_H

#include "../src/material.h"

#include <cassert>

inline bool sample_scatter(const material& mat, const ray& incoming, const hit_record& hit,
                           color& attenuation, ray& scattered) {
    scatter_record srec;
    const auto scattered_ok = mat.scatter(incoming, hit, srec);
    if (!scattered_ok && !srec.skip_pdf) return false;
    attenuation = srec.attenuation;
    if (srec.skip_pdf) {
        assert(!srec.pdf_ptr);
        scattered = srec.skip_pdf_ray;
    } else {
        assert(srec.pdf_ptr);
        scattered = ray(hit.point, srec.pdf_ptr->generate(), incoming.time());
    }
    return scattered_ok;
}

#endif
