/**
 * @file vecx.h
 * @author Connor Walstrom (walst110@umn.edu)
 * @brief Implementation of a generic vector
 * @version 0.1
 * @date 2026-09-26
 *
 * @copyright Copyright (c) 2026
 *
 */

#ifndef CS4212_GRAPHICS_VECX__1283605022981__
#define CS4212_GRAPHICS_VECX__1283605022981__

#include "cwrender/Helpers.hpp"

#include <cmath>
#include <cstddef>
#include <functional>
#include <iostream>
#include <limits>
#include <stdexcept>

namespace cwrender {

template<Floating T, std::size_t X>
requires(X >= 1)
class VecX {
    public:
        #pragma region Variables
        T vals_[X]{0};
        #pragma endregion

        #pragma region Construtors
        VecX(): vals_{0} {}

        template<typename... Args>
        requires (sizeof...(Args) == X) && (std::convertible_to<Args, T> && ...) // Note: change == to <= if filling out everything becomes annoying. Array init rules mean the first x elements will be copied, and anything after will just be zero
        VecX(Args... args): vals_{static_cast<T>(args)...} {}

        explicit VecX(T (&args)[X]) {
            for(int i = 0; i < X; i++) {
                vals_[i] = args[i];
            }
        }

        static VecX<T, X> Ones() {
            T ones[X]{};
            for(int i = 0; i < X; i++) ones[i] = T(1);
            return VecX<T, X>(ones);
        }
        static VecX<T, X> Zeros() {
            return VecX<T, X>::Ones() * T(0);
        }

        static VecX<T, X> Minimum(const VecX<T, X>& a, const VecX<T, X>& b) {
            T vals[X]{0};
            for(std::size_t i = 0; i < X; i++) {
                vals[i] = min(a[i], b[i]);
            }
            return VecX<T, X>(vals);
        }
        static VecX<T, X> Maximum(const VecX<T, X>& a, const VecX<T, X>& b) {
            T vals[X]{0};
            for(std::size_t i = 0; i < X; i++) {
                vals[i] = max(a[i], b[i]);
            }
            return VecX<T, X>(vals);
        }
        #pragma endregion

        #pragma region Operators
        VecX operator -() const {
            T copy[X]{0};
            for(int i = 0; i < X; i++) copy[i] = -vals_[i];
            return VecX(copy);
        }

        T  operator [](int i) const {return vals_[i];}
        T& operator [](int i) {return vals_[i];}

        VecX& operator +=(const VecX& v) {
            for(int i = 0; i < X; i++) {
                vals_[i] += v.vals_[i];
            }
            return *this;
        }

        VecX& operator *=(T m) {
            for(int i = 0; i < X; i++) {
                vals_[i] *= m;
            }
            return *this;
        }

        VecX& operator /=(T m) {
            return *this *= 1/m;
        }
        #pragma endregion

        #pragma region Misc
        constexpr std::size_t size() const { return X; }

        T length() const {
            return std::sqrt(length_squared());
        }

        T length_squared() const {
            T sum = 0;
            for(int i = 0; i < X; i++) {
                sum += vals_[i] * vals_[i];
            }
            return sum;
        }

        /// True only if every component is near zero
        bool near_zero() const {
            for(int i = 0; i < X; i++) {
                if (std::abs(vals_[i]) >= std::numeric_limits<T>::epsilon() * 5) return false;
            }
            return true;
        }

        VecX<T, X>& clamp(T lo, T hi) {
            for(int i = 0; i < X; i++) vals_[i] = clamp_<T>(vals_[i], lo, hi);
            return *this;
        }

        VecX<T, X> clamp(T lo, T hi) const {
            T tmp[X] {0};
            for(int i = 0; i < X; i++) tmp[i] = clamp_<T>(vals_[i], lo, hi);
            return VecX<T, X>(tmp);
        }

