#include "CollisionSystem.h"
#include "Collision.h"
#include "AITags.h"

std::vector<CollisionPair> CollisionSystem::Update(entt::registry& registry) {
    // Step 1: work out where each collider is in the world, ONCE per entity (not once per pair).
    struct Item {
        entt::entity entity;
        bool isStatic;                    // NEW: true for things that never move (asteroids, goal)
        Collision::WorldShape shape;
    };
    std::vector<Item> items;

    auto view = registry.view<TransformComponent, CollisionComponent>();
    for (auto entity : view) {
        items.push_back(Item{
            entity,
            registry.all_of<StaticTag>(entity),          // (older EnTT versions call this registry.has<StaticTag>(entity))
            Collision::ToWorld(view.get<TransformComponent>(entity), view.get<CollisionComponent>(entity))
            });
    }

    // Step 2: test every pair exactly once.
    // NEW: skip pairs where BOTH things are static. 200 asteroids would otherwise mean ~20,000 pointless tests per frame,
    // since asteroids never move. Now only "ship vs anything" is tested.
    std::vector<CollisionPair> hits;
    for (size_t i = 0; i < items.size(); i++) {
        for (size_t j = i + 1; j < items.size(); j++) {
            if (items[i].isStatic && items[j].isStatic) continue;
            if (Collision::Overlaps(items[i].shape, items[j].shape)) {
                hits.push_back(CollisionPair{ items[i].entity, items[j].entity });
            }
        }
    }
    return hits;
}