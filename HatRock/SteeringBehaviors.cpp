#include "SteeringBehaviors.h"
#include <VMath.h>
#include "Avoidance.h"
#include <algorithm>
#include <cmath>
#include <MMath.h>

namespace Steering {

    Vec3 LimitLength(const Vec3& v, float maxLength) {
        const float length = VMath::mag(v);
        if (length > maxLength && length > 1.0e-6f) {
            return (maxLength / length) * v;
        }
        return v;
    }

    Vec3 ArriveVelocity(const Vec3& position, const Vec3& target,
        float maxSpeed, float maxAcceleration, float stopRadius) {
        const Vec3 toTarget = target - position;
        const float distance = VMath::mag(toTarget);
        if (distance <= stopRadius) {
            return Vec3(0.0f, 0.0f, 0.0f); // close enough - be stationary
        }
        // The fastest speed from which we can still stop in 'd' units when braking at 'a' is sqrt(2 * a * d).
        // We use 80% of our braking power as a safety margin, and aim to stop at the edge of the stop radius.
        const float brakingSpeed = std::sqrt(2.0f * maxAcceleration * 0.4f * (distance - stopRadius));
        const float speed = std::min(maxSpeed, brakingSpeed);
        return (speed / distance) * toTarget;                    // that speed, pointed at the target
    }

    Vec3 SeekVelocity(const Vec3& position, const Vec3& target, float maxSpeed) {
        const Vec3 toTarget = target - position;
        const float distance = VMath::mag(toTarget);
        if (distance < 1.0e-4f) return Vec3(0.0f, 0.0f, 0.0f);
        return (maxSpeed / distance) * toTarget;
    }

    Vec3 TurnToward(const Vec3& heading, const Vec3& desired, float maxRadians) {
        const float cosAngle = std::max(-1.0f, std::min(1.0f, VMath::dot(heading, desired)));
        const float angle = std::acos(cosAngle); // how far round we still have to go
        if (angle < 1.0e-5f || angle <= maxRadians) {
            return desired; // can finish the turn this frame
        }

        // The axis we spin around. If the target is exactly behind us any sideways axis will do.
        Vec3 axis = VMath::cross(heading, desired);
        if (VMath::mag(axis) < 1.0e-6f) {
            axis = VMath::cross(heading, Vec3(0.0f, 1.0f, 0.0f));
            if (VMath::mag(axis) < 1.0e-6f) {
                axis = VMath::cross(heading, Vec3(1.0f, 0.0f, 0.0f));
            }
        }
        axis = VMath::normalize(axis);

        // Rotate 'heading' about 'axis' by maxRadians (axis is perpendicular to heading, so this is the whole formula).
        const Vec3 turned = std::cos(maxRadians) * heading + std::sin(maxRadians) * VMath::cross(axis, heading);
        return VMath::normalize(turned);
    }

    Matrix4 RotationFromHeading(const Vec3& heading) {
        const Vec3 forward = heading;
        // "Up" is the world's up, unless we're flying nearly straight up or down (then up and forward line up and the maths breaks).
        Vec3 worldUp(0.0f, 1.0f, 0.0f);
        if (std::fabs(VMath::dot(forward, worldUp)) > 0.999f) {
            worldUp = Vec3(0.0f, 0.0f, 1.0f);
        }
        const Vec3 right = VMath::normalize(VMath::cross(worldUp, forward));
        const Vec3 up = VMath::cross(forward, right);

        // The model's x axis becomes 'right', y becomes 'up', z becomes 'forward' (each column is one of those).
        return Matrix4(right.x, right.y, right.z, 0.0f,
            up.x, up.y, up.z, 0.0f,
            forward.x, forward.y, forward.z, 0.0f,
            0.0f, 0.0f, 0.0f, 1.0f);
    }

    void ComputeAcceleration(const TransformComponent& transform, PhysicsComponent& physics,
        SteeringComponent& steering, float deltaTime, const AvoidanceComponent* avoidance) {
        // 1. What velocity do we want? (No orders = want to be stationary.)
        Vec3 desiredVelocity(0.0f, 0.0f, 0.0f);
        if (steering.hasTarget) {
            const float topSpeed = steering.maxSpeed * std::max(0.05f, std::min(1.0f, steering.speedScale));
            desiredVelocity = steering.arriveAtTarget
                ? ArriveVelocity(transform.position, steering.target,
                    topSpeed, steering.maxAcceleration, steering.stopRadius)
                : SeekVelocity(transform.position, steering.target, topSpeed);
        }

        // If something is in the way, mix the swerve into what we want to do.
        if (avoidance) {
            desiredVelocity = Avoidance::Combine(desiredVelocity, *avoidance, steering.maxSpeed);
        }

        // A ship locked to a plane never asks to go up or down.
        if (steering.lockToPlane) {
            desiredVelocity.y = 0.0f;
        }

        // 2. How hard must we accelerate to get there? "Change velocity by the whole difference, this frame", but never
        // harder than the engine allows. The limit is what makes the motion smooth instead of snapping.
        Vec3 acceleration(0.0f, 0.0f, 0.0f);
        if (deltaTime > 1.0e-5f) {
            acceleration = (1.0f / deltaTime) * (desiredVelocity - physics.velocity);
        }
        physics.acceleration = LimitLength(acceleration, steering.maxAcceleration);

        // 3. Have we arrived? (close, and nearly stopped)
        steering.arrived = steering.hasTarget && steering.arriveAtTarget
            && VMath::mag(steering.target - transform.position) <= steering.stopRadius + 0.5f
            && VMath::mag(physics.velocity) < 0.3f;
    }

    void ApplyLimitsAndHeading(TransformComponent& transform, PhysicsComponent& physics,
        SteeringComponent& steering, float deltaTime) {
        // Speed limit.
        physics.velocity = LimitLength(physics.velocity, steering.maxSpeed);

        // Flat world: pin the ship to its plane (and stop any up/down drift) so it can never leave it.
        if (steering.lockToPlane) {
            transform.position.y = steering.planeY;
            physics.velocity.y = 0.0f;
        }

        // Turn the nose towards the direction of travel (only when actually moving, otherwise velocity has no direction).
        const float speed = VMath::mag(physics.velocity);
        if (speed > 0.1f) {
            const Vec3 desiredHeading = (1.0f / speed) * physics.velocity;
            const float maxRadians = steering.maxTurnRateDegrees * DEGREES_TO_RADIANS * deltaTime;
            steering.heading = TurnToward(steering.heading, desiredHeading, maxRadians);
        }

        // Heading -> rotation matrix. The yaw offset corrects models whose nose isn't along +z.
        transform.rotationMatrix = RotationFromHeading(steering.heading)
            * MMath::rotate(steering.modelYawOffsetDegrees, Vec3(0.0f, 1.0f, 0.0f));
    }

} // namespace Steering