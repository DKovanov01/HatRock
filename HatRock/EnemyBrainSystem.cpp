#include "EnemyBrainSystem.h"
#include "EnemyBrain.h"
#include "EnemyBrainComponent.h"
#include "HealthComponent.h"
#include "PatrolComponent.h"
#include "PathComponent.h"
#include "SteeringComponent.h"
#include "PhysicsComponent.h"
#include "TransformComponent.h"
#include "AITags.h"
#include "AStar.h"
#include <VMath.h>

BrainEvents EnemyBrainSystem::Update(entt::registry& registry, float deltaTime, const NavGrid& navGrid) {
    BrainEvents events;

    // Find the cargo ship.
    entt::entity cargo = entt::null;
    for (auto entity : registry.view<CargoShipTag, TransformComponent, PhysicsComponent>()) { cargo = entity; break; }
    if (cargo == entt::null) return events;
    const Vec3 cargoPos = registry.get<TransformComponent>(cargo).position;
    const Vec3 cargoVel = registry.get<PhysicsComponent>(cargo).velocity;
    const HealthComponent* health = registry.try_get<HealthComponent>(cargo);
    const bool cargoAlive = !registry.all_of<MissionOverTag>(cargo) && (!health || health->hp > 0);

    auto view = registry.view<EnemyShipTag, TransformComponent, SteeringComponent, PatrolComponent, EnemyBrainComponent>();
    for (auto entity : view) {
        auto& brain = view.get<EnemyBrainComponent>(entity);
        auto& steering = view.get<SteeringComponent>(entity);
        auto& patrol = view.get<PatrolComponent>(entity);
        const Vec3 position = view.get<TransformComponent>(entity).position;
        PathComponent* route = registry.try_get<PathComponent>(entity);

        // Sight: close enough, and no asteroid between (a line that must not touch any rock; the ship's own clearance doesn't matter for seeing).
        const float dx = cargoPos.x - position.x, dz = cargoPos.z - position.z;
        const bool inRange = (dx * dx + dz * dz) < brain.sightRadius * brain.sightRadius;
        const bool canSee = inRange && navGrid.SegmentClear(position, cargoPos, 0.0f);

        EnemyBrain::Input in;
        in.enemyPos = position;  in.cargoPos = cargoPos;  in.cargoVel = cargoVel;
        in.canSee = canSee;      in.cargoAlive = cargoAlive;  in.deltaTime = deltaTime;
        const EnemyBrain::Orders orders = EnemyBrain::Think(brain, in, patrol.cruiseSpeed);

        events.spotted |= orders.spotted;
        events.lostSight |= orders.lostSight;
        events.gaveUp |= orders.gaveUp;
        events.rammed |= orders.rammed;

        if (orders.resumedPatrol && route) { // make the patrol plan a fresh A* route to its current waypoint
            route->hasPath = false;
            route->waypoints.clear();
        }

        patrol.active = orders.patrolActive;
        if (orders.patrolActive) continue; // the PatrolSystem does the rest

        // Chasing / searching => take over the steering 
        steering.hasTarget = true;
        steering.arriveAtTarget = false; // ramming: fly through the target
        steering.arrived = false;
        steering.maxSpeed = orders.speed;

        if (route && orders.replan) {
            if (navGrid.LineIsClear(position, orders.target)) {
                route->hasPath = false; // open space: fly straight at it
                route->waypoints.clear();
            }
            else {
                AStar::Result result = AStar::FindPath(navGrid, position, orders.target);
                if (result.found && result.path.size() > 1) {
                    route->waypoints = result.path;
                    route->current = 1;
                    route->arriveAtEnd = false;
                    route->hasPath = true;
                    route->finished = false;
                }
                else {
                    route->hasPath = false;
                    route->waypoints.clear();
                }
            }
        }
        if (route && route->hasPath && !route->waypoints.empty()) {
            route->waypoints.back() = orders.target; // the route's end follows the (moving) aim point
        }
        else {
            steering.target = orders.target; // straight at it
            steering.speedScale = 1.0f;
        }
    }
    return events;
}