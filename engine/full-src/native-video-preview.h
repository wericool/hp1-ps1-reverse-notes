#pragma once

#include <chrono>
#include <cstdint>
#include <optional>

namespace hp1native {

class NativeVideoPreview {
public:
    using Clock = std::chrono::steady_clock;
    enum class Mode { Confirm, Automatic };

    void begin(Mode mode, Clock::time_point now) noexcept {
        mode_ = mode;
        deadline_ = now + std::chrono::seconds(15);
        hide();
    }
    void finish() noexcept { mode_.reset(); }
    bool active() const noexcept { return mode_.has_value(); }
    bool expired(Clock::time_point now) const noexcept { return active() && now >= deadline_; }

    void hide() noexcept { displayed_width_ = displayed_height_ = 0; }
    bool observe_present(bool displayed, std::uint32_t width, std::uint32_t height) noexcept {
        if (!active()) return false;
        if (!displayed) {
            hide();
            return false;
        }
        displayed_width_ = width;
        displayed_height_ = height;
        return mode_ == Mode::Automatic;
    }
    bool can_confirm(std::uint32_t width, std::uint32_t height) const noexcept {
        return mode_ == Mode::Confirm && width && height &&
               width == displayed_width_ && height == displayed_height_;
    }

private:
    std::optional<Mode> mode_;
    Clock::time_point deadline_{};
    std::uint32_t displayed_width_ = 0;
    std::uint32_t displayed_height_ = 0;
};

} // namespace hp1native
