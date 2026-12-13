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

#include "cwrender/BaseTypes/GenericRayX.hpp"
#include "cwrender/BaseTypes/ParabolicRayX.hpp"
#include "cwrender/BaseTypes/RayX.hpp"
#include "cwrender/BaseTypes/SineRayX.hpp"
#include "cwrender/Helpers.hpp"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <numbers>
#include <stdexcept>
#include <string>

namespace cwrender {

template<Floating T, std::size_t X>
class RayXFactory {
    using freqtype = typename SineRayX<T, X>::freqtype;

    public:
    enum TYPE: uint8_t {
        UNDEF = 0,
        LINEAR,
        PARABOLIC,
        SINE,
        GENERIC,
        TOOBIG
    };

    protected:
    TYPE type_{UNDEF};

    // Values for sine
    double amplitude_{1}, angular_freq_{1}, ordinary_freq_{1.0/(2.0 * std::numbers::pi)}, phase_{0.0};

    std::string type_to_str(TYPE type) const {
        switch (type) {
        case UNDEF:     return std::string("Undefined / unset");
        case LINEAR:    return std::string("Linear (default ray)");
        case PARABOLIC: return std::string("Parabolic");
        case SINE:      return std::string("Sine");
        case GENERIC:   return std::string("Generic");
        case TOOBIG:    return std::string("Unknown / OOB too big");
        default:
            if(type <= UNDEF) return std::string("Undefined / unset (<= UNDEF)");
            if(type >= TOOBIG) return std::string("Unknown / OOB (>= TOOBIG)");
            return std::string("Unknown");
        }

        throw std::logic_error("Somehow managed to break out of switch statement");
    }

    public:
    // Values for parabolic
    double a_{-0.5}, b_{1}, c_{0};

    #pragma region constructors and singletons
    RayXFactory(TYPE type, double a, double b, double c, double amplitude, freqtype freq, double phase):
        type_(type), a_(a), b_(b), c_(c), amplitude_(amplitude), angular_freq_(0), ordinary_freq_(0), phase_(phase) {
        switch (freq.type) {
            case freqtype::ANGULAR: angular_freq_ = freq.freq, ordinary_freq_ = ordfreq_from_angular(freq.freq); break;
            case freqtype::REGULAR: ordinary_freq_ = freq.freq, angular_freq_ = angfreq_from_ordinary(freq.freq); break;
            default: throw std::invalid_argument("freqtype oob");
        }
    }

    RayXFactory(double a, double b, double c):
        type_(PARABOLIC), a_(a), b_(b), c_(c) {
    }

    RayXFactory(double amplitude, freqtype freq, double phase):
        type_(SINE), amplitude_(amplitude), angular_freq_(0), ordinary_freq_(0), phase_(phase) {
        switch (freq.type) {
            case freqtype::ANGULAR: angular_freq_ = freq.freq, ordinary_freq_ = ordfreq_from_angular(freq.freq); break;
            case freqtype::REGULAR: ordinary_freq_ = freq.freq, angular_freq_ = angfreq_from_ordinary(freq.freq); break;
            default: throw std::invalid_argument("freqtype oob");
        }
    }

    RayXFactory(): type_(LINEAR) {}

    static std::shared_ptr<const RayXFactory<T, X>> get_default() {
        static std::shared_ptr<const RayXFactory<T, X>> ptr{std::make_shared<const RayXFactory<T, X>>(RayXFactory<T, X>{})};
        return ptr;
    }

    static std::shared_ptr<RayXFactory<T, X>> get_mutable_default() { // If you wanted to do something wacky, like change the ray type on the fly ;-)
        static std::shared_ptr<RayXFactory<T, X>> ptr{std::make_shared<RayXFactory<T, X>>(RayXFactory<T, X>{})};
        return ptr;
    }
    #pragma endregion

    TYPE get_type() const {return type_;}
    void set_type(TYPE type) {
        if(type <= UNDEF || type >= TOOBIG) throw std::invalid_argument("Given type \"" + type_to_str(type) + "\" is invalid");
        type_ = type;
    }



    #pragma region sinewave related setters/getters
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
    #pragma endregion



    /// TODO: Currently, this slices, which is incredibly annoying. Need to think of a way to either cheaply upcast into a RayX, or to do some overload shenanigans with a visitor or something
    RayX<T, X> build(const VecX<T, X>& point, const VecX<T, X>& dir) const {
        switch (type_) {
            case LINEAR:        return RayX<T, X>{point, dir};
            case PARABOLIC:     return ParabolicRayX<T, X>(point, dir, a_, b_, c_);
            case SINE:          return SineRayX<T, X>(point, dir, amplitude_, freqtype(angular_freq_, freqtype::ANGULAR), phase_);
            case GENERIC:       return GenericRayX<T, X>{point, dir};

            default: throw std::invalid_argument("Current type \"" + type_to_str(type_) + "\" (" + std::to_string(static_cast<int>(type_)) + ") is invalid");
        }
    }
};

}

#endif