        #pragma endregion
};

#pragma region Common Vector aliases
using Vec2F = VecX<float, 2>;
using Vec3F = VecX<float, 3>;
using Vec4F = VecX<float, 4>;

using Vec2D = VecX<double, 2>;
using Vec3D = VecX<double, 3>;
using Vec4D = VecX<double, 4>;

using Vec2LD = VecX<long double, 2>;
using Vec3LD = VecX<long double, 3>;
using Vec4LD = VecX<long double, 4>;
#pragma endregion

#pragma region Utility Functions
template<Floating T, std::size_t X>
inline std::ostream& operator<<(std::ostream& out, const VecX<T, X>& v) {
        out << '(';
        for(int i = 0; i < X; i++) {
            out << v.vals_[i];
            if(i + 1 < X) out << ' ';
        }
        return out << ')';
}

template<Floating T, std::size_t X>
inline VecX<T, X> operator+(const VecX<T, X>& a, const VecX<T, X>& b) {
    T res[X]{0};
    for(int i = 0; i < X; i++) {
        res[i] = a[i] + b[i];
    }
    return VecX<T, X>(res);
}

template<Floating T, std::size_t X>
inline VecX<T, X> operator+(const T& a, const VecX<T, X>& b) {
    T res[X]{0};
    for(int i = 0; i < X; i++) {
        res[i] = a + b[i];
    }
    return VecX<T, X>(res);
}

template<Floating T, std::size_t X>
inline VecX<T, X> operator+(const VecX<T, X>& a, const T& b) {
    T res[X]{0};
    for(int i = 0; i < X; i++) {
        res[i] = a[i] + b;
    }
    return VecX<T, X>(res);
}

template<Floating T, std::size_t X>
inline VecX<T, X> operator-(const VecX<T, X>& a, const VecX<T, X>& b) {
    T res[X]{0};
    for(int i = 0; i < X; i++) {
        res[i] = a[i] - b[i];
    }
    return VecX<T, X>(res);
}

template<Floating T, std::size_t X>
inline VecX<T, X> operator-(const T& a, const VecX<T, X>& b) {
    T res[X]{0};
    for(int i = 0; i < X; i++) {
        res[i] = a - b[i];
    }
    return VecX<T, X>(res);
}

template<Floating T, std::size_t X>
inline VecX<T, X> operator-(const VecX<T, X>& a, const T& b) {
    T res[X]{0};
    for(int i = 0; i < X; i++) {
        res[i] = a[i] - b;
    }
    return VecX<T, X>(res);
}

template<Floating T, std::size_t X>
inline VecX<T, X> operator*(const VecX<T, X>& a, const VecX<T, X>& b) {
    T res[X]{0};
    for(int i = 0; i < X; i++) {
        res[i] = a[i] * b[i];
    }
    return VecX<T, X>(res);
}

template<Floating T, std::size_t X>
inline VecX<T, X> operator*(T m, const VecX<T, X>& v) {
    T res[X]{0};
    for(int i = 0; i < X; i++) {
        res[i] = m * v[i];
    }
    return VecX<T, X>(res);
}
template<Floating T, std::size_t X>
inline VecX<T, X> operator*(const VecX<T, X>& v, T m) {
    return m * v;
}

template<Floating T, std::size_t X>
inline VecX<T, X> operator/(const VecX<T, X>& v, T m) {
    return (1/m) * v;
}

template<Floating T, std::size_t X>
inline VecX<T, X> unit(const VecX<T, X>& v) {
    return v / v.length();
}

template<Floating T, std::size_t X>
inline T dot(const VecX<T, X>& a, const VecX<T, X>& b) {
    T sum = 0;
    for(int i = 0; i < X; i++) {
        sum += a[i] * b[i];
    }
    return sum;
}

template<Floating T, std::size_t X>
requires (X == 3)
inline VecX<T, X> cross(const VecX<T, X>& a, const VecX<T, X>& b) {
    T res[X] = {
        a[1] * b[2] - a[2] * b[1],
        a[2] * b[0] - a[0] * b[2],
        a[0] * b[1] - a[1] * b[0]
    };
    return VecX<T, X>(res);
}
// Cross product is specifically a 3d operation, so it's only defined here
// Ok technically you can generalize it but I don't think we're going to need an 8D cross product

template<Floating T, std::size_t X>
requires (X == 3)
inline VecX<T, X> normal(const VecX<T, X>& e1, const VecX<T, X>& e2) {
    return unit(cross(e1, e2));
}

template<Floating T, std::size_t X>
inline VecX<T, X> linetr(const VecX<T, X>& v, const T& oldl, const T& oldh, const T& newl, const T& newh) {
    // (x - min(x)) / (max(x) - min(x)) * (max(new) - min(new)) + min(new)
    T val = 0.0;
    T res[X]{0};
    for(int i = 0; i < X; i++) {
        val = v[i];
        res[i] = ((val * newh) + (-val * newl) + (-oldl * newh) + (oldl * newl)) / (oldh - oldl) + newl;
    }
    return VecX<T, X>(res);
}

template<Floating T, std::size_t X>
inline T anglbetw(const VecX<T, X>& a, const VecX<T, X>& b) {
    // Rounding can push the cosine slightly outside [-1, 1], which makes acos return NaN
    return std::acos(clamp_<T>(dot(a, b) / (a.length() * b.length()), T(-1), T(1)));
}

template<Floating T, std::size_t X>
inline VecX<T, X> dirto(const VecX<T, X>& src, const VecX<T, X>& dst) {
    return unit(dst - src);
}

template<Floating T, std::size_t X>
inline VecX<T, X> randunitv() {
    forever {
        // Create randomized vector
        auto v = VecX<T, X>{};
        for(int i = 0; i < X; i++) {
            v[i] = (zorand<T>() * 2) - 1;
        }

        auto lsq = v.length_squared();
        if(lsq > std::numeric_limits<T>::epsilon() * 10 && lsq <= 1) return v / std::sqrt(lsq);
    }
    throw std::logic_error("[VecX::randunitv] Somehow broke out of infinite loop");
}

template<Floating T>
inline VecX<T, 3> reflect(const VecX<T, 3>& v, const VecX<T, 3>& n) {
    return v - 2 * dot(v,n) * n;
}

template<Floating T, std::size_t X>
/// Converts linear into srgb
inline VecX<T, X> linear_to_srgb(const VecX<T, X>& linear, T correction_amount = 2.2) {
    auto tmp = linear.clamp(T(0), T(1));
    for(int i = 0; i < X; i++)
        tmp[i] = std::pow(tmp[i], T(1)/T(correction_amount));

    return tmp;
}

template<Floating T, std::size_t X>
inline VecX<T, X> randunitdisc() {
    VecX<T, X> p{};
    // If I have to write this again I'll turn it into a proper function
    std::function<T()> neg_one_to_one = [](){
        return (zorand<T>() * 2) - 1;
    };
    forever {
        p = {neg_one_to_one(), neg_one_to_one(), 0};
        if(p.length_squared() < 1) return p;
    }
    throw std::logic_error("[VecX::randunitdisc] Somehow broke out of infinite loop");
}

#pragma endregion
}

#endif