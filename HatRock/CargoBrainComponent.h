#pragma once
#include <vector>
#include <Vector.h>

using namespace MATH;

// The cargo ship's "mind". Priorities, highest first:
// Dodge: the enemy is about to ram me -> sidestep.
// Evade: I'm inside the enemy's detection range -> get out of it by the shortest way.
// Wait: I'm safe, but the way to my destination would take me back into enemy range -> hold still until the way is clear.
// Travel: fly to my destination (a route that goes around the enemy's range when it can).
enum class CargoState { 
    Dodge, 
    Evade, 
    Wait, 
    Travel
};

struct CargoBrainComponent {
    bool active = false; // Final destination false until key G is presesd or another location is clicked with the mouse; Until then the ship just sits there
    bool evasionEnabled = false; // false: the cargo ship ignores the enemy completely (just flies its route). E toggles it.
    Vec3 destination = Vec3(0.0f, 0.0f, 0.0f);

    // Params
    float awareRadius = 32.0f; // how far away it can tell where the enemy is (basically a radar).
    // If it's smaller than the enemy's sight, cargo would only notice enemy once it was already seen.
    float safeMargin = 5.0f; // extra distance kept outside the enemy's sight radius
    float zoneStrength = 8.0f; // how much the planner dislikes the enemy's range (see AStar::DangerZone)
    float leadTime = 1.0f; // the enemy's range is centred where the enemy will be this many seconds from now
	float replanTime = 0.5f; // how often it re-routes (seconds). The route is still followed in between, but it may be out of date.
    float maxExposure = 1.0f; // a route with more than this much length inside the enemy's range is "not clear yet"
    float maxWait = 15.0f; // wait at most this long; then go anyway
    float dodgeDistance = 10.0f; // the enemy this close and aimed at us -> dodge
    float dodgeStep = 9.0f; // how far to sidestep
    float dodgeTime = 0.8f; // how long a dodge lasts
    float dodgeCooldown = 1.5f; // pause between dodges

    // State
    CargoState state = CargoState::Travel;
    float sinceReplan = 1.0e9f; // huge = plan on the next frame
    float waitTime = 0.0f;
    float safeTime = 0.0f; // how long we've been outside the enemy's range while evading
    float dodgeLeft = 0.0f;
    float dodgeCool = 0.0f;
    Vec3 dodgeTarget = Vec3(0.0f, 0.0f, 0.0f);
    bool enemyKnown = false; // (debug) is the enemy inside the radar radius?
    Vec3 zoneCentre = Vec3(0.0f, 0.0f, 0.0f); // (debug) the centre of the zone it is avoiding
    float zoneRadius = 0.0f;
    int  dodges = 0;
};