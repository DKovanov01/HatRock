#pragma once
#include <entt/entt.hpp> 
#include "NavGrid.h"

struct CargoEvents {
    bool startedEvading = false, safe = false, resumed = false, gaveUpWaiting = false, dodged = false, arrived = false;
};

class CargoBrainSystem {
public:
    // Call each frame before PathFollowSystem. Lets the cargo ship's brain decide (dodge/evade/wait/travel) and turns that into a route (PathComponent) or a "hold still" / "sidestep" order (SteeringComponent).
    static CargoEvents Update(entt::registry& registry, float deltaTime, const NavGrid& navGrid);
};