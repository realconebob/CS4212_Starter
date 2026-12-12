/**
 * @file ParabolicRayX.hpp
 * @author Connor Walstrom (walst110@umn.edu)
 * @brief GenericRay which produces a parabolic line
 * @version 0.1
 * @date 2026-12-11
 *
 * @copyright Copyright (c) 2026
 *
 */

#ifndef CS4212_GRAPHICS__PARABOLIC_RAY__20259736218505__
#define CS4212_GRAPHICS__PARABOLIC_RAY__20259736218505__

#include "cwrender/Helpers.hpp"
#include "cwrender/BaseTypes/GenericRayX.hpp"
#include <cstddef>

namespace cwrender {

template<Floating T, std::size_t X>
class ParabolicRayX: public GenericRayX<T, X> {
    protected:

    public:
    /// TODO: add properties of parabolic line
    ParabolicRayX(const VecX<T, X>& point, const VecX<T, X>& dir): GenericRayX<T, X>(point, dir) {
        throw NotImplemented("");
    }
};

}

#endif