#pragma once
#include <Vector.h>

using namespace MATH;

// Everything the steering system needs to fly one ship. Put it on an entity that also has a
// TransformComponent and a PhysicsComponent, otherwise things break;
struct SteeringComponent {
    // Ships tasks AKA what it's doing/trying to do
    Vec3  target = Vec3(0.0f, 0.0f, 0.0f); // where it wants to go
    bool  hasTarget = false; // false = no orders: it just slows to a stop
    bool  arrived = false; // filled in by the system: close enough to the target and nearly stopped

    // Movement params;
    float maxSpeed = 10.0f; // units per second
    float speedScale = 1.0f; // 0..1: temporary slow-down (e.g. before a sharp corner). Set every frame by PathFollowSystem.
    float maxAcceleration = 8.0f; // how hard it can speed up or brake, units per second per second
    float maxTurnRateDegrees = 120.0f; // how fast the nose can swing round, degrees per second
    float stopRadius = 1.0f; // it counts as "arrived" when it's this close

    // Breaking;
    bool  arriveAtTarget = true; // true: brake and stop AT the target. false: fly through it at full speed (patrolling)

    // 2D world;
    bool  lockToPlane = false; // true: the ship can never leave the flat plane y = planeY
    float planeY = 0.0f;

	// Which way the nose points, this is to help us turn smoothly. The system updates it every frame, but you can set it to a starting direction.
    Vec3  heading = Vec3(0.0f, 0.0f, 1.0f); // always length 1. It turns smoothly towards the direction of travel.
    float modelYawOffsetDegrees = 0.0f; // if the 3D model's nose isn't along its own +z axis, correct it here
};