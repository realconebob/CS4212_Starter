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

/**
 * @brief A ray which follows the form {y,x,a,b,c in Real | y = ax^2 + bx + c}
 */
template<Floating T, std::size_t X>
class ParabolicRayX: public GenericRayX<T, X> {
    protected:

    public:
    double a_, b_, c_;

    ParabolicRayX(const VecX<T, X>& point, const VecX<T, X>& dir, double a, double b, double c):
        GenericRayX<T, X>(point, dir), a_(a), b_(b), c_(c) {
        throw NotImplemented("");
    }
};

}

#endif