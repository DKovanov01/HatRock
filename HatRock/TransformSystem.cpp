#include "TransformSystem.h"
#include "TransformComponent.h"
#include <MMath.h>

// One job: turn each entity's position + rotation + scale into its modelMatrix.
// Movement lives in PhysicsSystem. Read the product right to left: scale it, turn it, then move it.
void TransformSystem::Update(entt::registry& registry, float deltaTime) {

    auto view = registry.view<TransformComponent>();

    for (auto entity : view) {
        auto& transform = view.get<TransformComponent>(entity);
        transform.modelMatrix = MMath::translate(transform.position) * transform.rotationMatrix * MMath::scale(transform.scale, transform.scale, transform.scale);
    }
}