/**
 * @file PerspectiveCamera3D.h
 * @author Connor Walstrom (walst110@umn.edu)
 * @brief A camera with a focal length
 * @version 0.1
 * @date 2026-09-26
 *
 * @copyright Copyright (c) 2026
 *
 */

#ifndef CS4212_GRAPHICS_CAMERA3D__78361307319100__
#define CS4212_GRAPHICS_CAMERA3D__78361307319100__

#include "cwrender/BaseTypes/RayXFact.hpp"
#include "cwrender/Scenes/Framebuffer.hpp"
#include "cwrender/Helpers.hpp"
#include "cwrender/Hittables/Hittable.hpp"
#include "cwrender/BaseTypes/Interval.hpp"
#include "cwrender/BaseTypes/RayX.hpp"
#include "cwrender/BaseTypes/VecX.hpp"
#include "cwrender/Scenes/Scene.hpp"

#include <cmath>
#include <cstddef>
#include <array>
#include <functional>
#include <memory>

namespace cwrender {

template <typename F, typename T, std::size_t X>
concept RayColorizer = std::is_invocable_r_v<VecX<T, X>, F, const RayX<T, X>&>;

template<Floating T>
class PerspectiveCamera3 {
    public:
    #pragma region Set variables
    VecX<T, 3> lookfrom{}, lookat{}, up{};
    int samplegrid = 8; // 64 samples per pixel

    T aspectratio = 16.0 / 9;
    int iwidth = 500;

    std::shared_ptr<const RayXFactory<T, 3>> rayfact = RayXFactory<T, 3>::get_default();
    #pragma endregion

    private:
    T vfov_{20};
    std::function<VecX<T, 3> (const RayX<T, 3>&)> bgcolorizer_ = [](const RayX<T, 3>& ray){
        VecX<T, 3> udir = unit(ray.dir());
        auto a = T(0.5) * (udir[1] + T(1.0));
        return (T(1.0) - a) * VecX<T, 3>::Ones() + a * VecX<T, 3>(0.5, 0.7, 1.0);
    };

    #pragma region Calculated variables
    int iheight() const {
        auto tmp = int(iwidth / aspectratio);
        return (tmp < 1) ? 1 : tmp;
    }

    std::array<T, 3> viewport_dims() const {
        auto focallen = (lookfrom - lookat).length();
        auto theta = degtorad(vfov_);
        auto h = std::tan(theta/2.0);
        auto viewport_h = 2 * h * focallen;
        auto viewport_w = viewport_h * (double(iwidth) / iheight());

        return {T(focallen), T(viewport_w), T(viewport_h)};
    }
    VecX<T, 3> viewport_u() const {
        auto viewport_w = viewport_dims()[1];
        return viewport_w * u();
    }
    VecX<T, 3> viewport_v() const {
        auto viewport_h = viewport_dims()[2];
        return viewport_h * -v();
    }

    VecX<T, 3> center() const {return lookfrom;}
    VecX<T, 3> pix00() const {
        auto focallen = viewport_dims()[0];
        auto upper_left = center() - (focallen * w()) - viewport_u()/2.0 - viewport_v()/2.0;
        return upper_left + 0.5 * (delta_u() + delta_v());
    }

    VecX<T, 3> delta_u() const {return viewport_u() / T(iwidth);}
    VecX<T, 3> delta_v() const {return viewport_v() / T(iheight());}

    VecX<T, 3> u() const {return unit(cross(up, w()));}
    VecX<T, 3> v() const {return cross(w(), u());}
    VecX<T, 3> w() const {return unit(lookfrom - lookat);}
    #pragma endregion

    public:
    PerspectiveCamera3(
            VecX<T, 3> lookfrom = VecX<T, 3>{0, 0, 0},
            VecX<T, 3> lookat = VecX<T, 3>{0, 0, -1},
            VecX<T, 3> vup = VecX<T, 3>{0, 1, 0},
            T aspect = 16.0/9,
            T fov = 90,
            int imgwidth = 200
        ):
        lookfrom{lookfrom}, lookat{lookat}, up{vup},
        aspectratio{aspect}, vfov_{fov},
        iwidth{imgwidth}
        {}

    int get_iwidth() const {return iwidth;}
    int get_iheight() const {return iheight();}

    /// vfov adaptor. sensor_h is measured in milimeters
    void set_focal(T focal, T sensor_h = T(24)) {
        vfov_ = radtodeg(2 * std::atan(sensor_h / (2 * focal)));
    }

    void set_fov(T vfov) {
        vfov_ = vfov;
    }

    RayX<T, 3> getray(int i, int j, int a = 0, int b = 0, int n = 1) const {
        return getray(pix00(), delta_u(), delta_v(), i, j, a, b, n);
    }

    /// Same as getray(i, j, ...), but with the pixel grid precomputed. Rebuilding pix00/delta_u/delta_v for every
    /// sample was costing several heap allocations per ray
    RayX<T, 3> getray(const VecX<T, 3>& pixtl, const VecX<T, 3>& du, const VecX<T, 3>& dv, int i, int j, int a = 0, int b = 0, int n = 1) const {
        // Construct a camera ray originating from the origin and directed at randomly sampled
        // point around the pixel location i, j.

        T offx = (a + zorandr<T>(0, 1)) / n - T(0.5);
        T offy = (b + zorandr<T>(0, 1)) / n - T(0.5);
        auto pixc = pixtl + ((i + offx) * du) + ((j + offy) * dv);
        return rayfact->build(lookfrom, pixc - lookfrom);
    }

    VecX<T, 3> sample_square() const {
        // Returns the vector to a random point in the [-.5,-.5]-[+.5,+.5] unit square.
        return VecX<T, 3>(zorandr<T>(-0.5, 0.5), zorandr<T>(-0.5, 0.5), 0);
    }

    VecX<T, 3> raycolor(const Scene<T, 3>& scene, const RayX<T, 3>& ray, const Interval<T>& range, int depth) {
        if(depth <= 0) return VecX<T, 3>{};

        thread_local HitRecord<T, 3> real_record{};

        if(scene.intersect(ray, real_record, range)) {
            RayX<T, 3> scattered{};
            VecX<T, 3> atten{};

            if(real_record.material()->scatter(scene, ray, real_record, atten, scattered)) {
                return (real_record.material()->override_atten())
                    ? atten
                    : atten * raycolor(scene, scattered, range, depth - 1);
            }

            return VecX<T, 3>{};
        }

        return bgcolorizer_(ray);
    }

    template <RayColorizer<T, 3> Colorizer>
    void rendertobuffer(Framebuffer<T, 3>& fb, Colorizer colorizer) const {
        const auto
            pixtl = pix00(),
            du = delta_u(),
            dv = delta_v();

        const T pss = T(1.0) / (samplegrid*samplegrid);
        const int h = iheight();

        #pragma omp parallel for schedule(dynamic)
        for(int j = 0; j < h; j++) {
            for(int i = 0; i < iwidth; i++) {
                auto color = VecX<T, 3>::Zeros();
                for(int a = 0; a < samplegrid; a++) {
                for(int b = 0; b < samplegrid; b++) {
                    const auto r = getray(pixtl, du, dv, i, j, a, b, samplegrid);
                    color += colorizer(r);
                }}
                fb(i, j) = color * pss;
            }
        }
    }
};

}
#endif