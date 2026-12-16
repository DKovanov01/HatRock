#pragma once
#include <Vector.h>

using namespace MATH;

// Intercept: "don't fly at where the target is, fly at where it will be when I get there."
// We want a time t where the pursuer, flying straight at speed s, meets the target, which moves at constant velocity v:
// targetPos + v t - pursuerPos |  =  s t
// Squaring both sides gives an ordinary quadratic in t. Take the smallest positive solution.
namespace Intercept {

    // Returns true and fills 'point' (where to aim) and 'time' (how long until the meeting) if a meeting is possible.
    // Returns false (and aims straight at the target) if the target is too fast to ever be caught.
    bool Solve(const Vec3& pursuerPos, float pursuerSpeed, const Vec3& targetPos, const Vec3& targetVel,
        float maxLead, Vec3& point, float& time);
}