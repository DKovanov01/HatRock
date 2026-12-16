#pragma once
#include <entt/entt.hpp>
#include <Vector.h>
#include "TransformComponent.h"
#include "PhysicsComponent.h"

using namespace MATH;

struct PhysicsWorld {
    Vec3  gravity = Vec3(0.0f, 0.0f, 0.0f);   // was (0, -9.81, 0): there's no "down" in space so turn off for our purposes;
    bool  hasFloor = false; // was true
    float floorY = -3.0f; // ignored while hasFloor is false
};

class PhysicsSystem {
public:
    // Moves every entity that has BOTH a TransformComponent and a PhysicsComponent.
    // Call this before TransformSystem::Update, so the model matrices are built from the new positions.
    static void Update(entt::registry& registry, float deltaTime, const PhysicsWorld& world = PhysicsWorld());
};