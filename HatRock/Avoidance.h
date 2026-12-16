#pragma once
#include <vector>
#include <Vector.h>
#include "AvoidanceComponent.h"

// Obstacle avoidance
// Look ahead along the direction we're travelling. Each asteroid is "inflated" by the ship's radius plus a margin,
// which turns the question "would my ship hit it?" into "does this thin line pass through the inflated ball?". If one does,
// swerve sideways, away from the ball's centre, harder the closer it is.
namespace Avoidance {

    struct Obstacle {
        Vec3     centre;
        float    radius = 1.0f;
        uint32_t id = 0; // the asteroid entity's number, so the debug view can highlight it
    };

    // Looks ahead and fills in the result fields of 'a' (threatened, escapeDirection, urgency, ...).
    void Detect(AvoidanceComponent& a, const Vec3& position, const Vec3& velocity,
        const Vec3* towardTarget, float maxAcceleration, float deltaTime, const std::vector<Obstacle>& obstacles); // towardTarget - optional "which way am I trying to go" (used only when the ship is nearly stationary). May be nullptr.

    // Mixes the ship's goal velocity with the swerve, then applies the hard rule (never move into a nearby rock).
    Vec3 Combine(const Vec3& goalVelocity, const AvoidanceComponent& a, float maxSpeed);
}