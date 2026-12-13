/**
 * @file SineRayX.hpp
 * @author Connor Walstrom (walst110@umn.edu)
 * @brief GenericRay which produces a sinewave
 * @version 0.1
 * @date 2026-12-11
 *
 * @copyright Copyright (c) 2026
 *
 */

#ifndef CS4212_GRAPHICS__SINE_RAY__1505428794172__
#define CS4212_GRAPHICS__SINE_RAY__1505428794172__

#include "cwrender/Helpers.hpp"
#include "cwrender/BaseTypes/GenericRayX.hpp"
#include <cstddef>
#include <stdexcept>

namespace cwrender {

/**
 * @brief A ray which follows the form { y,x,<amp>,<af>,<ph> in Real | y = <amp>sin(<af>x+<ph>)} or { y,x,<amp>,<freq>,<ph> in Real | y = <amp>sin(2pi<freq>x+<ph>)}
 */
template<Floating T, std::size_t X>
class SineRayX: public GenericRayX<T, X> {
    protected:
    double amplitude_, angular_freq_, ordinary_freq_, phase_;

    public:
    struct freqtype {
        double freq{1.0};
        enum {
            ANGULAR,
            REGULAR
        } type{ANGULAR};
    };

    SineRayX(const VecX<T, X>& point, const VecX<T, X>& dir, double amplitude = 1.0, freqtype freq = {}, double phase = 0):
    GenericRayX<T, X>(point, dir), amplitude_(amplitude), angular_freq_(0), ordinary_freq_(0), phase_(phase) {
        switch (freq.type) {
            case freqtype::ANGULAR: set_angular_freq(freq.freq); break;
            case freqtype::REGULAR: set_ordinary_freq(freq.freq); break;
            default: throw std::invalid_argument("freqtype oob");
        }

        throw NotImplemented("");
    }

    void set_ordinary_freq(double freq) {
        ordinary_freq_ = freq;
        angular_freq_ = angfreq_from_ordinary(ordinary_freq_);
    }
    void set_angular_freq(double freq) {
        angular_freq_ = freq;
        ordinary_freq_ = ordfreq_from_angular(angular_freq_);
    }
    void set_amplitude(double amp) {amplitude_ = amp;}
    void set_phase(double ph) {phase_ = ph;}

    double get_ordinary_freq() const {return ordinary_freq_;}
    double get_angular_freq() const {return angular_freq_;}
    double get_amplitude() const {return amplitude_;}
    double get_phase() const {return phase_;}
};

}
#endif