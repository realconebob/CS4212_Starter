/**
 * @file GenericRayX.hpp
 * @author Connor Walstrom (walst110@umn.edu)
 * @brief Implementation for a ray which can use any formula for intersection calculation
 * @version 0.1
 * @date 2026-12-11
 *
 * @copyright Copyright (c) 2026
 *
 */

#ifndef CS4212_GRAPHICS__GENERIC_RAY__44132379526422__
#define CS4212_GRAPHICS__GENERIC_RAY__44132379526422__

#include "cwrender/Helpers.hpp"
#include "cwrender/BaseTypes/RayX.hpp"
#include <cstddef>

namespace cwrender {

template<Floating T, std::size_t X>
class GenericRayX: public RayX<T, X> {
    protected:

    public:
    /// TODO: Add function pointer / lambda for calculating the line
    GenericRayX(const VecX<T, X>& point, const VecX<T, X>& dir): RayX<T, X>(point, dir) {
        throw NotImplemented("");
    }
};

}

#endif