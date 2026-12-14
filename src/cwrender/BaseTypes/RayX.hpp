/**
 * @file RayX.h
 * @author Connor Walstrom (walst110@umn.edu)
 * @brief
 * @version 0.1
 * @date 2026-09-26
 *
 * @copyright Copyright (c) 2026
 *
 */

#ifndef CS4212_GRAPHICS_RAYX__147651356622894__
#define CS4212_GRAPHICS_RAYX__147651356622894__

#include "cwrender/Helpers.hpp"
#include "cwrender/BaseTypes/VecX.hpp"
#include "cwrender/BaseTypes/Bend.hpp"

namespace cwrender {

template<Floating T, std::size_t X>
class RayX {
    protected:
    VecX<T, X>
        point_{},
        dir_{};

    /// How the ray curves away from the straight line point_ + t * dir_. Straight by default
    Bend<T, X> bend_{};

    public:
    #pragma region Constructor
    RayX(){}
    RayX(const VecX<T, X>& point, const VecX<T, X>& dir, const Bend<T, X>& bend = {}): point_{point}, dir_{dir}, bend_{bend} {}
    static RayX<T, X> FromPoints(const VecX<T, X>& point1, const VecX<T, X>& point2) {return RayX<T, X>{point1, point2 - point1};}

    #pragma endregion

    #pragma region Getters
    /**
     * @brief Return the origin of the ray
     *
     * @return const VecX<T, X>& A constant reference to the origin of the ray in Xth dimensional space
     */
    const VecX<T, X>& origin() const {return point_;}
    /**
     * @brief Return the direction of the ray
     *
     * @return const VecX<T, X>& A constant reference to the direction fo the ray in Xth dimensional space
     */
    const VecX<T, X>& dir() const {return dir_;}
    /**
     * @brief Return how the ray bends
     */
    const Bend<T, X>& bend() const {return bend_;}
    /**
     * @brief Whether the ray is a plain straight line, so straight-line intersection math applies directly
     */
    bool straight() const {return bEND::straight(bend_);}

    #pragma endregion

    #pragma region Misc
    /**
     * @brief Get a point along the ray
     *
     * @param t The magnitude to walk along the ray
     * @return VecX<T, X> An Xth dimensional point in space
     */
    VecX<T, X> at(T t) const {
        if(straight()) return origin() + t * dir();
        return origin() + t * dir() + std::visit([&](const auto& b) {return b.offset(dir_, t);}, bend_);
    }

    #pragma endregion
};

}
#endif