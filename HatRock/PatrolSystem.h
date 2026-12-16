#pragma once
#include <entt/entt.hpp>      // <-- use whatever include your other systems use for entt::registry
#include "NavGrid.h"

class PatrolSystem {
public:
    // Call BEFORE SteeringSystem::Update. For every ship with a PatrolComponent: moves on to the next waypoint when the
    // current one is reached, then writes that waypoint into the ship's SteeringComponent as its target.
    //   navGrid (optional): if given, a patrolling ship that also has a PathComponent gets an A* route to each waypoint, so it
    //   flies AROUND asteroids that sit between waypoints instead of bumping into them and wiggling past.
    static void Update(entt::registry& registry, float deltaTime, const NavGrid* navGrid = nullptr);
};