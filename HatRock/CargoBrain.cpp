#include "CargoBrain.h"
#include "AStar.h"
#include <VMath.h>
#include <cmath>
#include <algorithm>

namespace CargoBrain {

    static float PlanarDistance(const Vec3& a, const Vec3& b) {
        const float dx = a.x - b.x, dz = a.z - b.z;
        return std::sqrt(dx * dx + dz * dz);
    }

    static AStar::DangerZone MakeZone(const CargoBrainComponent& brain, const Input& in) {
        AStar::DangerZone zone;
        zone.centre = in.enemyPos + brain.leadTime * Vec3(in.enemyVel.x, 0.0f, in.enemyVel.z);   // where the enemy is HEADING
        zone.radius = in.enemySight + brain.safeMargin;
        zone.strength = brain.zoneStrength;
        return zone;
    }

    // Plan a route to the destination, avoiding the zone when there is one. Returns the route and how much of it is still inside the zone.
    static bool PlanToDestination(const CargoBrainComponent& brain, const Input& in, const AStar::DangerZone* zone,
        std::vector<Vec3>& route, float& exposure) {
        AStar::Result r = AStar::FindPath(*in.grid, in.pos, brain.destination, zone);
        if (!r.found) return false;
        route = r.path;
        exposure = zone ? AStar::ExposureLength(r.path, *zone) : 0.0f;
        return true;
    }

