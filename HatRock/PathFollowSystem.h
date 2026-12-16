#pragma once
#include <entt/entt.hpp>

class PathFollowSystem {
public:
    // Call before AvoidanceSystem / SteeringSystem. Points the ship's steering at the current waypoint of its route.
    static void Update(entt::registry& registry);
};