#include "cwrender/BaseTypes/RayX.hpp"
#include "cwrender/BaseTypes/VecX.hpp"
#include "cwrender/Hittables/Plane.hpp"

#include <catch2/catch_test_macros.hpp>

using namespace cwrender;
using Ray3D = RayX<double, 3>;

// Corners that share a y value used to collapse both triangles to zero area
TEST_CASE("Horizontal plane is hit") {
    auto plane = Plane3<double>{Vec3D{-100, -1, -60}, Vec3D{100, -1, 0}};
    auto record = HitRecord<double, 3>{};
    auto ray = Ray3D{Vec3D{0, 5, -10}, Vec3D{0, -1, 0}};

    REQUIRE(plane.intersect(ray, record, Interval<double>::camera()));
    REQUIRE_DIFF(record.t(), 6.0, 0.001);
}
