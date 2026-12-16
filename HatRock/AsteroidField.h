#pragma once
#include <vector>
#include <Vector.h>

using namespace MATH;

// One asteroid: where it is and how big.
struct AsteroidSpec {
    Vec3  position;
    float radius = 1.0f;
};

struct FieldConfig {
    Vec3  halfExtents = Vec3(50.0f, 0.0f, 30.0f);  // half-sizes in x, y, z. y = 0 makes the field FLAT: everything sits at y = 0.
    
    // 100 long (x) by 60 wide (z), flat, viewed from above.
    int   count = 90; // how many asteroids to *try* to place (max)
    float minRadius = 1.5f;
    float maxRadius = 5.0f;
    float minGap = 8.0f; // empty space kept between any two asteroid surfaces.
    
    unsigned int seed = 2023; // same seed = the exact same field every run

    std::vector<Vec3> keepClear; // spots that must stay empty (start, goal, enemy start, ...)
    float clearRadius = 8.0f; // how much empty space to keep around each of those spots
};

// Scatters asteroids at random without overlapping each other, the keep-clear spots, or leaving less than minGap between them.
// May return fewer than config.count if the space gets too crowded.
std::vector<AsteroidSpec> GenerateAsteroidField(const FieldConfig& config);