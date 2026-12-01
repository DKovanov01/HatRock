#pragma once
#include <variant>
#include <Vector.h>

using namespace MATH;

// ============================================================================
// COLLIDER COMPONENT
//
// Plain data only: no OpenGL, no Vulkan, no vertices. (
//
// Every shape is described in the entity's LOCAL space: "relative to the entity's own origin, facing the same way
// as the entity". Your old shapes stored WORLD positions, which only works if nothing moves. Entities move,
// so we keep the local description here and work out the world position each frame (see Collision.cpp).
//
// The argument order of the Make...() helpers matches your old constructors (radius first for sphere/capsule/cylinder).
// Entity scale is not supported (your TransformComponent has none).
// ============================================================================

// A ball. 'centre' is an offset from the entity's origin.
struct SphereShape {
    float radius = 0.5f;
    Vec3  centre = Vec3(0.0f, 0.0f, 0.0f);
};

// A box that turns with the entity. 'halfExtents' = half the width, height and depth.
// (Your old Box also had its own Quaternion orientation. This one simply follows the entity's rotation.)
struct BoxShape {
    Vec3 halfExtents = Vec3(0.5f, 0.5f, 0.5f);
    Vec3 centre = Vec3(0.0f, 0.0f, 0.0f);
};

// A pill shape: a line segment with a ball-shaped thickness. A and B are the centres of the two end balls.
struct CapsuleShape {
    float radius = 0.5f;
    Vec3  capCentreA = Vec3(0.0f, -0.5f, 0.0f);
    Vec3  capCentreB = Vec3(0.0f, 0.5f, 0.0f);
};

// A can: like a capsule but with flat ends. A and B are the centres of the two flat end discs.
struct CylinderShape {
    float radius = 0.5f;
    Vec3  capCentreA = Vec3(0.0f, -0.5f, 0.0f);
    Vec3  capCentreB = Vec3(0.0f, 0.5f, 0.0f);
};

// The component you attach to an entity. It holds ONE of the four shapes.
// (std::variant = "one of these types, never more than one at once".)
struct CollisionComponent {
    std::variant<SphereShape, BoxShape, CapsuleShape, CylinderShape> shape;

    static CollisionComponent MakeSphere(float radius, Vec3 centre = Vec3(0.0f, 0.0f, 0.0f)) {
        CollisionComponent c; c.shape = SphereShape{ radius, centre }; return c;
    }
    static CollisionComponent MakeBox(Vec3 halfExtents, Vec3 centre = Vec3(0.0f, 0.0f, 0.0f)) {
        CollisionComponent c; c.shape = BoxShape{ halfExtents, centre }; return c;
    }
    static CollisionComponent MakeCapsule(float radius, Vec3 capCentreA, Vec3 capCentreB) {
        CollisionComponent c; c.shape = CapsuleShape{ radius, capCentreA, capCentreB }; return c;
    }
    static CollisionComponent MakeCylinder(float radius, Vec3 capCentreA, Vec3 capCentreB) {
        CollisionComponent c; c.shape = CylinderShape{ radius, capCentreA, capCentreB }; return c;
    }
};