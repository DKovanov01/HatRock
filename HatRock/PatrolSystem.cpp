#include "PatrolSystem.h"
#include "Patrol.h"
#include "PatrolComponent.h"
#include "PathComponent.h"
#include "AStar.h"
#include "SteeringComponent.h"
#include "TransformComponent.h"

void PatrolSystem::Update(entt::registry& registry, float deltaTime, const NavGrid* navGrid) {
    auto view = registry.view<TransformComponent, SteeringComponent, PatrolComponent>();
    for (auto entity : view) {
        auto& patrol = view.get<PatrolComponent>(entity);
        auto& steering = view.get<SteeringComponent>(entity);
        const Vec3& position = view.get<TransformComponent>(entity).position;
        if (!patrol.active || patrol.waypoints.empty()) continue;      // (later: the enemy's brain switches this off while chasing)

        const bool changed = Patrol::Advance(patrol, position, deltaTime);

        steering.hasTarget = true;
        steering.arriveAtTarget = false;                // fly THROUGH waypoints, don't brake at each one
        steering.arrived = false;
        steering.maxSpeed = patrol.cruiseSpeed;

        PathComponent* route = registry.try_get<PathComponent>(entity);
        if (navGrid && route) {
            // Plan a fresh A* route to the current waypoint whenever it changes (or the first time).
            if (changed || (!route->hasPath && route->waypoints.empty())) {
                AStar::Result result = AStar::FindPath(*navGrid, position, patrol.waypoints[patrol.current]);
                if (result.found) {
                    route->waypoints = result.path;
                    route->current = (result.path.size() > 1) ? 1 : 0;
                    route->arriveAtEnd = false;         // a patrol never stops at the end of a leg
                    route->hasPath = true;
                    route->finished = false;
                }
                else {
                    route->hasPath = false;
                    route->waypoints.clear();
                }
            }
            if (route->hasPath) continue;               // PathFollowSystem aims the ship along the route
        }
        steering.target = patrol.waypoints[patrol.current];   // no grid / no route: aim straight at the waypoint
    }
}