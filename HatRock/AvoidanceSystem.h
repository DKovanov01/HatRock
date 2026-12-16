#pragma once
#include <entt/entt.hpp>      // <-- use whatever include your other systems use for entt::registry

class AvoidanceSystem {
public:
    // Call BEFORE SteeringSystem::Update. For every ship with an AvoidanceComponent it looks ahead along its path
    // and records which asteroids are in the way and which way to swerve.
    static void Update(entt::registry& registry, float deltaTime);
};