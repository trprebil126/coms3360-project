#ifndef PARALLEL_RENDER_H
#define PARALLEL_RENDER_H

#include "color.h"

#include <algorithm>
#include <atomic>
#include <exception>
#include <mutex>
#include <ostream>
#include <stdexcept>
#include <thread>
#include <vector>

template <typename RenderPixel>
std::vector<color> render_rows_parallel(int image_width, int image_height, int thread_count,
                                        std::ostream& progress, RenderPixel render_pixel) {
    if (image_width <= 0 || image_height <= 0 || thread_count <= 0) {
        throw std::invalid_argument("Image dimensions and thread count must be positive");
    }
    const auto width = static_cast<std::size_t>(image_width);
    const auto height = static_cast<std::size_t>(image_height);
    if (width > std::vector<color>().max_size() / height) {
        throw std::length_error("Image is too large to buffer");
    }
    std::vector<color> pixels(width * height);
    std::atomic<std::size_t> next_row(0);
    std::atomic<bool> failed(false);
    std::mutex mutex;
    std::exception_ptr error;
    int completed = 0;
    std::vector<std::thread> workers;
    const auto count = std::min(thread_count, image_height);
    workers.reserve(count);
    auto render_rows = [&]() {
        try {
            while (!failed) {
                // grab the next row and put its pixels in the buffer
                const auto row = next_row.fetch_add(1);
                if (row >= height) break;
                for (int i = 0; i < image_width; ++i) {
                    pixels[row * width + static_cast<std::size_t>(i)] = render_pixel(i, static_cast<int>(row));
                }
                std::lock_guard<std::mutex> lock(mutex);
                ++completed;
                progress << "\rScanlines remaining: " << (image_height - completed) << ' ' << std::flush;
            }
        } catch (...) {
            failed = true;
            std::lock_guard<std::mutex> lock(mutex);
            if (!error) error = std::current_exception();
        }
    };
    try {
        for (int i = 0; i < count; ++i) workers.emplace_back(render_rows);
    } catch (...) {
        failed = true;
        for (auto& worker : workers) worker.join();
        throw;
    }
    for (auto& worker : workers) worker.join();
    //pass errors back
    if (error) std::rethrow_exception(error);
    return pixels;
}

#endif
