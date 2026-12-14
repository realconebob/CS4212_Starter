/**
 * @file Bend.hpp
 * @author Connor Walstrom (walst110@umn.edu)
 * @brief The ways a ray can bend away from a straight line
 * @version 0.1
 * @date 2026-12-13
 *
 * @copyright Copyright (c) 2026
 *
 */

#ifndef CS4212_GRAPHICS__BEND__2612130412__
#define CS4212_GRAPHICS__BEND__2612130412__

#include "cwrender/Helpers.hpp"
#include "cwrender/BaseTypes/VecX.hpp"

#include <cmath>
#include <cstddef>
#include <variant>

namespace cwrender {

/// @brief No bend. P(t) = o + t*d
template<Floating T, std::size_t X>
struct Straight {
    VecX<T, X> offset(const VecX<T, X>&, T) const {return VecX<T, X>{};}
};

/**
 * @brief A projectile-style parabola. P(t) = o + t*d + t^2 * accel
 *
 * @note accel is a constant, world-space vector (think gravity), so the curve is well defined in any dimension and
 * every ray bends the same way no matter which direction it was fired in
 */
template<Floating T, std::size_t X>
struct Parabolic {
    VecX<T, X> accel{};

    VecX<T, X> offset(const VecX<T, X>&, T t) const {return (t * t) * accel;}
};

/**
 * @brief A sine wave around the straight line. P(t) = o + t*d + amp * (sin(omega*t + phase) - sin(phase)) * n
 *
 * @note n is `axis` with its component along d removed, so the ray always wiggles sideways relative to its own
 * direction. Subtracting sin(phase) keeps P(0) == o for any phase. If axis is parallel to d there is no sideways
 * direction and the ray stays straight
 */
template<Floating T, std::size_t X>
struct Sine {
    VecX<T, X> axis{};
    T amp{1}, omega{1}, phase{0};

    /// @brief Build from an ordinary frequency (cycles per unit t) instead of an angular one
    static Sine from_hz(const VecX<T, X>& axis, T amp, T hz, T phase = 0) {
        return Sine{axis, amp, T(angfreq_from_ordinary(hz)), phase};
    }

    VecX<T, X> offset(const VecX<T, X>& d, T t) const {
        const VecX<T, X> du = unit(d);
        const VecX<T, X> n = axis - dot(axis, du) * du;
        return (amp * (std::sin(omega * t + phase) - std::sin(phase))) * n;
    }
};


/// @brief Every kind of bend a ray can have. Small, trivially copyable, and never heap allocated
template<Floating T, std::size_t X>
using Bend = std::variant<Straight<T, X>, Parabolic<T, X>, Sine<T, X>>;

namespace bEND /* annoying */ {
    template<Floating T, std::size_t X>
    bool straight(Bend<T, X> bend) {return std::holds_alternative<Straight<T, X>>(bend);}
}

}

#endif
