/**
 * @file framebuffer.h
 * @author Connor Walstrom (walst110@umn.edu)
 * @brief An implemetation of a framebuffer that stores generic vectors
 * @version 0.1
 * @date 2026-09-26
 *
 * @copyright Copyright (c) 2026
 *
 */

#ifndef CS4212_GRAPHICS_FRAMEBUFFER__110961598615200__
#define CS4212_GRAPHICS_FRAMEBUFFER__110961598615200__

#include "cwrender/Helpers.hpp"
#include "cwrender/BaseTypes/VecX.hpp"

#include <concepts>
#include <algorithm>
#include <cstddef>
#include <vector>

namespace cwrender {

template<Floating T, std::size_t X>
class Framebuffer {
    private:
    std::size_t width_, height_;
    std::vector<VecX<T, X>> mem_; // owns the pixels, so moves are safe (a raw pointer was freed twice after a move)

    public:
    #pragma region Construtors
    Framebuffer(const std::size_t w, const std::size_t h): width_(w), height_(h), mem_(w * h) {}

    Framebuffer() = delete;

    // Making sure a copy can't be silently made
    Framebuffer& operator=(const Framebuffer&) = delete;
    Framebuffer(const Framebuffer&) = delete;
    Framebuffer(Framebuffer&&) = default;
    #pragma endregion


    #pragma region Operators
    // Accessing a particular pixel is done via `framebuffer(x, y)`
    [[nodiscard]] VecX<T, X>& operator()(std::size_t x, std::size_t y) {return mem_[y * width_ + x];}
    [[nodiscard]] const VecX<T, X>& operator()(std::size_t x, std::size_t y) const {
        return mem_[y * width_ + x];
    }

    // Making sure a copy can't be silently made
    Framebuffer& operator=(Framebuffer&&) = default;
    #pragma endregion


    #pragma region Misc
    [[nodiscard]] Framebuffer clone() const {
        Framebuffer copy = Framebuffer<T,X>(width_, height_);
        copy.mem_ = mem_;
        return copy;
    }

    [[nodiscard]] constexpr std::size_t width() const {return width_;}
    [[nodiscard]] constexpr std::size_t height() const {return height_;}
    [[nodiscard]] constexpr std::size_t size() const {return width_ * height_;}

    template<typename... Args>
    requires (sizeof...(Args) >= 1) && (std::same_as<Args, VecX<T, X>> && ...)
    void clear_to(const Args&... colors) {
        const std::size_t argnum = sizeof...(Args);
        const VecX<T, X> carr[argnum] = {colors...};

        if(argnum == 1) {
            for(std::size_t i = 0; i < size(); i++) {
                mem_[i] = carr[0];
            }
            return;
        }

        VecX<T, X> curpix;
        double stop, diff;
        const std::size_t memsize = size();
        const double spacing = memsize / double(argnum - 1);

        for(std::size_t i = 0; i < memsize; i++) {
            curpix = VecX<T, X>{};
            for(std::size_t ci = 0; ci < argnum; ci++) {
                stop = spacing * ci;
                diff = std::abs(stop - i) / spacing;
                curpix += (diff <= 1.0) * (1.0 - diff) * carr[ci];
            }

            mem_[i] = curpix;
        }

        return;
    }

    void clear() {
        std::fill(mem_.begin(), mem_.end(), VecX<T, X>{});
        return;
    }

    #pragma endregion
};

}
#endif