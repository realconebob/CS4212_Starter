/**
 * @file BlinnPhongShader.h
 * @author Connor Walstrom (walst110@umn.edu)
 * @brief Blinn-Phong shader / material implementation
 * @version 0.1
 * @date 2026-09-30
 *
 * @copyright Copyright (c) 2026
 *
 */

#ifndef CS4212_GRAPHICS_BLINNPHONG__25246685721411__
#define CS4212_GRAPHICS_BLINNPHONG__25246685721411__

#include "cwrender/BaseTypes/Interval.hpp"
#include "cwrender/Hittables/Hittable.hpp"
#include "cwrender/Materials/Material.hpp"
#include "cwrender/BaseTypes/RayX.hpp"
#include "cwrender/BaseTypes/VecX.hpp"
#include "cwrender/Scenes/Light.hpp"

#include <cstddef>

namespace cwrender {

template<Floating T, std::size_t X>
class BlinnPhongShader: public Material<T, X> {
    private:
    VecX<T, X> spec_reflection_{};
    T shiny_{};

    public:
    BlinnPhongShader(VecX<T, X> spec_reflection, T shiny_, const VecX<T, X>& albedo = VecX<T, X>::Ones()): spec_reflection_(spec_reflection), shiny_(shiny_) {
        this->reflection_ = albedo;
        this->override_atten_ = true;
    }

    [[nodiscard]] bool scatter(const Scene<T, X>& scene, const RayX<T, X>& rayin, const HitRecord<T, X>& record, VecX<T, X>& atten_out, RayX<T, X>& scattered_out) const override {
        auto viewing = unit(rayin.origin() - record.point());
        auto color = VecX<T, X>::Zeros();
        for(const std::unique_ptr<Light<T, X>>& light: scene.getlights()) {
            VecX<T, X> tolight = light.get()->pos() - record.point();
            T dist = tolight.length();
            tolight = unit(tolight);

            T ndot = max<T>(0, dot(record.normal(), tolight));
            if (ndot <= 0) continue;

            // Shadow rays stay straight on purpose: a bent ray aimed along tolight would not end at the light
            HitRecord<T, X> newrec{};
            if(scene.intersect(RayX<T, X>{record.point() + T(1e-4) * record.normal(), tolight}, newrec, Interval<T>{T(1e-4), dist})) continue;

            auto radiance = light.get()->color();
            T spec = std::pow(max<T>(0, dot(record.normal(), unit(tolight + viewing))), shiny_);

            color += radiance * (this->reflection_ * ndot + spec_reflection_ * spec);
        }
        atten_out = color;
        return true;
    }
};

}
#endif