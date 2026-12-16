#pragma once
#include <Vector.h>
#include "EnemyBrainComponent.h"

using namespace MATH;

// The enemy's decision-making
// Each frame: "here's what I can see" -> "here's what I want to do".
namespace EnemyBrain {

    struct Input {
        Vec3  enemyPos;
        Vec3  cargoPos;
        Vec3  cargoVel;
        bool  canSee = false; // within sight range AND no asteroid in the way
        bool  cargoAlive = true; // false once the cargo ship is destroyed / delivered: nothing to chase
        float deltaTime = 0.016f;
    };

    struct Orders {
        bool patrolActive = true; // true: just fly the patrol
        Vec3 target; // when not patrolling: where to fly
        float speed = 7.0f; // top speed to use
        bool replan = false; // true when the system should run A* to 'target' (view is blocked / ASAP)
        // events, for the console messages
        bool spotted = false, lostSight = false, gaveUp = false, rammed = false, resumedPatrol = false;
    };

    Orders Think(EnemyBrainComponent& brain, const Input& in, float patrolSpeed);
}