#pragma once
#include <Vector.h>

using namespace MATH;

// Where a mesh really is, measured from its OBJ file.
// 'centre' = the middle of the mesh (should be ~(0,0,0) for a sphere, but we don't assume it).
// 'radius' = the distance from that centre to the farthest vertex.
// We need this so a wireframe sphere can be scaled to match a collision radius EXACTLY, instead of hoping
// the sphere model happens to be exactly 1 unit across.
struct MeshBounds {
    Vec3  centre = Vec3(0.0f, 0.0f, 0.0f);
    float radius = 1.0f;
};

// Reads an .obj file and measures it. Throws if the file can't be read or has no vertices.
MeshBounds ComputeObjBounds(const char* filename);