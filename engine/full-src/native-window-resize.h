#pragma once

#include <chrono>
#include <cstdint>
#include <string>

namespace hp1native {

enum class NativeWindowSurface { Ready, Waiting, Unavailable, Fatal };

class NativeWindowResize {
public:
    using Clock = std::chrono::steady_clock;

    template<class Renderer>
    NativeWindowSurface prepare(Renderer& renderer, std::uint32_t width, std::uint32_t height,
                                Clock::time_point now, std::string& error) {
        error.clear();
        if (!width || !height) {
            pending_ = false;
            return renderer.resize(0, 0, error) ? NativeWindowSurface::Unavailable
                                                : NativeWindowSurface::Fatal;
        }
        const bool same_request = pending_ && width == width_ && height == height_;
        if (same_request && now < next_attempt_) return NativeWindowSurface::Waiting;

        if (renderer.resize(width, height, error)) {
            pending_ = false;
            return NativeWindowSurface::Ready;
        }
        if (!renderer.device_healthy()) return NativeWindowSurface::Fatal;

        pending_ = true;
        width_ = width;
        height_ = height;
        next_attempt_ = now + std::chrono::milliseconds(100);
        if (same_request) error.clear(); // Log the first failure for this extent.
        return NativeWindowSurface::Waiting;
    }

private:
    bool pending_ = false;
    std::uint32_t width_ = 0;
    std::uint32_t height_ = 0;
    Clock::time_point next_attempt_{};
};

} // namespace hp1native