    Orders Think(CargoBrainComponent& brain, const Input& in) {
        Orders out;
        if (!brain.active || !in.grid) return out;

        brain.sinceReplan += in.deltaTime;
        brain.dodgeCool = std::max(0.0f, brain.dodgeCool - in.deltaTime);

        // Mission complete: the route to the destination has been flown.
        if (in.routeFinished && brain.state == CargoState::Travel) {
            brain.active = false;
            out.arrived = true;
            return out;
        }

        // Evasion switched off: forget any evading / waiting / dodging and just fly the route to the destination, enemy or no enemy.
        if (!brain.evasionEnabled && brain.state != CargoState::Travel) {
            brain.state = CargoState::Travel;
            brain.sinceReplan = 1.0e9f;                           // re-plan the plain route straight away
            out.newRoute = true;                                  // (an empty route for this frame: the real one follows next frame)
            return out;
        }

        const float enemyDistance = PlanarDistance(in.pos, in.enemyPos);
        brain.enemyKnown = brain.evasionEnabled && in.enemyActiveHunter && enemyDistance < brain.awareRadius;
        const AStar::DangerZone zone = MakeZone(brain, in);
        brain.zoneCentre = zone.centre;
        brain.zoneRadius = brain.enemyKnown ? zone.radius : 0.0f;
        const bool inZone = brain.enemyKnown && enemyDistance < zone.radius;

        // ------------------------------------------------------------------ DODGE (top priority)
        if (brain.state == CargoState::Dodge) {
            brain.dodgeLeft -= in.deltaTime;
            if (brain.dodgeLeft <= 0.0f) {
                brain.state = inZone ? CargoState::Evade : CargoState::Travel;
                brain.sinceReplan = 1.0e9f;
                brain.dodgeCool = brain.dodgeCooldown;
            }
            else {
                out.mode = Mode::Dodge;
                out.dodgeTarget = brain.dodgeTarget;
                return out;
            }
        }
        else if (brain.enemyKnown && brain.dodgeCool <= 0.0f && enemyDistance < brain.dodgeDistance) {
            // Is the enemy flying AT us? (its velocity points at our position)
            const float enemySpeed = std::sqrt(in.enemyVel.x * in.enemyVel.x + in.enemyVel.z * in.enemyVel.z);
            if (enemySpeed > 3.0f) {
                const Vec3 dir(in.enemyVel.x / enemySpeed, 0.0f, in.enemyVel.z / enemySpeed);
                const Vec3 toUs(in.pos.x - in.enemyPos.x, 0.0f, in.pos.z - in.enemyPos.z);
                const float along = (toUs.x * dir.x + toUs.z * dir.z) / std::max(enemyDistance, 1.0e-3f);   // 1 = dead ahead of it
                if (along > 0.8f) {
                    // Sidestep at right angles to its path: the enemy can only turn so fast, so it overshoots.
                    const Vec3 side(-dir.z, 0.0f, dir.x);
                    const float preferred = (in.vel.x * side.x + in.vel.z * side.z >= 0.0f) ? 1.0f : -1.0f;   // keep going the way we're already drifting
                    Vec3 best = in.pos; bool found = false;
                    for (int attempt = 0; attempt < 2 && !found; attempt++) {
                        const float s = (attempt == 0) ? preferred : -preferred;
                        const Vec3 candidate = in.pos + (s * brain.dodgeStep) * side + 2.0f * dir;   // a little along its direction too: out of the line
                        int ix, iz;
                        in.grid->WorldToCell(candidate, ix, iz);
                        if (!in.grid->IsBlocked(ix, iz) && in.grid->LineIsClear(in.pos, candidate)) { best = candidate; found = true; }
                    }
                    if (found) {
                        brain.state = CargoState::Dodge;
                        brain.dodgeLeft = brain.dodgeTime;
                        brain.dodgeTarget = best;
                        brain.dodges++;
                        out.mode = Mode::Dodge;
                        out.dodgeTarget = best;
                        out.dodged = true;
                        return out;
                    }
                }
            }
        }

        const bool replanDue = brain.sinceReplan >= brain.replanTime;

        switch (brain.state) {

            // ------------------------------------------------------------------ TRAVEL
        case CargoState::Travel:
            if (inZone) {                                         // trouble: priority is getting out of its range
                brain.state = CargoState::Evade;
                brain.safeTime = 0.0f;
                brain.sinceReplan = 1.0e9f;
                out.startedEvading = true;
                // fall through to the evade planning below
            }
            else {
                if (replanDue) {
                    brain.sinceReplan = 0.0f;
                    std::vector<Vec3> route; float exposure = 0.0f;
                    if (PlanToDestination(brain, in, brain.enemyKnown ? &zone : nullptr, route, exposure)) {
                        if (brain.enemyKnown && exposure > brain.maxExposure) {
                            brain.state = CargoState::Wait;       // the only way on goes through its range: hold still for now
                            brain.waitTime = 0.0f;
                            out.mode = Mode::Hold;
                            out.newRoute = true;                  // (an empty route: stop following the old one)
                            return out;
                        }
                        out.newRoute = true;
                        out.route = route;
                        out.routeEndsAtDestination = true;
                    }
                }
                return out;
            }
            [[fallthrough]];   // (deliberate: go straight on to plan the escape)

            // ------------------------------------------------------------------ EVADE
        case CargoState::Evade:
            if (!inZone) {
                brain.safeTime += in.deltaTime;
                if (brain.safeTime > 0.5f) {                      // clear of its range for a moment: stop and think
                    brain.state = CargoState::Wait;
                    brain.waitTime = 0.0f;
                    brain.sinceReplan = 1.0e9f;
                    out.safe = true;
                    out.mode = Mode::Hold;
                    out.newRoute = true;                          // stop following the exit route
                    return out;
                }
            }
            else {
                brain.safeTime = 0.0f;
            }
            if (replanDue || out.startedEvading) {
                brain.sinceReplan = 0.0f;
                AStar::Result exit = AStar::FindExit(*in.grid, in.pos, zone, 1.0f);
                out.newRoute = true;
                out.routeEndsAtDestination = false;
                if (exit.found && exit.path.size() > 1) {
                    out.route = exit.path;
                }
                else {                                          // nowhere to go: just run directly away from it
                    Vec3 away(in.pos.x - in.enemyPos.x, 0.0f, in.pos.z - in.enemyPos.z);
                    const float len = std::sqrt(away.x * away.x + away.z * away.z);
                    if (len > 1.0e-3f) away = (1.0f / len) * away; else away = Vec3(1.0f, 0.0f, 0.0f);
                    out.route = { in.pos, in.pos + 10.0f * away };
                }
            }
            return out;

            // ------------------------------------------------------------------ WAIT
        case CargoState::Wait:
            out.mode = Mode::Hold;
            brain.waitTime += in.deltaTime;
            if (inZone) {
                brain.state = CargoState::Evade;
                brain.safeTime = 0.0f;
                brain.sinceReplan = 1.0e9f;
                out.startedEvading = true;
                out.mode = Mode::KeepGoing;
                return out;
            }
            if (replanDue) {
                brain.sinceReplan = 0.0f;
                std::vector<Vec3> route; float exposure = 0.0f;
                const bool giveUp = brain.waitTime > brain.maxWait;
                if (PlanToDestination(brain, in, (brain.enemyKnown && !giveUp) ? &zone : nullptr, route, exposure)) {
                    if (!brain.enemyKnown || giveUp || exposure <= brain.maxExposure) {
                        brain.state = CargoState::Travel;
                        out.mode = Mode::KeepGoing;
                        out.newRoute = true;
                        out.route = route;
                        out.routeEndsAtDestination = true;
                        out.resumed = !giveUp;
                        out.gaveUpWaiting = giveUp;
                    }
                }
            }
            return out;

        case CargoState::Dodge:
            break;
        }
        return out;
    }

} // namespace CargoBrain