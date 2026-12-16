#include "PathFollowSystem.h"
#include "PathComponent.h"
#include "SteeringComponent.h"
#include "TransformComponent.h"
#include <cmath>
#include <algorithm>

void PathFollowSystem::Update(entt::registry& registry) {
    auto view = registry.view<TransformComponent, SteeringComponent, PathComponent>();
    for (auto entity : view) {
        auto& path = view.get<PathComponent>(entity);
        auto& steering = view.get<SteeringComponent>(entity);
        const Vec3& position = view.get<TransformComponent>(entity).position;
        if (!path.hasPath || path.waypoints.empty()) continue;

        const size_t last = path.waypoints.size() - 1;

        // Middle waypoints: fly through them, and move on as soon as we're close.
        while (path.current < last) {
            const Vec3 offset = path.waypoints[path.current] - position;
            if (offset.x * offset.x + offset.z * offset.z > path.reachRadius * path.reachRadius) break;
            path.current++;
        }

        // Corners: a ship can only turn so hard, so before a sharp corner it eases off, then speeds up again after it.
        // (Without this it overshoots the corner and swings wide into the nearest asteroid, which then makes it brake hard.)
        steering.speedScale = 1.0f;
        if (path.current < last) {
            const Vec3 incoming = path.waypoints[path.current] - position;
            const Vec3 outgoing = path.waypoints[path.current + 1] - path.waypoints[path.current];
            const float inLen = std::sqrt(incoming.x * incoming.x + incoming.z * incoming.z);
            const float outLen = std::sqrt(outgoing.x * outgoing.x + outgoing.z * outgoing.z);
            if (inLen > 1.0e-3f && outLen > 1.0e-3f && inLen < path.cornerSlowDistance) {
                const float cosTurn = (incoming.x * outgoing.x + incoming.z * outgoing.z) / (inLen * outLen); // 1 = straight on, -1 = U-turn
                const float cornerSpeed = std::max(path.minCornerSpeed, 0.5f * (1.0f + cosTurn)); // fraction of top speed
                const float closeness = 1.0f - inLen / path.cornerSlowDistance; // 0 far ... 1 at the corner
                steering.speedScale = 1.0f - closeness * (1.0f - cornerSpeed);
            }
        }

        steering.target = path.waypoints[path.current];
        steering.hasTarget = true;
        if (path.current == last) {
            steering.arriveAtTarget = path.arriveAtEnd; // is final point, brake and stop on it (unless this route is part of a patrol)
            if (path.arriveAtEnd && steering.arrived) { path.finished = true; path.hasPath = false; }
        }
        else {
            steering.arriveAtTarget = false; // if not the end yet, don't slow down
        }
    }
}