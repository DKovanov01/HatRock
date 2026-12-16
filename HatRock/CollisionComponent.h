#pragma once
#include <variant>
#include <Vector.h>

using namespace MATH;

// Every shape is described in the entity's local space: "relative to the entity's own origin, facing the same way
// as the entity". Better than the previous method Scott used that stored world pos, which only works if nothing moves. Entities move,
// so we keep the local description here and work out the world position each frame (see Collision.cpp).

struct SphereShape {
    float radius = 0.5f;
    Vec3  centre = Vec3(0.0f, 0.0f, 0.0f);
};

struct BoxShape {
    Vec3 halfExtents = Vec3(0.5f, 0.5f, 0.5f);
    Vec3 centre = Vec3(0.0f, 0.0f, 0.0f);
};

struct CapsuleShape {
    float radius = 0.5f;
    Vec3  capCentreA = Vec3(0.0f, -0.5f, 0.0f);
    Vec3  capCentreB = Vec3(0.0f, 0.5f, 0.0f);
};

struct CylinderShape {
    float radius = 0.5f;
    Vec3  capCentreA = Vec3(0.0f, -0.5f, 0.0f);
    Vec3  capCentreB = Vec3(0.0f, 0.5f, 0.0f);
};

// The component you attach to an entity. It holds one of the four shapes.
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