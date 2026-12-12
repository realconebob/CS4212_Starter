/**
 * @file Interval.h
 * @author Connor Walstrom (walst110@umn.edu)
 * @brief
 * @version 0.1
 * @date 2026-09-28
 *
 * @copyright Copyright (c) 2026
 *
 */

#ifndef CS4212_GRAPHICS__INTERVAL__17666140626717__
#define CS4212_GRAPHICS__INTERVAL__17666140626717__

#include "cwrender/Helpers.hpp"

#include <limits>
#include <sstream>
#include <stdexcept>

namespace cwrender {

template<Floating T>
class Interval {
    public:
    T min, max;

    Interval(): min(-std::numeric_limits<T>::infinity()), max(std::numeric_limits<T>::infinity()) {}
    Interval(T lo, T hi): min(lo), max(hi) {
        if (hi < lo) {
            std::ostringstream err;
            err << "High bound (" << hi << ") is less than low bound (" << lo << ")";
            throw std::out_of_range(err.str());
        }
    }

    Interval operator-() const {return Interval<T>{-max, -min};}

    T size() const {return max - min;}
    bool contains(T x) const {return min <= x && x <= max;}
    bool surrounds(T x) const {return min < x && x < max;}

    /// An interval containing nothing (min > max). Built field by field because the checked constructor rejects min > max
    static Interval<T> empty() {
        Interval<T> res;
        res.min = std::numeric_limits<T>::infinity();
        res.max = -std::numeric_limits<T>::infinity();
        return res;
    }
    static Interval<T> universe() {return Interval<T>(-std::numeric_limits<T>::infinity(), std::numeric_limits<T>::infinity());}
    static Interval<T> camera() {return Interval<T>(0.001, std::numeric_limits<T>::infinity());}
};

}
#endif