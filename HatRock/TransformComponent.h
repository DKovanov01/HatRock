#pragma once
#include <Vector.h>
#include <Matrix.h>
#include <MMath.h>

using namespace MATH;

struct TransformComponent {
    Vec3 position = Vec3(0.0f, 0.0f, 0.0f);
    Matrix4 rotationMatrix;
    float scale = 1.0f; // Uniform scale (the same in x, y and z). Colliders are scaled by this too.
    Matrix4 modelMatrix;
};