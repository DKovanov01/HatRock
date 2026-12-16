#pragma once
#include <vector>
#include <Vector.h>
#include "PatrolComponent.h"
#include "Avoidance.h"

// A "pattern" is just a list of points. The ship flies through them in order, forever.
namespace Patrol {

    // count points evenly round a circle lying flat in the x-z plane.
    std::vector<Vec3> MakeCircle(const Vec3& centre, float radius, int count);

    // count points along a figure-eight lying flat in the x-z plane (halfWidth along x, halfDepth along z).
    // The two loops cross in the middle.
    std::vector<Vec3> MakeFigureEight(const Vec3& centre, float halfWidth, float halfDepth, int count);

    // Moves any waypoint that sits inside an asteroid (or too close to one) just outside it, so the circuit never asks
    // the ship to fly INTO a rock. 'clearance' = how much room to leave beyond the asteroid's surface.
    void SnapToFreeSpace(std::vector<Vec3>& waypoints, const std::vector<Avoidance::Obstacle>& obstacles, float clearance);

    // Call every frame with the ship's position. Moves on to the next waypoint when the ship reaches the current one
    // (or loses patience). Returns true if the waypoint changed.
    bool Advance(PatrolComponent& patrol, const Vec3& position, float deltaTime);
}