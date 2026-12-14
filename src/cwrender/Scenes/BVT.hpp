/**
 * @file BVT.hpp
 * @author Connor Walstrom (walst110@umn.edu)
 * @brief Bounding Volume Hierarchy definitions/implementation
 * @version 0.1
 * @date 2026-10-19
 *
 * @copyright Copyright (c) 2026
 *
 */
#ifndef CS4212_GRAPHICS_BVT__11765199838936__
#define CS4212_GRAPHICS_BVT__11765199838936__

#include "cwrender/BaseTypes/VecX.hpp"
#include "cwrender/Helpers.hpp"
#include "cwrender/Hittables/Hittable.hpp"
#include "cwrender/Renderable.hpp"
#include <algorithm>
#include <cstddef>
#include <memory>
#include <vector>

namespace cwrender {

template<Floating T, std::size_t X>
class BoundingVolumeHierarchy: public Hittable<T, X> {
    private:
    std::unique_ptr<BoundingBox<T, X>> empty_{std::make_unique<BoundingBox<T, X>>(std::move(BoundingBox<T, X>{}))};
    struct Node {
        BoundingBox<T, X> box;
        std::shared_ptr<Node> left, right;
        // Index into objects_, only valid on leaves. An index (not a pointer) stays valid if objects_ reallocates
        std::size_t shape = NO_SHAPE;
        static constexpr std::size_t NO_SHAPE = static_cast<std::size_t>(-1);

        bool hit(const std::vector<Renderable<T, X>>& objs, const RayX<T, X>& ray, HitRecord<T, X>& record, const Interval<T>& range) const {
            if (!box.intersect(ray, record, range)) return false;

            if (shape != NO_SHAPE) return objs[shape].intersect(ray, record, range);   // leaf

            bool hit_left  = left && left->hit(objs, ray, record, range);
            // If left hit, anything on the right only counts if it's closer
            Interval<T> right_range(range.min, hit_left ? record.t() : range.max);
            bool hit_right = right && right->hit(objs, ray, record, right_range);

            return hit_left || hit_right;
        }
    };

    std::shared_ptr<Node> root_;

    std::shared_ptr<Node> build(std::vector<Renderable<T, X>>& objs, std::size_t lo, std::size_t hi) {
        auto node = std::make_shared<Node>();

        // Bounds of everything in [lo, hi)
        BoundingBox<T, X> box = *objs[lo].bounds();
        for (std::size_t i = lo + 1; i < hi; i++)
            box = BoundingBox<T, X>(box, *objs[i].bounds());   // the union helper
        node->box = box;

        if (hi - lo == 1) {
            node->shape = lo;
            return node;
        }

        // Split along the longest axis of the box
        std::size_t axis = 0;
        T best = box.max()[0] - box.min()[0];
        for (std::size_t i = 1; i < X; i++) {
            T extent = box.max()[i] - box.min()[i];
            if (extent > best) { best = extent; axis = i; }
        }

        // Partition around the median centroid (min+max is the centroid times 2, same ordering)
        std::size_t mid = lo + (hi - lo) / 2;
        std::nth_element(objs.begin() + lo, objs.begin() + mid, objs.begin() + hi,
            [axis](const auto& a, const auto& b) {
                auto ba = *a.bounds(), bb = *b.bounds();
                return ba.min()[axis] + ba.max()[axis] < bb.min()[axis] + bb.max()[axis];
            });

        node->left  = build(objs, lo, mid);
        node->right = build(objs, mid, hi);
        return node;
    }

    std::vector<Renderable<T, X>> objects_{};

    public:
    explicit BoundingVolumeHierarchy() {}
    explicit BoundingVolumeHierarchy(std::vector<Renderable<T, X>> objs): objects_(std::move(objs)) {
        if (!objects_.empty()) root_ = build(objects_, 0, objects_.size());
    }

    /// Objects added after building aren't hit until build_from_internal_list() is called again
    void add_back(Renderable<T, X> obj) {objects_.push_back(std::move(obj));}

    bool build_from_internal_list() {
        auto res = !objects_.empty();
        if (res) root_ = build(objects_, 0, objects_.size());
        return res;
    }

    bool intersect(const RayX<T, X>& ray, HitRecord<T, X>& record, const Interval<T>& range) const override {
        return root_ && root_->hit(objects_, ray, record, range);
    }

    const BoundingBox<T, X>* bounds() const override {
        return (root_) ? &root_->box : empty_.get();
    }

    bool is_inside(VecX<T, X> point) const {
        const BoundingBox<T, X>* b = bounds();
        VecX<T, X> minp = b->min(), maxp = b->max();

        for(std::size_t i = 0; i < X; i++) {
            if(!(point[i] >= minp[i] && point[i] <= maxp[i])) return false;
        }
        return true;
    }
};

}
#endif