#pragma once
#include <entt/entt.hpp>

class SteeringSystem {
public:
    // Call before PhysicsSystem::Update - decides how every steered ship should accelerate.
    static void Update(entt::registry& registry, float deltaTime);

    // Call after PhysicsSystem::Update - speed limit, then turn the nose towards the direction of travel.
    static void LateUpdate(entt::registry& registry, float deltaTime);
};