#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "cwrender/Helpers.hpp"
#include "cwrender/BaseTypes/Bend.hpp"

#include <cmath>
#include "cwrender/BaseTypes/RayX.hpp"
#include "cwrender/BaseTypes/VecX.hpp"

using namespace cwrender;
using Ray3D = RayX<double, 3>;

static auto
    xunit = Ray3D{Vec3D{}, Vec3D{1, 0, 0}},
    yunit = Ray3D{Vec3D{}, Vec3D{0, 1, 0}},
    zunit = Ray3D{Vec3D{}, Vec3D{0, 0, 1}};

const static double epsilon = 0.01;
const static double units[] = {0.0, 1.0, -1.0};

TEST_CASE("Generic Ray (Ray3D) At()") {
    auto offset = Ray3D{VecX<double, 3>{1, 2, 3}, VecX<double, 3>{1, 0.5, 0.25}};

    // Unit checking
    for(int i = 0 ; i < 3; i++) {
        REQUIRE(within_diff(xunit.at(units[i])[0], units[i], epsilon));
        REQUIRE(within_diff(yunit.at(units[i])[1], units[i], epsilon));
        REQUIRE(within_diff(zunit.at(units[i])[2], units[i], epsilon));
    }

    #pragma region Offset checking
    for(int i = 0; i < 3; i++) {REQUIRE(within_diff(offset.at(0)[i], offset.origin()[i], epsilon));}

    REQUIRE(within_diff(offset.at(1)[0], 1 + 1, epsilon));
    REQUIRE(within_diff(offset.at(1)[1], 0.5 + 2, epsilon));
    REQUIRE(within_diff(offset.at(1)[2], 0.25 + 3, epsilon));

    REQUIRE(within_diff(offset.at(-1)[0], -1 + 1, epsilon));
    REQUIRE(within_diff(offset.at(-1)[1], -0.5 + 2, epsilon));
    REQUIRE(within_diff(offset.at(-1)[2], -0.25 + 3, epsilon));

    REQUIRE(within_diff(offset.at(2)[0], 2 + 1, epsilon));
    REQUIRE(within_diff(offset.at(2)[1], 1 + 2, epsilon));
    REQUIRE(within_diff(offset.at(2)[2], 0.5 + 3, epsilon));

    REQUIRE(within_diff(offset.at(4)[0], 4 + 1, epsilon));
    REQUIRE(within_diff(offset.at(4)[1], 2 + 2, epsilon));
    REQUIRE(within_diff(offset.at(4)[2], 1 + 3, epsilon));
    #pragma endregion
}
TEST_CASE("Bent rays start at the origin and bend as described") {
    const Vec3D o{1, 2, 3}, d{1, 0, 0};

    // Parabolic: o + t*d + t^2 * accel
    auto para = Ray3D{o, d, Parabolic<double, 3>{.accel = {0, -1, 0}}};
    REQUIRE_FALSE(para.straight());
    for(int i = 0; i < 3; i++) REQUIRE(within_diff(para.at(0)[i], o[i], epsilon));
    REQUIRE(within_diff(para.at(2)[0], 1 + 2, epsilon));
    REQUIRE(within_diff(para.at(2)[1], 2 - 4, epsilon));

    // Sine: wiggles along the part of axis perpendicular to d, and still starts at o with a nonzero phase
    auto sine = Ray3D{o, d, Sine<double, 3>{.axis = {1, 1, 0}, .amp = 2, .omega = 1, .phase = 0.5}};
    for(int i = 0; i < 3; i++) REQUIRE(within_diff(sine.at(0)[i], o[i], epsilon));
    const double t = 1.0;
    REQUIRE(within_diff(sine.at(t)[0], 1 + t, epsilon));
    REQUIRE(within_diff(sine.at(t)[1], 2 + 2 * (std::sin(t + 0.5) - std::sin(0.5)), epsilon));
    REQUIRE(within_diff(sine.at(t)[2], 3, epsilon));
}
