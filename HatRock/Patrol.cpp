#include "Patrol.h"
#include <VMath.h>
#include <cmath>

namespace Patrol {

    static const float TWO_PI = 6.28318530718f;

    std::vector<Vec3> MakeCircle(const Vec3& centre, float radius, int count) {
        std::vector<Vec3> points;
        for (int k = 0; k < count; k++) {
            const float angle = TWO_PI * static_cast<float>(k) / static_cast<float>(count);
            points.push_back(Vec3(centre.x + radius * std::cos(angle), centre.y, centre.z + radius * std::sin(angle)));
        }
        return points;
    }

    std::vector<Vec3> MakeFigureEight(const Vec3& centre, float halfWidth, float halfDepth, int count) {
        // x swings left-right once per lap, z swings forward-back TWICE per lap. Together that traces an "8".
        std::vector<Vec3> points;
        for (int k = 0; k < count; k++) {
            const float angle = TWO_PI * static_cast<float>(k) / static_cast<float>(count);
            points.push_back(Vec3(centre.x + halfWidth * std::sin(angle), centre.y, centre.z + halfDepth * std::sin(2.0f * angle)));
        }
        return points;
    }

    void SnapToFreeSpace(std::vector<Vec3>& waypoints, const std::vector<Avoidance::Obstacle>& obstacles, float clearance) {
        // Pushing a point out of one asteroid can push it into a neighbour, so repeat a few times until nothing moves.
        for (int pass = 0; pass < 12; pass++) {
            bool moved = false;
            for (Vec3& wp : waypoints) {
                for (const Avoidance::Obstacle& o : obstacles) {
                    const float needed = o.radius + clearance;
                    const Vec3 offset = wp - o.centre;
                    const float distance = VMath::mag(offset);
                    if (distance < needed) {
                        const Vec3 away = (distance > 1.0e-4f) ? (1.0f / distance) * offset : Vec3(1.0f, 0.0f, 0.0f);
                        wp = o.centre + (needed + 0.1f) * away;
                        moved = true;
                    }
                }
            }
            if (!moved) break;
        }
    }

    bool Advance(PatrolComponent& patrol, const Vec3& position, float deltaTime) {
        if (patrol.waypoints.empty()) return false;

        patrol.timeOnWaypoint += deltaTime;
        const float distance = VMath::mag(patrol.waypoints[patrol.current] - position);

        if (distance <= patrol.reachRadius || patrol.timeOnWaypoint > patrol.patience) {
            patrol.current++;
            if (patrol.current >= patrol.waypoints.size()) {
                patrol.current = 0; // end of the loop: back to the start
                patrol.lapsCompleted++;
            }
            patrol.timeOnWaypoint = 0.0f;
            return true;
        }
        return false;
    }

} // namespace Patrol