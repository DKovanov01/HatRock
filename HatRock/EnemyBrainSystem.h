#pragma once
#include <entt/entt.hpp> 
#include "NavGrid.h"

// What happened this frame (so the scene can print messages).
struct BrainEvents {
    bool spotted = false, lostSight = false, gaveUp = false, rammed = false;
};

class EnemyBrainSystem {
public:
    // Call !first! each frame (before PatrolSystem). Works out whether the enemy can see the cargo ship, lets the brain decide,
    // and turns the decision into orders: patrol on/off, where to aim, how fast, and an A* route round rocks when the view is blocked.
    static BrainEvents Update(entt::registry& registry, float deltaTime, const NavGrid& navGrid);
};