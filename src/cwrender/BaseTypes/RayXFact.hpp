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
#include <stdexcept>
#include <string>

namespace cwrender {

template<Floating T, std::size_t X>
class RayXFactory {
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
    /// TODO: Insert the variables necessary to create each type of ray here
    TYPE type_;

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
    /// TODO: Add setters for each of the ray type variables
    RayXFactory(TYPE type): type_(type) {}

    static std::shared_ptr<RayXFactory<T, X>> get_default_linear() {
        static std::shared_ptr<RayXFactory<T, X>> ptr = std::make_shared<RayXFactory<T, X>>(std::move(RayXFactory<T, X>{LINEAR}));
        return ptr;
    }

    TYPE get_type() const {return type_;}
    void set_type(TYPE type) {
        if(type <= UNDEF || type >= TOOBIG) throw std::invalid_argument("Given type \"" + type_to_str(type) + "\" is invalid");
        type_ = type;
    }

    RayX<T, X> build(const VecX<T, X>& point, const VecX<T, X>& dir) const {
        switch (type_) {
            case LINEAR:        return RayX<T, X>{point, dir};
            case PARABOLIC:     return ParabolicRayX<T, X>{point, dir};
            case SINE:          return SineRayX<T, X>{point, dir};
            case GENERIC:       return GenericRayX<T, X>{point, dir};

            default: throw std::invalid_argument("Current type \"" + type_to_str(type_) + "\" (" + std::to_string(static_cast<int>(type_)) + ") is invalid");
        }
    }
};

}

#endif