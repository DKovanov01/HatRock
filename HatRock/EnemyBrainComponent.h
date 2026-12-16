#pragma once
#include <Vector.h>

using namespace MATH;

// The enemy's decision making, a small state machine.
// Patrol: fly the figure-eight. Looking for the cargo ship.
// Chase: can see the cargo ship. Aim at where it !will! be (intercept), flying faster than on patrol.
// Search: just lost sight. Fly to where it was last seen; give up after a few seconds.
// Recover: just rammed it. Ignore it for a moment (so it doesn't ram it every frame), then resume the patrol.
enum class BrainState { Patrol, Chase, Search, Recover };

struct EnemyBrainComponent {
    // Params
    float sightRadius = 18.0f; // how far it can see (asteroids block the view). Was 35; about half now, so the cargo ship has room to slip away
    float chaseSpeed = 11.0f; // top speed while chasing (a bit faster than the cargo ship's 10, so a catch is possible)
    float loseTime = 4.0f; // seconds of searching before it gives up
    float ramDistance = 2.3f; // centres this close = a ram (two ships of radius 1, plus a little)
    float recoverTime = 4.0f; // seconds it ignores the cargo ship after a ram
    float maxLead = 6.0f; // never predict further ahead than this many seconds
    float replanTime = 0.4f; // while chasing round rocks, re-run A* this often

    // State
    BrainState state = BrainState::Patrol;
    Vec3  lastSeenPos = Vec3(0.0f, 0.0f, 0.0f);
    Vec3  lastSeenVel = Vec3(0.0f, 0.0f, 0.0f);
    float timeSinceSeen = 0.0f;
    float recoverLeft = 0.0f;
    float sinceReplan = 0.0f;
    Vec3  aimPoint = Vec3(0.0f, 0.0f, 0.0f); // where it is currently aiming (debug marker)
    int   rams = 0;
};