#include "CollisionSystem.h"
#include "Collision.h"

std::vector<CollisionPair> CollisionSystem::Update(entt::registry& registry) {
    // Step 1: work out where each collider is in the world, ONCE per entity (not once per pair).
    struct Item {
        entt::entity entity;
        Collision::WorldShape shape;
    };
    std::vector<Item> items;

    auto view = registry.view<TransformComponent, CollisionComponent>();
    for (auto entity : view) {
        items.push_back(Item{
            entity,
            Collision::ToWorld(view.get<TransformComponent>(entity), view.get<CollisionComponent>(entity))
            });
    }

    // Step 2: test every pair exactly once (i against j, never j against i, never i against itself).
    // With a handful of entities this brute-force loop is fine. With hundreds you'd add a cheap "are they even
    // close?" check first (a "broad phase"); the pair test below stays the same.
    std::vector<CollisionPair> hits;
    for (size_t i = 0; i < items.size(); i++) {
        for (size_t j = i + 1; j < items.size(); j++) {
            if (Collision::Overlaps(items[i].shape, items[j].shape)) {
                hits.push_back(CollisionPair{ items[i].entity, items[j].entity });
            }
        }
    }
    return hits;
}