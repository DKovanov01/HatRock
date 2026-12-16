#pragma once
#include <vector>
#include <cstddef>
#include <Vector.h>

using namespace MATH;

// A loop of waypoints for a ship to fly round and round: "pattern movement".
struct PatrolComponent {
    std::vector<Vec3> waypoints; // the circuit, in order. After the last one it goes back to the first.
    size_t current = 0; // which waypoint it's flying towards right now
    float reachRadius = 4.0f; // a waypoint counts as reached when the ship is this close (it flies THROUGH, no stopping)
    float patience = 25.0f; // if a waypoint hasn't been reached after this many seconds (blocked?), give up and move on
    float cruiseSpeed = 7.0f; // patrol speed (units per second); chasing will be faster
    bool active = true; // later, the enemy's brain switches this off while it chases

    float timeOnWaypoint = 0.0f; // (filled in) seconds spent flying towards the current waypoint
    int lapsCompleted = 0; // (filled in) how many full circuits so far
};