#include "Intercept.h"
#include <VMath.h>
#include <cmath>
#include <algorithm>

namespace Intercept {

    bool Solve(const Vec3& pursuerPos, float pursuerSpeed, const Vec3& targetPos, const Vec3& targetVel,
        float maxLead, Vec3& point, float& time) {
        // Flat world: ignore any up/down part.
        const Vec3 r(targetPos.x - pursuerPos.x, 0.0f, targetPos.z - pursuerPos.z); // from pursuer to target
        const Vec3 v(targetVel.x, 0.0f, targetVel.z);

        // (v.v - s^2) t^2 + 2 (r.v) t + r.r = 0
        const float a = VMath::dot(v, v) - pursuerSpeed * pursuerSpeed;
        const float b = 2.0f * VMath::dot(r, v);
        const float c = VMath::dot(r, r);

        float t = -1.0f;
        if (std::fabs(a) < 1.0e-5f) { // same speed: it becomes a straight line equation
            if (std::fabs(b) > 1.0e-6f) t = -c / b;
        }
        else {
            const float disc = b * b - 4.0f * a * c;
            if (disc >= 0.0f) {
                const float root = std::sqrt(disc);
                const float t1 = (-b - root) / (2.0f * a);
                const float t2 = (-b + root) / (2.0f * a);
                // the smallest POSITIVE one
                if (t1 > 0.0f && t2 > 0.0f) t = std::min(t1, t2);
                else t = std::max(t1, t2);
            }
        }

        if (t <= 0.0f || !std::isfinite(t)) { // no meeting possible: just aim at the target
            point = targetPos;
            time = 0.0f;
            return false;
        }
        t = std::min(t, maxLead); // don't trust a straight-line guess too far into the future
        point = targetPos + t * targetVel;
        point.y = targetPos.y;
        time = t;
        return true;
    }

} // namespace Intercept