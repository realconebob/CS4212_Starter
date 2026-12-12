/**
 * @file SineRayX.hpp
 * @author Connor Walstrom (walst110@umn.edu)
 * @brief GenericRay which produces a sinewave
 * @version 0.1
 * @date 2026-12-11
 *
 * @copyright Copyright (c) 2026
 *
 */

#ifndef CS4212_GRAPHICS__SINE_RAY__1505428794172__
#define CS4212_GRAPHICS__SINE_RAY__1505428794172__

#include "cwrender/Helpers.hpp"
#include "cwrender/BaseTypes/GenericRayX.hpp"
#include <cstddef>

namespace cwrender {

template<Floating T, std::size_t X>
class SineRayX: public GenericRayX<T, X> {
    protected:

    public:
    /// TODO: Add properties of sine wave
    SineRayX(const VecX<T, X>& point, const VecX<T, X>& dir): GenericRayX<T, X>(point, dir) {
        throw NotImplemented("");
    }
};

}
#endif