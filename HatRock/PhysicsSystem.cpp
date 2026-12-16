#include "PhysicsSystem.h"

void PhysicsSystem::Update(entt::registry& registry, float deltaTime, const PhysicsWorld& world) {
    // "Give me every entity that can both be placed and move."
    auto view = registry.view<TransformComponent, PhysicsComponent>();

    for (auto entity : view) {
        auto& transform = view.get<TransformComponent>(entity);
        auto& physics = view.get<PhysicsComponent>(entity);

        // Total push this frame = your own acceleration + gravity (if this thing is affected by it).
        Vec3 totalAcceleration = physics.acceleration;
        if (physics.useGravity) {
            totalAcceleration += world.gravity;
        }

        // Speed changes first, then position moves using the new speed ("semi-implicit Euler").
        // It's a touch steadier than the other order, and costs nothing extra.
        physics.velocity += totalAcceleration * deltaTime;
        transform.position += physics.velocity * deltaTime;

        // TEMPORARY floor: stop at floorY. Delete this once real collision response exists.
        // (It only looks at the entity's origin, not the size of its collider.)
        if (world.hasFloor && transform.position.y < world.floorY) {
            transform.position.y = world.floorY;
            if (physics.velocity.y < 0.0f) {
                physics.velocity.y = 0.0f;
            }
        }
    }
}