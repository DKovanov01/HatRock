#include "AsteroidField.h"
#include <VMath.h>
#include <random>

std::vector<AsteroidSpec> GenerateAsteroidField(const FieldConfig& cfg) {
    std::mt19937 rng(cfg.seed); // a random number generator that starts from the seed
    std::uniform_real_distribution<float> unit(0.0f, 1.0f);
    auto range = [&](float lo, float hi) { return lo + (hi - lo) * unit(rng); };

    std::vector<AsteroidSpec> placed;
    placed.reserve(cfg.count);
    const int attemptsPerAsteroid = 200;                     // give up on one asteroid after this many bad guesses

    for (int i = 0; i < cfg.count; i++) {
        for (int attempt = 0; attempt < attemptsPerAsteroid; attempt++) {
            // Squaring the random number makes small asteroids common and big ones rare.
            const float u = unit(rng);
            const float radius = cfg.minRadius + (cfg.maxRadius - cfg.minRadius) * u * u;

            // Pick x, y, z on separate lines so the order of random numbers is the same on every compiler.
            const float x = range(-cfg.halfExtents.x, cfg.halfExtents.x);
            const float y = range(-cfg.halfExtents.y, cfg.halfExtents.y);
            const float z = range(-cfg.halfExtents.z, cfg.halfExtents.z);
            const Vec3 pos(x, y, z);

            // Too close to a spot that must stay empty.
            bool ok = true;
            for (const Vec3& spot : cfg.keepClear) {
                const Vec3 d = pos - spot;
                const float r = radius + cfg.clearRadius;
                if (VMath::dot(d, d) < r * r) { ok = false; break; }
            }
            if (!ok) continue;

            // Overlapping (or too near) an asteroid that's already placed.
            for (const AsteroidSpec& other : placed) {
                const Vec3 d = pos - other.position;
                const float r = radius + other.radius + cfg.minGap;
                if (VMath::dot(d, d) < r * r) { ok = false; break; }
            }
            if (!ok) continue;

            AsteroidSpec spec;
            spec.position = pos;
            spec.radius = radius;
            placed.push_back(spec);
            break; // this asteroid is done, on to the next
        }
    }
    return placed;
}