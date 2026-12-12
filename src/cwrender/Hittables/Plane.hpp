/**
 * @file Plane.h
 * @author Connor Walstrom (walst110@umn.edu)
 * @brief Plane implementation
 * @version 0.1
 * @date 2026-09-28
 *
 * @copyright Copyright (c) 2026
 *
 */

#ifndef CS4212_GRAPHICS_PLANE__21057231487604__
#define CS4212_GRAPHICS_PLANE__21057231487604__

#include "cwrender/Helpers.hpp"
#include "cwrender/Hittables/BoundingBox.hpp"
#include "cwrender/Hittables/Hittable.hpp"
#include "cwrender/Hittables/Triangle.hpp"
#include <cstddef>
#include <memory>

namespace cwrender {

template<Floating T>
class Plane3: public Hittable<T, 3> {
    private:
    template<Floating t, std::size_t x> friend class Hittable;

    Triangle3<T> tris_[2]{0};
    std::unique_ptr<BoundingBox<T, 3>> bb_;

    public:
    Plane3(const VecX<T, 3>& bottomleft, const VecX<T, 3>& topright): tris_{Triangle3<T>{}, Triangle3<T>{}} {
        // The plane is the rectangle spanned by two opposite corners. Find the axis the two corners share (the
        // axis the plane is flat along), then build the other two corners by swapping one of the remaining axes.
        // If no axis is shared, fall back to swapping y, which gives a rectangle tilted along z.
        std::size_t flat = 3;
        for(std::size_t i = 0; i < 3; i++) if(bottomleft[i] == topright[i]) {flat = i; break;}
        const std::size_t swap_axis = (flat == 1) ? 2 : 1; // the second of the two non-flat axes (y, or z when flat along y)

        VecX<T, 3> topleft = bottomleft, bottomright = topright;
        topleft[swap_axis] = topright[swap_axis];
        bottomright[swap_axis] = bottomleft[swap_axis];

        Triangle3<T>
            t1{bottomleft, topleft, topright},     // TODO: CHECK NORMALS
            t2{topright, bottomright, bottomleft}; // TODO: CHECK NORMALS

        tris_[0] = std::move(t1);
        tris_[1] = std::move(t2);

        bb_ = std::make_unique<BoundingBox<T, 3>>(std::move(BoundingBox<T, 3>{tris_[0].bounds(), tris_[1].bounds()}));
    }

    static Plane3<T> empty() {
        return Plane3<T>{{}, {}};
    }

    bool intersect(const RayX<T, 3>& ray, HitRecord<T, 3>& record, const Interval<T>& range) const override {
        for(int i = 0; i < 2; i++) if(tris_[i].intersect(ray, record, range)) return true;
        return false;
    }

    const BoundingBox<T, 3>* bounds() const override {
        return bb_.get();
    }
};

}
#endif