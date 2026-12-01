#include "TransformSystem.h"
#include "TransformComponent.h"
#include <MMath.h>

// Movement now lives in PhysicsSystem (which also does gravity). This system has ONE job: turn each entity's
// position + rotation into its modelMatrix. The old commented-out physics block was removed on purpose:
// leaving it active alongside PhysicsSystem would move everything twice per frame.
void TransformSystem::Update(entt::registry& registry, float deltaTime) {

    auto view = registry.view<TransformComponent>();

    for (auto entity : view) {
        auto& transform = view.get<TransformComponent>(entity);
        transform.modelMatrix = MMath::translate(transform.position) * transform.rotationMatrix;
    }
}