#pragma once
#include <algorithm>
#include <cmath>
#include <Vector.h>
#include <VMath.h>
#include <MMath.h>

using namespace MATH;

// A camera that circles a point, like walking around a model on a turntable.
// yaw   = how far round the circle (left/right)
// pitch = how high above (or below) the target
// distance = how far away
struct OrbitCamera {
    Vec3  target = Vec3(0.0f, 0.0f, 0.0f); // the point we circle and look at
    float yawDegrees = 0.0f; // 0 = screen-right is +x
    float pitchDegrees = 89.0f; // 89 = looking almost straight DOWN (90 itself is avoided: the maths breaks there)
    float distance = 100.0f; // far enough to fit the whole 100 x 60 field on a widescreen window
    float minDistance = 10.0f;
    float maxDistance = 400.0f;

    // Mouse drag: pixels moved -> degrees turned. Dragging right makes the scene follow your mouse.
    void Rotate(float dxPixels, float dyPixels) {
        yawDegrees -= dxPixels * 0.3f;
        pitchDegrees += dyPixels * 0.3f;
        pitchDegrees = std::max(-89.0f, std::min(89.0f, pitchDegrees));   // stop short of straight up/down (the maths breaks there)
    }

    // Mouse wheel: each notch changes the distance by 10%.
    void Zoom(float wheelY) {
        distance *= (1.0f - 0.1f * wheelY);
        distance = std::max(minDistance, std::min(maxDistance, distance));
    }

    // Where the camera is in the world.
    Vec3 EyePosition() const {
        const float yaw = yawDegrees * DEGREES_TO_RADIANS;
        const float pitch = pitchDegrees * DEGREES_TO_RADIANS;
        return target + distance * Vec3(std::cos(pitch) * std::sin(yaw),
            std::sin(pitch),
            std::cos(pitch) * std::cos(yaw));
    }

    // Which way the camera is looking (length 1).
    Vec3 Forward() const {
        return VMath::normalize(target - EyePosition());
    }

    // "I clicked at this pixel: which way does the ray from the camera through that pixel point?" (length 1).
    // The ray starts at EyePosition(). This follows the same conventions as the camera (45-degree-style field of view,
    // Y counted from the TOP of the window, as in Vulkan), so it lines up with what's drawn.
    Vec3 MouseRayDirection(float mouseX, float mouseY, float windowWidth, float windowHeight, float fovDegrees) const {
        const float ndcX = 2.0f * mouseX / windowWidth - 1.0f;     // -1 = left edge ... +1 = right edge
        const float ndcY = 2.0f * mouseY / windowHeight - 1.0f;     // -1 = top edge  ... +1 = bottom edge
        const float tanHalf = std::tan(0.5f * fovDegrees * DEGREES_TO_RADIANS);
        const float aspect = windowWidth / windowHeight;

        const Vec3 forward = Forward();
        const Vec3 right = VMath::normalize(VMath::cross(forward, Vec3(0.0f, 1.0f, 0.0f)));
        const Vec3 up = VMath::cross(right, forward);

        // Start straight ahead, then slide sideways and up/down by how far the click is from the screen's centre.
        return VMath::normalize(forward + (ndcX * tanHalf * aspect) * right - (ndcY * tanHalf) * up);
    }

    // The matrix the shaders use: "move the world so the camera sits at the origin looking down -z".
    Matrix4 ViewMatrix() const {
        return MMath::lookAt(EyePosition(), target, Vec3(0.0f, 1.0f, 0.0f));
    }
};