#pragma once
#include <vector>
#include <entt/entt.hpp>      // <-- use whatever include TransformSystem.h already uses for entt::registry
#include "TransformComponent.h"
#include "CollisionComponent.h"

// "These two entities are overlapping right now."
struct CollisionPair {
    entt::entity a;
    entt::entity b;
};

class CollisionSystem {
public:
    // Checks every entity that has a TransformComponent AND a CollisionComponent against every other one,
    // and returns the pairs that overlap this frame.
    // Call AFTER TransformSystem::Update (it reads positions and rotations, not model matrices).
    // This only DETECTS overlaps. It doesn't push anything apart yet; that's the next step.
    static std::vector<CollisionPair> Update(entt::registry& registry);
};