/**
 * @file RayXFact.hpp
 * @author Connor Walstrom (walst110@umn.edu)
 * @brief Factory which builds Rays
 * @version 0.1
 * @date 2026-12-11
 *
 * @copyright Copyright (c) 2026
 *
 */

#ifndef CS4212_GRAPHICS__RAY_FACTORY__14200141216137__
#define CS4212_GRAPHICS__RAY_FACTORY__14200141216137__

#include "cwrender/BaseTypes/RayX.hpp"
#include "cwrender/Helpers.hpp"
#include <cstddef>

namespace cwrender {

template<Floating T, std::size_t X>
class RayXFactory {
    protected:
    /// TODO: Insert the variables necessary to create each type of ray here

    public:
    enum TYPE {
        UNDEF,
        LINEAR,
        PARABOLIC,
        SINE,
        GENERIC,
        TOOBIG
    };

    /// TODO: Add setters for each of the ray type variables

    RayX<T, X> build(const VecX<T, X>& point, const VecX<T, X>& dir) {
        /// TODO: Implement
        throw NotImplemented();
    }
};

}

#endif