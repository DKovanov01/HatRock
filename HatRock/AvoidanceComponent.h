#pragma once
#include <cstdint>
#include <Vector.h>

using namespace MATH;

struct AvoidanceComponent {
    float agentRadius = 1.0f; // the ship's radius (match its collision sphere)
    float margin = 1.0f; // extra empty space to keep between the ship and any asteroid, on top of its radius.
    // A* uses this too, so its routes already keep this much room.
    
    float swerveZone = 0.5f; // the swerve only starts when the look-ahead line enters (swerveZone x margin) around the ship's radius.
    // Smaller than 1 on purpose: a planned route runs along the full-margin edge, and must not set off a swerve.
    
    float hardMargin = 0.7f; // the hard rule ("never move into a rock") only applies this close: a thin last-resort wall.
    float swerveResponse = 6.0f; // how quickly the swerve fades in / out (per second). Lower = smoother but slower to react.
    float lookAheadTime = 1.0f; // the main ray looks this many seconds ahead along the direction of travel...
    float minLookAhead = 6.0f; // but never less than this many units (so a slow ship still looks ahead a bit)
    float whiskerAngleDegrees = 40.0f;
    float whiskerLengthFactor = 0.4f; // whisker length as a fraction of the main ray
    float whiskerStrength = 0.25f; // how hard a whisker pushes the ship away from a rock beside it (the main ray pushes harder)
    float commitHold = 0.5f; // once a side is chosen, stick with it until the way has been clear for this many seconds



    // results filled in by the avoidance system every frame, initialized to 0 at the start
    static constexpr uint32_t NO_THREAT = 0xFFFFFFFFu;
    bool threatened = false; // is something in the way?
    uint32_t threatEntity = NO_THREAT; // the nearest asteroid in the way (the entity's number), for debugging
    Vec3 swerve = Vec3(0.0f, 0.0f, 0.0f); // which way and how hard to swerve, sideways. Length 0 to 1.
    // (several asteroids in the way add up, so squeezing between two aims for the middle)
    float urgency = 0.0f; // 0 = far away ... 1 = about to hit (the most urgent one)
    Vec3 probeEnd = Vec3(0.0f, 0.0f, 0.0f); // the far end of the look-ahead line - debugging
    Vec3 whiskerEndL = Vec3(0.0f, 0.0f, 0.0f); // far ends of the two whiskers - debugging
    Vec3 whiskerEndR = Vec3(0.0f, 0.0f, 0.0f);
    bool whiskerHitL = false; // is the left / right whisker touching an asteroid's zone?
    bool whiskerHitR = false;

    // The side chosen for going round the current obstacle: +1 = the ship's left, -1 = right, 0 = no choice made becayse the way is clear.
    int commitSide = 0;
    float clearTime = 0.0f; // how long the way has been clear (when it passes commitHold, the choice is forgotten)

    // The "hard rule" part: asteroids the ship is too close to move TOWARDS. Each entry is a unit vector pointing from the ship
    // at an asteroid; the ship's wanted velocity must never point into any of them (it can still slide along the rock).
    static constexpr int MAX_BLOCKS = 8;
    int  blockCount = 0;
    Vec3 blockNormal[MAX_BLOCKS];
    Vec3 restore = Vec3(0.0f, 0.0f, 0.0f); // extra push out, if the ship has already got inside an asteroid's safety zone

	// Helpers for the swerve and urgency, so the ship doesn't jitter left/right when an asteroid is dead ahead. It's an additional check along with hard rule & whiskers
    Vec3  smoothSwerve = Vec3(0.0f, 0.0f, 0.0f);
    float smoothUrgency = 0.0f;
    uint32_t lastThreatEntity = NO_THREAT;
    Vec3 lastEscape = Vec3(0.0f, 0.0f, 0.0f);
};