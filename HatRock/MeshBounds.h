#pragma once
#include <Vector.h>

using namespace MATH;

// Where a mesh really is, measured from its OBJ file.
// We need this so a wireframe sphere can be scaled to match a collision radius exactly instead of hoping the sphere model happens to be exactly 1 unit across.
struct MeshBounds {
    Vec3  centre = Vec3(0.0f, 0.0f, 0.0f);
    float radius = 1.0f;
};

// Reads an .obj file and measures it. Throws if the file can't be read or has no vertices.
MeshBounds ComputeObjBounds(const char* filename);