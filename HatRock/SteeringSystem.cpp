#include "SteeringSystem.h"
#include "SteeringBehaviors.h"
#include "AvoidanceComponent.h"

void SteeringSystem::Update(entt::registry& registry, float deltaTime) {
    // Every entity that can be placed, can move, and has steering orders.
    auto view = registry.view<TransformComponent, PhysicsComponent, SteeringComponent>();
    for (auto entity : view) {
        // If this ship also has an AvoidanceComponent, hand it over so the swerve is mixed into the goal. (nullptr = no avoidance)
        const AvoidanceComponent* avoidance = registry.try_get<AvoidanceComponent>(entity);

        Steering::ComputeAcceleration(view.get<TransformComponent>(entity),
            view.get<PhysicsComponent>(entity),
            view.get<SteeringComponent>(entity), deltaTime, avoidance);
    }
}

void SteeringSystem::LateUpdate(entt::registry& registry, float deltaTime) {
    auto view = registry.view<TransformComponent, PhysicsComponent, SteeringComponent>();
    for (auto entity : view) {
        Steering::ApplyLimitsAndHeading(view.get<TransformComponent>(entity),
            view.get<PhysicsComponent>(entity),
            view.get<SteeringComponent>(entity), deltaTime);
    }
}