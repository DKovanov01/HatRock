#include "Avoidance.h"
#include <VMath.h>
#include <algorithm>
#include <cmath>

namespace Avoidance {

    namespace {
        // A direction at right angles to d. Used when an asteroid is in front and "which side?" has no natural answer.
        Vec3 SidewaysFrom(const Vec3& d) {
            Vec3 s = VMath::cross(d, Vec3(0.0f, 1.0f, 0.0f));
            if (VMath::mag(s) < 1.0e-3f) {
                s = VMath::cross(d, Vec3(1.0f, 0.0f, 0.0f));
            }
            return VMath::normalize(s);
        }

        bool SidewaysPart(const Vec3& v, const Vec3& d, Vec3& out) {
            const Vec3 s = v - VMath::dot(v, d) * d;
            const float length = VMath::mag(s);
            if (length < 1.0e-3f) return false;
            out = (1.0f / length) * s;
            return true;
        }

    }

    void Detect(AvoidanceComponent& a, const Vec3& position, const Vec3& velocity,
        const Vec3* towardTarget, float maxAcceleration, float deltaTime, const std::vector<Obstacle>& obstacles) {
        // ! Hard Rule !
        // For every asteroid the ship is close to: if it is already inside the safety zone (asteroid + ship + margin), or it is
        // closing in so fast that it will need all of its braking distance to stop at the edge, then the ship must not ask to move
        // any further into that asteroid. (The swerve below is a gentle push; this is the wall. A push alone can lose a tug of war
        // with the goal when the goal is on the far side of a rock, and the ship creeps into it.)
        a.blockCount = 0;
        a.restore = Vec3(0.0f, 0.0f, 0.0f);
        const float brakePower = 2.0f * 0.8f * std::max(maxAcceleration, 0.1f);   // 80% of braking power, as in Arrive
        for (size_t i = 0; i < obstacles.size(); i++) {
            const Obstacle& o = obstacles[i];
            const float inflated = o.radius + a.agentRadius + a.hardMargin;        // the thin wall, NOT the full comfort margin
            const Vec3 toCentre = o.centre - position;
            const float distance = VMath::mag(toCentre);
            if (distance < 1.0e-4f) continue;
            const Vec3 n = (1.0f / distance) * toCentre;                           // unit vector from the ship towards the asteroid
            const float closing = std::max(0.0f, VMath::dot(velocity, n));         // how fast we're moving towards it
            const float brakingDistance = closing * closing / brakePower;          // how far we need to stop that
            if (distance < inflated + brakingDistance) {
                if (a.blockCount < AvoidanceComponent::MAX_BLOCKS) {
                    a.blockNormal[a.blockCount++] = n;
                }
                if (distance < inflated) {                                         // already inside the zone: push back out
                    a.restore = a.restore - (inflated - distance) * n;
                }
            }
        }

        a.threatened = false;
        a.threatEntity = AvoidanceComponent::NO_THREAT;
        a.probeEnd = position;
        const float blend = std::min(1.0f, a.swerveResponse * std::max(deltaTime, 0.0f)); // how far to move towards this frame's answer
        auto settle = [&](const Vec3& rawSwerve, float rawUrgency) { // ease the smoothed swerve towards the raw one
            a.smoothSwerve = a.smoothSwerve + blend * (rawSwerve - a.smoothSwerve);
            a.smoothUrgency = a.smoothUrgency + blend * (rawUrgency - a.smoothUrgency);
            a.swerve = a.smoothSwerve;
            a.urgency = a.smoothUrgency;
            };

        // 1. Which way are we looking? Along our velocity; if we're (nearly) stationary, towards where we want to go.
        const float speed = VMath::mag(velocity);
        Vec3 d;
        if (speed > 0.5f) {
            d = (1.0f / speed) * velocity;
        }
        else if (towardTarget && VMath::mag(*towardTarget) > 1.0e-3f) {
            d = VMath::normalize(*towardTarget);
        }
        else {
            a.lastThreatEntity = AvoidanceComponent::NO_THREAT;
            settle(Vec3(0.0f, 0.0f, 0.0f), 0.0f);
            return; // no direction, nothing to look along
        }

        // 2. Three feelers: a long one straight ahead, and two shorter "whiskers" angled out to either side.
        // main ray: "something is in my way" -> swerve, and (once) choose which side to go round
        // left whisker: "something is close on my left" -> push right
        // right whisker: "something is close on my right" -> push left
        const Vec3 left = VMath::normalize(VMath::cross(Vec3(0.0f, 1.0f, 0.0f), d));   // unit vector to the ship's left, flat in the plane
        const float angle = a.whiskerAngleDegrees * 0.01745329f;
        const Vec3 dirLeft = std::cos(angle) * d + std::sin(angle) * left;
        const Vec3 dirRight = std::cos(angle) * d - std::sin(angle) * left;

        const float lookAhead = a.minLookAhead + speed * a.lookAheadTime;
        const float whiskerLength = a.whiskerLengthFactor * lookAhead;
        a.probeEnd = position + lookAhead * d;
        a.whiskerEndL = position + whiskerLength * dirLeft;
        a.whiskerEndR = position + whiskerLength * dirRight;
        a.whiskerHitL = a.whiskerHitR = false;

        const float swerveInflate = a.agentRadius + a.swerveZone * a.margin;     // swerve zone, smaller than the planner's

        // Does the segment (start, direction, length) pass through this asteroid's inflated ball? If so: how far along does it enter,
        // and which side of the line is the centre on (positive = to the left of the segment's direction 'dir')?
        auto probe = [&](const Vec3& dir, float length, const Obstacle& o, float& entry, float& sideDist) -> bool {
            const float inflated = o.radius + swerveInflate;
            const Vec3 toCentre = o.centre - position;
            const float along = VMath::dot(toCentre, dir);
            if (along < 0.0f) return false;
            const float sidewaysSq = VMath::dot(toCentre, toCentre) - along * along;
            if (sidewaysSq >= inflated * inflated) return false;
            entry = std::max(0.0f, along - std::sqrt(inflated * inflated - sidewaysSq));
            if (entry > length) return false;
            const Vec3 leftOfDir = VMath::normalize(VMath::cross(Vec3(0.0f, 1.0f, 0.0f), dir));
            sideDist = VMath::dot(toCentre, leftOfDir);
            return true;
            };

        // 3a. Whiskers. Each one finds its nearest hit.
        float whiskerLeftEntry = 1.0e30f, whiskerRightEntry = 1.0e30f;
        for (size_t i = 0; i < obstacles.size(); i++) {
            float entry, side;
            if (probe(dirLeft, whiskerLength, obstacles[i], entry, side)) { a.whiskerHitL = true; whiskerLeftEntry = std::min(whiskerLeftEntry, entry); }
            if (probe(dirRight, whiskerLength, obstacles[i], entry, side)) { a.whiskerHitR = true; whiskerRightEntry = std::min(whiskerRightEntry, entry); }
        }

        // 3b. Main ray: check every asteroid it passes through, each adds a push away from itself.
        float nearestEntry = lookAhead;
        uint32_t nearestId = AvoidanceComponent::NO_THREAT;
        Vec3  total(0.0f, 0.0f, 0.0f);
        float maxUrgency = 0.0f;
        bool  mainHit = false;
        float leftBias = 0.0f; // sum of "natural" escape directions along 'left' (>0: rocks are mostly on our right)

        struct Hit { size_t index; float entry; float depth; Vec3 natural; float side; };
        Hit hits[16]; int hitCount = 0;
        for (size_t i = 0; i < obstacles.size(); i++) {
            float entry, sideDist;
            if (!probe(d, lookAhead, obstacles[i], entry, sideDist)) continue;
            const Obstacle& o = obstacles[i];
            const float inflated = o.radius + swerveInflate;
            const Vec3 toCentre = o.centre - position;
            const float along = VMath::dot(toCentre, d);
            const float sideways = std::sqrt(std::max(0.0f, VMath::dot(toCentre, toCentre) - along * along));
            Vec3 natural;
            if (!SidewaysPart((along * d) - toCentre, d, natural)) natural = SidewaysFrom(d); // dead centre: no natural side
            mainHit = true;
            if (hitCount < 16) hits[hitCount++] = { i, entry, std::max(0.0f, std::min(1.0f, (inflated - sideways) / inflated)), natural, sideDist };
            if (entry < nearestEntry || nearestId == AvoidanceComponent::NO_THREAT) { nearestEntry = entry; nearestId = o.id; }
            leftBias += VMath::dot(natural, left) * (1.0f - entry / lookAhead);
        }

        // 3c. Commit. The first time the main ray is blocked, choose a side (left = +1, right = -1) and STICK with it until the
        // way has been clear for a moment. Re-deciding every frame is exactly what makes a ship dither in front of a rock.
        if (mainHit && a.commitSide == 0) {
            if (a.whiskerHitL && !a.whiskerHitR)      a.commitSide = -1; // something on the left, free on the right: go right
            else if (a.whiskerHitR && !a.whiskerHitL) a.commitSide = +1;
            else if (a.whiskerHitL && a.whiskerHitR)  a.commitSide = (whiskerLeftEntry > whiskerRightEntry) ? +1 : -1; // boxed in: the roomier side
            else                                      a.commitSide = (leftBias >= 0.0f) ? +1 : -1; // open: the natural side
        }
        
        // Is the way clear? After 'commitHold' seconds of that, forget the choice.
        if (!mainHit && !a.whiskerHitL && !a.whiskerHitR) {
            a.clearTime += std::max(deltaTime, 0.0f);
            if (a.clearTime > a.commitHold) a.commitSide = 0;
        }
        else {
            a.clearTime = 0.0f;
        }

        // Main-ray pushes: every blocking rock pushes us to the COMMITTED side (so they all agree), harder when closer / more head-on.
        for (int k = 0; k < hitCount; k++) {
            const float urgency = std::max(0.0f, std::min(1.0f, 1.0f - hits[k].entry / lookAhead));
            const float strength = urgency * std::min(1.0f, 0.25f + hits[k].depth);
            total = total + (strength * static_cast<float>(a.commitSide)) * left;
            maxUrgency = std::max(maxUrgency, urgency);
        }

        // Whisker pushes: away from whichever side has a rock close by. They are gentler than the main push, and when both sides
        // are blocked they cancel, so the ship holds the middle of a gap instead of bouncing between the walls.
        const float whiskerStrength = a.whiskerStrength;
        if (a.whiskerHitL) {
            const float u = std::max(0.0f, 1.0f - whiskerLeftEntry / std::max(whiskerLength, 1.0e-3f));
            total = total - (whiskerStrength * u) * left;
            maxUrgency = std::max(maxUrgency, 0.6f * u);
        }
        if (a.whiskerHitR) {
            const float u = std::max(0.0f, 1.0f - whiskerRightEntry / std::max(whiskerLength, 1.0e-3f));
            total = total + (whiskerStrength * u) * left;
            maxUrgency = std::max(maxUrgency, 0.6f * u);
        }

        // 4. Cap the combined swerve at length 1.
        const float totalLength = VMath::mag(total);
        if (totalLength > 1.0f) total = (1.0f / totalLength) * total;

        if (!mainHit && !a.whiskerHitL && !a.whiskerHitR) {
            a.lastThreatEntity = AvoidanceComponent::NO_THREAT;
            settle(Vec3(0.0f, 0.0f, 0.0f), 0.0f); // all clear: let the swerve fade out gently
            return;
        }

        a.threatened = mainHit; // (the orange debug cage means "the main ray is blocked")
        a.threatEntity = nearestId;
        settle(total, maxUrgency);
        a.lastThreatEntity = nearestId;
    }

