#include "AvoidanceSystem.h"
#include "Avoidance.h"
#include "Collision.h"
#include "AITags.h"
#include "TransformComponent.h"
#include "PhysicsComponent.h"
#include "SteeringComponent.h"
#include "AvoidanceComponent.h"
#include "CollisionComponent.h"

void AvoidanceSystem::Update(entt::registry& registry, float deltaTime) {
    // Gather every asteroid as a simple "ball in the world" (centre + radius). Same world-space shape the
    // collision code uses, so avoidance and collision always agree on how big an asteroid is.
    std::vector<Avoidance::Obstacle> obstacles;
    auto asteroids = registry.view<AsteroidTag, TransformComponent, CollisionComponent>();
    for (auto entity : asteroids) {
        Collision::WorldShape world = Collision::ToWorld(asteroids.get<TransformComponent>(entity),
            asteroids.get<CollisionComponent>(entity));
        if (const Collision::WorldSphere* sphere = std::get_if<Collision::WorldSphere>(&world)) {
            Avoidance::Obstacle o;
            o.centre = sphere->centre;
            o.radius = sphere->radius;
            o.id = static_cast<uint32_t>(entt::to_integral(entity));
            obstacles.push_back(o);
        }
    }
    
    // Every ship that wants to avoid things looks ahead.
    auto agents = registry.view<TransformComponent, PhysicsComponent, SteeringComponent, AvoidanceComponent>();
    for (auto entity : agents) {
        const auto& transform = agents.get<TransformComponent>(entity);
        const auto& physics = agents.get<PhysicsComponent>(entity);
        const auto& steering = agents.get<SteeringComponent>(entity);
        auto& avoidance = agents.get<AvoidanceComponent>(entity);

        // "Which way am I trying to go?" is only used when the ship is almost stationary (it has no travel direction yet).
        const Vec3 towardTarget = steering.target - transform.position;
        Avoidance::Detect(avoidance, transform.position, physics.velocity,
            steering.hasTarget ? &towardTarget : nullptr, steering.maxAcceleration, deltaTime, obstacles);
    }
}