#include "EnemyBrain.h"
#include "Intercept.h"
#include <VMath.h>
#include <algorithm>
#include <cmath>

namespace EnemyBrain {

    static float PlanarDistance(const Vec3& a, const Vec3& b) {
        const float dx = a.x - b.x, dz = a.z - b.z;
        return std::sqrt(dx * dx + dz * dz);
    }

    Orders Think(EnemyBrainComponent& brain, const Input& in, float patrolSpeed) {
        Orders out;
        out.speed = patrolSpeed;
        out.target = in.enemyPos;
        brain.sinceReplan += in.deltaTime;

        const float distance = PlanarDistance(in.enemyPos, in.cargoPos);

        // Nothing to chase any more: patrol (and make sure the patrol restarts if we were doing something else).
        if (!in.cargoAlive) {
            if (brain.state != BrainState::Patrol) { out.resumedPatrol = true; brain.state = BrainState::Patrol; }
            return out;
        }

        switch (brain.state) {

        case BrainState::Patrol:
            out.patrolActive = true;
            if (in.canSee) {
                brain.state = BrainState::Chase;
                brain.timeSinceSeen = 0.0f;
                brain.sinceReplan = 1.0e9f;                     // plan straight away
                out.spotted = true;
            }
            break;

        case BrainState::Chase:
        case BrainState::Search: {
            out.patrolActive = false;
            out.speed = brain.chaseSpeed;

            if (in.canSee) {
                if (brain.state == BrainState::Search) { brain.state = BrainState::Chase; out.spotted = true; }
                brain.timeSinceSeen = 0.0f;
                brain.lastSeenPos = in.cargoPos;
                brain.lastSeenVel = in.cargoVel;

                // THE INTERCEPT: aim at where the cargo ship will be when we arrive.
                Vec3 aim; float t;
                Intercept::Solve(in.enemyPos, brain.chaseSpeed, in.cargoPos, in.cargoVel, brain.maxLead, aim, t);
                brain.aimPoint = aim;
                out.target = aim;
            }
            else {
                brain.timeSinceSeen += in.deltaTime;
                if (brain.state == BrainState::Chase) { brain.state = BrainState::Search; out.lostSight = true; }

                // Search: head for where it was last seen, drifting on in the direction it was going (but only for a couple of seconds).
                const float drift = std::min(brain.timeSinceSeen, 2.0f);
                brain.aimPoint = brain.lastSeenPos + drift * brain.lastSeenVel;
                out.target = brain.aimPoint;

                if (brain.timeSinceSeen > brain.loseTime || PlanarDistance(in.enemyPos, brain.lastSeenPos) < 4.0f) {
                    brain.state = BrainState::Patrol;           // give up
                    out.gaveUp = true;
                    out.resumedPatrol = true;
                    out.patrolActive = true;
                    out.speed = patrolSpeed;
                    break;
                }
            }

            // RAM: close enough that the two ships touch.
            if (distance < brain.ramDistance) {
                brain.state = BrainState::Recover;
                brain.recoverLeft = brain.recoverTime;
                brain.rams++;
                out.rammed = true;
                out.patrolActive = true;
                out.speed = patrolSpeed;
                out.resumedPatrol = true;
                break;
            }

            if (brain.sinceReplan >= brain.replanTime) { out.replan = true; brain.sinceReplan = 0.0f; }
            break;
        }

        case BrainState::Recover:
            out.patrolActive = true;
            brain.recoverLeft -= in.deltaTime;
            if (brain.recoverLeft <= 0.0f) brain.state = BrainState::Patrol;
            break;
        }
        return out;
    }

} // namespace EnemyBrain