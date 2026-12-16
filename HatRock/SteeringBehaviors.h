#pragma once
#include <Vector.h>
#include <Matrix.h>
#include "TransformComponent.h"
#include "PhysicsComponent.h"
#include "SteeringComponent.h"
#include "AvoidanceComponent.h"

// Each function basically answers the same question: "what velocity would I like to have right now?" Based on each ship's current priority
namespace Steering {

    // Shrinks a vector if it's longer than maxLength (keeps its direction).
    Vec3 LimitLength(const Vec3& v, float maxLength);

    // "Fly at the target, but brake so I stop at it instead of shooting past."
    // The speed is capped by how fast we can still stop in the distance that's left (using braking power),
    // so it works for any speed or acceleration without tuning.
    Vec3 ArriveVelocity(const Vec3& position, const Vec3& target,
        float maxSpeed, float maxAcceleration, float stopRadius);

    // "Fly straight at the target at full speed, no braking." Used for patrolling: we want to sweep through waypoints, not stop at each.
    Vec3 SeekVelocity(const Vec3& position, const Vec3& target, float maxSpeed);

    // Swings 'heading' towards 'desired' by at most maxRadians (both are length-1 directions). This is what stops the ship
    // from snapping round: the nose can only turn so fast.
    Vec3 TurnToward(const Vec3& heading, const Vec3& desired, float maxRadians);

    // Builds the rotation that makes a model's +z axis point along 'heading' (the ship's nose), keeping "up" sensible.
    Matrix4 RotationFromHeading(const Vec3& heading);

    // Before physics is applied, decide how to accelerate. Writes physics.acceleration.
    // 'avoidance' is optional: if given, its swerve is mixed into the goal velocity (the avoidance system fills it in first).
    void ComputeAcceleration(const TransformComponent& transform, PhysicsComponent& physics,
        SteeringComponent& steering, float deltaTime,
        const AvoidanceComponent* avoidance = nullptr);

    // After physics is applied, enforce the speed limit, then turn the nose towards where we're travelling.
    void ApplyLimitsAndHeading(TransformComponent& transform, PhysicsComponent& physics,
        SteeringComponent& steering, float deltaTime);
}