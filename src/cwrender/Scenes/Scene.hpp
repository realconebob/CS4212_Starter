/**
 * @file Scene.hpp
 * @author Connor Walstrom (walst110@umn.edu)
 * @brief A generic holder of Hittable objects for rendering
 * @version 0.1
 * @date 2026-09-26
 *
 * @copyright Copyright (c) 2026
 *
 */

#ifndef CS4212_GRAPHICS_SCENE__7971888621546__
#define CS4212_GRAPHICS_SCENE__7971888621546__

#include "cwrender/Helpers.hpp"
#include "cwrender/Hittables/Hittables.hpp"
#include "cwrender/BaseTypes/Interval.hpp"
#include "cwrender/Scenes/Light.hpp"
#include "cwrender/Scenes/BVT.hpp"
#include "cwrender/Renderable.hpp"
#include "cwrender/BaseTypes/Bend.hpp"
#include "cwrender/BaseTypes/VecX.hpp"

#include <cstddef>
#include <memory>
#include <vector>

namespace cwrender {

template<Floating T, std::size_t X>
class Scene: public Hittable<T, X> {
    private:
    BoundingVolumeHierarchy<T, X> hittables_{};
    std::vector<std::unique_ptr<Light<T, 3>>> lights_{};
    Bend<T, X> bend_{};

    template<Floating t, std::size_t x> friend class Hittable;

    public:
    Scene(): hittables_{}, lights_{} {}

    template <typename... Args>
    requires (sizeof...(Args) > 0 && !(std::same_as<std::remove_cvref_t<Args>, Scene> || ...))
    explicit Scene(Args&&... args) {
        (add(std::forward<Args>(args)), ...);
        hittables_.build_from_internal_list();
    }

    void add(Renderable<T, X> r) {hittables_.add_back(std::move(r)); }
    template <std::derived_from<Light<T, X>> L> void add(L l) { lights_.push_back(std::make_unique<L>(std::move(l))); }
    void build() {hittables_.build_from_internal_list();}

    const std::vector<std::unique_ptr<Light<T, X>>>& getlights() const {return lights_;}

    /// How rays bend in this scene. Materials read this when they spawn bounce rays
    const Bend<T, X>& bend() const {return bend_;}
    void set_bend(const Bend<T, X>& bend) {bend_ = bend;}


    bool intersect(const RayX<T, X>& ray, HitRecord<T, 3>& record, const Interval<T>& range) const override {
        if(bEND::straight(bend_)) return hittables_.intersect(ray, record, range);

        // Walk along line in set amounts until either hitting something or leaving the scene range
        VecX<T, 3> scrd, ecrd;
        T dt = 3;
        for(T iter = 0; iter < 1000 /* hard cap to prevent infinite loop */; iter += 1) {
            // Get two points along the line over some distance dt
            scrd = ray.at(iter * dt);
            ecrd = ray.at((iter + 1) * dt);

            // Construct ray starting at src, pointing towards end, where dir's length is the distance between the two
            auto approx = RayX<T, X>::FromPoints(scrd, ecrd);
            if(hittables_.intersect(approx, record, Interval<double>{0, 1})) {
                record.update((iter * dt) + record.t() * dt);
                return true;
            }

            // If the starting point of the approximation ray is outside the bouding box, say it didn't intersect
            if(!hittables_.is_inside(approx.origin())) return false;
        }
        return false;
    }

    const BoundingBox<T, X>* bounds() const override {
        throw NotImplemented();
    }
};

}
#endif