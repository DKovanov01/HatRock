#pragma once
#include <entt/entt.hpp>      // <-- use whatever include TransformSystem.h already uses for entt::registry
#include <Vector.h>
#include "TransformComponent.h"
#include "PhysicsComponent.h"

using namespace MATH;

// The "rules of the world" for physics. Defaults are fine to start with.
struct PhysicsWorld {
    Vec3  gravity  = Vec3(0.0f, -9.81f, 0.0f);   // units per second squared, pointing down
    bool  hasFloor = true;                        // TEMPORARY stand-in so falling things don't drop forever
    float floorY   = -3.0f;                       // the invisible floor's height
};

class PhysicsSystem {
public:
    // Moves every entity that has BOTH a TransformComponent and a PhysicsComponent.
    // Call this BEFORE TransformSystem::Update, so the model matrices are built from the new positions.
    static void Update(entt::registry& registry, float deltaTime, const PhysicsWorld& world = PhysicsWorld());
};