#include "CargoBrainSystem.h"
#include "CargoBrain.h"
#include "CargoBrainComponent.h"
#include "EnemyBrainComponent.h"
#include "PathComponent.h"
#include "SteeringComponent.h"
#include "PhysicsComponent.h"
#include "TransformComponent.h"
#include "AITags.h"
#include <VMath.h>

CargoEvents CargoBrainSystem::Update(entt::registry& registry, float deltaTime, const NavGrid& navGrid) {
    CargoEvents events;

    // The enemy (if there is one): where it is, how it's moving, how far it can see.
    CargoBrain::Input in;
    in.enemyActiveHunter = false;
    in.enemySight = 18.0f;
    for (auto enemy : registry.view<EnemyShipTag, TransformComponent, PhysicsComponent, EnemyBrainComponent>()) {
        in.enemyPos = registry.get<TransformComponent>(enemy).position;
        in.enemyVel = registry.get<PhysicsComponent>(enemy).velocity;
        in.enemySight = registry.get<EnemyBrainComponent>(enemy).sightRadius;
        in.enemyActiveHunter = true;
        break;
    }

    auto view = registry.view<CargoShipTag, TransformComponent, PhysicsComponent, SteeringComponent, PathComponent, CargoBrainComponent>();
    for (auto entity : view) {
        auto& brain = view.get<CargoBrainComponent>(entity);
        auto& steering = view.get<SteeringComponent>(entity);
        auto& path = view.get<PathComponent>(entity);

        in.pos = view.get<TransformComponent>(entity).position;
        in.vel = view.get<PhysicsComponent>(entity).velocity;
        in.routeFinished = path.finished;
        in.deltaTime = deltaTime;
        in.grid = &navGrid;

        const CargoBrain::Orders orders = CargoBrain::Think(brain, in);

        events.startedEvading |= orders.startedEvading;
        events.safe |= orders.safe;
        events.resumed |= orders.resumed;
        events.gaveUpWaiting |= orders.gaveUpWaiting;
        events.dodged |= orders.dodged;
        events.arrived |= orders.arrived;

        if (!brain.active) continue;

        if (orders.newRoute) {
            if (orders.route.size() > 1) {
                path.waypoints = orders.route;
                path.current = 1;
                path.arriveAtEnd = orders.routeEndsAtDestination;
                path.hasPath = true;
                path.finished = false;
            }
            else {
                path.hasPath = false; // an empty route = stop following the old one
                path.waypoints.clear();
            }
        }

        switch (orders.mode) {
        case CargoBrain::Mode::Hold:
            path.hasPath = false;
            steering.hasTarget = true;
            steering.target = in.pos; // aim at where we are: brake to a stop
            steering.arriveAtTarget = true;
            steering.arrived = false;
            steering.speedScale = 1.0f;
            break;
        case CargoBrain::Mode::Dodge:
            path.hasPath = false;
            steering.hasTarget = true;
            steering.target = orders.dodgeTarget;
            steering.arriveAtTarget = false; // full speed sideways
            steering.arrived = false;
            steering.speedScale = 1.0f;
            break;
        case CargoBrain::Mode::KeepGoing:
            break; // PathFollowSystem keeps flying the current route
        }
    }
    return events;
}