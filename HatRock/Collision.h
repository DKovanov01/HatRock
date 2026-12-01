#pragma once
#include <variant>
#include <Vector.h>
#include "TransformComponent.h"
#include "CollisionComponent.h"

// ============================================================================
// Pure collision maths. No EnTT, no Vulkan: it only knows about shapes and where they are.
// ============================================================================
namespace Collision {

    // The same four shapes, but now positioned in the WORLD (after applying the entity's position and rotation).
    // This is also what a future ray test would work on.
    struct WorldSphere { Vec3 centre; float radius = 0.0f; };
    struct WorldBox { Vec3 centre; Vec3 axis[3]; float half[3] = { 0.0f, 0.0f, 0.0f }; };   // axis[] = the box's 3 directions in the world
    struct WorldCapsule { Vec3 a; Vec3 b; float radius = 0.0f; };
    struct WorldCylinder { Vec3 a; Vec3 b; float radius = 0.0f; };

    using WorldShape = std::variant<WorldSphere, WorldBox, WorldCapsule, WorldCylinder>;

    // Local shape + entity transform -> world shape.
    WorldShape ToWorld(const TransformComponent& transform, const CollisionComponent& collider);

    // Do these two overlap? (Touching counts.) Works for ANY pair of the four shapes.
    bool Overlaps(const WorldShape& a, const WorldShape& b);

    // Convenience version that does the conversion for you.
    bool Overlaps(const TransformComponent& ta, const CollisionComponent& ca,
        const TransformComponent& tb, const CollisionComponent& cb);
}