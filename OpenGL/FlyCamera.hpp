/**
 * @file FlyCamera.hpp
 * @brief A first-person camera described by a position plus yaw and pitch
 * @version 0.1
 * @date 2026-12-17
 *
 * @copyright Copyright (c) 2026
 *
 */
#ifndef CS4212_GRAPHICS__OPENGL__FLYCAMERA__2612172000__
#define CS4212_GRAPHICS__OPENGL__FLYCAMERA__2612172000__

#include <glm/glm.hpp>
#include <glm/ext/matrix_transform.hpp>

#include <algorithm>
#include <cmath>

/**
 * @brief Yaw/pitch camera. yaw = 0, pitch = 0 looks down -z; positive yaw turns right, positive pitch looks up
 *
 * @note right() only depends on yaw, so looking straight up or down (pitch = +-90 deg) still has a well defined
 * basis. That is what lets scenes like StanfordBunny.json, whose camera looks straight down, work
 */
class FlyCamera {
    glm::vec3 pos_{0.0f};
    float yaw_ = 0.0f, pitch_ = 0.0f; // radians

    glm::vec3 startPos_{0.0f};
    float startYaw_ = 0.0f, startPitch_ = 0.0f;

    public:
    FlyCamera() = default;

    /// Start at pos looking along dir (dir need not be unit length). reset() comes back here
    FlyCamera(const glm::vec3 &pos, const glm::vec3 &dir) {
        const glm::vec3 d = glm::normalize(dir);
        pos_ = pos;
        pitch_ = std::asin(std::clamp(d.y, -1.0f, 1.0f));
        // Looking straight up/down there is no horizontal heading: keep yaw 0, so screen-up is -z (or +z)
        yaw_ = (d.x * d.x + d.z * d.z > 1e-12f) ? std::atan2(d.x, -d.z) : 0.0f;
        startPos_ = pos_, startYaw_ = yaw_, startPitch_ = pitch_;
    }

    void reset() { pos_ = startPos_, yaw_ = startYaw_, pitch_ = startPitch_; }

    /// Turn by the given angles (radians). Pitch stops at straight up/down rather than flipping over
    void rotate(float dyaw, float dpitch) {
        const float halfPi = 0.5f * 3.14159265358979f;
        yaw_ += dyaw;
        pitch_ = std::clamp(pitch_ + dpitch, -halfPi, halfPi);
    }

    /// Move in camera space: x = right, y = up, z = forward
    void move(const glm::vec3 &amount) { pos_ += amount.x * right() + amount.y * up() + amount.z * forward(); }

    glm::vec3 pos() const { return pos_; }
    glm::vec3 forward() const {
        return {std::cos(pitch_) * std::sin(yaw_), std::sin(pitch_), -std::cos(pitch_) * std::cos(yaw_)};
    }
    glm::vec3 right() const { return {std::cos(yaw_), 0.0f, std::sin(yaw_)}; }
    glm::vec3 up() const { return glm::cross(right(), forward()); }

    glm::mat4 view() const { return glm::lookAt(pos_, pos_ + forward(), up()); }
};

#endif