    Vec3 Combine(const Vec3& goalVelocity, const AvoidanceComponent& a, float maxSpeed) {
        Vec3 v = goalVelocity;

        // 1. The gentle part: bend the direction of travel towards the swerve, but KEEP (almost all of) the speed.
        // (The old version also cut the speed by up to half whenever a rock was near: that is what made ships crawl past asteroids.)
        const float swerveLength = VMath::mag(a.swerve);
        if (swerveLength > 1.0e-4f) {
            const float goalSpeed = VMath::mag(goalVelocity);
            const Vec3 mixed = goalVelocity + maxSpeed * a.swerve;
            const float mixedLength = VMath::mag(mixed);
            if (mixedLength > 1.0e-6f) {
                v = (goalSpeed * (1.0f - 0.2f * a.urgency) / mixedLength) * mixed;
            }
        }

        // 2. If the ship has got inside an asteroid's safety zone, add a push back out (stronger the deeper it is, but not violent).
        const float restoreLength = VMath::mag(a.restore);
        if (restoreLength > 1.0e-6f) {
            const float push = std::min(2.0f * restoreLength, 0.5f * maxSpeed);
            v = v + (push / restoreLength) * a.restore;
        }

        // 3. The hard rule: remove any part of the wanted velocity that points INTO a nearby asteroid. What's left slides along it.
        // Two passes so two nearby asteroids (a gap between them) both get respected.
        for (int pass = 0; pass < 2; pass++) {
            for (int i = 0; i < a.blockCount; i++) {
                const float into = VMath::dot(v, a.blockNormal[i]);
                if (into > 0.0f) {
                    v = v - into * a.blockNormal[i];
                }
            }
        }

        const float length = VMath::mag(v);
        if (length > maxSpeed && length > 1.0e-6f) v = (maxSpeed / length) * v;
        return v;
    }

} // namespace Avoidance