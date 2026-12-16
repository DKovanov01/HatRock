#pragma once
#include <vector>
#include <cstddef>
#include <Vector.h>

using namespace MATH;

// A route for a ship to follow, point by point. Made by A*; followed by PathFollowSystem.
struct PathComponent {
    std::vector<Vec3> waypoints;
    size_t current = 0; // which waypoint it's flying to
    float reachRadius = 3.0f; // a middle waypoint counts as reached within this distance (the ship flies THROUGH it)
    float cornerSlowDistance = 10.0f; // start easing off this far before a corner
    float minCornerSpeed = 0.4f; // never slower than this fraction of top speed, even for a U-turn
    bool arriveAtEnd = true; // true: brake and stop on the last waypoint (cargo). false: fly through it (patrols)
    bool hasPath = false; // false = no route, the system leaves the ship alone
    bool finished = false; // set when the final waypoint is reached
    int nodesExpanded = 0; // how much work A* did for this route
    float length = 0.0f; // route length
};