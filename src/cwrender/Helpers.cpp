/**
 * @file helpers.cpp
 * @author Connor Walstrom (walst110@umn.edu)
 * @brief Implementation of functions listed in helpers.h
 * @version 0.1
 * @date 2026-09-26
 *
 * @copyright Copyright (c) 2026
 *
 */

#include "cwrender/Helpers.hpp"
#include <numbers>

namespace cwrender {

double degtorad(double deg) {
    // 2rad = 360 = 1 rev, x deg * (2rad / 360deg) = x rad
    return deg * (std::numbers::pi) / 180.0;
}

double radtodeg(double rad) {
    // 2rad = 360 = 1 rev, x deg * (2rad / 360deg) = x rad
    return rad * (180.0) / std::numbers::pi;
}

double angfreq_from_ordinary(double freq) {
    return (2.0 * std::numbers::pi) * freq;
}
double ordfreq_from_angular(double freq) {
    return freq / (2.0 * std::numbers::pi);
}

}