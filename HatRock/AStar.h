#pragma once
#include <vector>
#include <Vector.h>
#include "NavGrid.h"

using namespace MATH;

// A* path finding on a NavGrid. Explores outwards from the start like a flood, but always expands the square with the lowest   f = g + h
// g = the cost of the best route found so far from the start to this square
// h = a guess of the cost still to go (straight-line distance to the goal; never too high, so the answer is the shortest)
// Moves: 8 directions (sideways cost 1, diagonal cost 1.414). A diagonal is not allowed to squeeze between two blocked squares.
namespace AStar {

    // A circular "keep out if you can" area: e.g. the enemy's detection range. Not a wall: a route may cross it, but pays extra,
    // and pays more the closer to the middle it gets. So routes go round it when they can, and leave it by the shortest way when they must start inside it.
    struct DangerZone {
        Vec3  centre;
        float radius = 0.0f;
        float strength = 8.0f; // how many times more expensive the very middle is (1 + strength). 0 = no penalty.
    };

    // How much of the route (in world units of length) lies inside the zone.
    float ExposureLength(const std::vector<Vec3>& path, const DangerZone& zone);

    struct Result {
        bool  found = false;
        std::vector<Vec3> rawPath; // every grid square on the route 
        std::vector<Vec3> path; // the same route with unnecessary corners removed
        int   nodesExpanded = 0; // how much work the search did
        float length = 0.0f; // length of 'path'
    };

    Result FindPath(const NavGrid& grid, const Vec3& start, const Vec3& goal, const DangerZone* zone = nullptr);

    // The cheapest route from start to the nearest spot at least extraOutside beyond the zone's edge.
    Result FindExit(const NavGrid& grid, const Vec3& start, const DangerZone& zone, float extraOutside = 1.0f);

    // From each point, jump to the fartherst later point that can be reached in a straight, clear line.
    std::vector<Vec3> Smooth(const NavGrid& grid, const std::vector<Vec3>& path, const DangerZone* zone = nullptr);
}