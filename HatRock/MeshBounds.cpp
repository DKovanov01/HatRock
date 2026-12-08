#include "MeshBounds.h"
#include "tiny_obj_loader.h"     // header only here: TINYOBJLOADER_IMPLEMENTATION is already defined in your renderer's mesh file
#include <cmath>
#include <stdexcept>
#include <string>
#include <vector>

MeshBounds ComputeObjBounds(const char* filename) {
    tinyobj::attrib_t attrib;
    std::vector<tinyobj::shape_t> shapes;
    std::vector<tinyobj::material_t> materials;
    std::string warn, err;

    if (!tinyobj::LoadObj(&attrib, &shapes, &materials, &warn, &err, filename)) {
        throw std::runtime_error(warn + err);
    }

    // attrib.vertices is a flat list: x, y, z, x, y, z, ...
    const size_t vertexCount = attrib.vertices.size() / 3;
    if (vertexCount == 0) {
        throw std::runtime_error(std::string("OBJ has no vertices: ") + filename);
    }

    // Step 1: the smallest box that holds every vertex.
    float lo[3] = { attrib.vertices[0], attrib.vertices[1], attrib.vertices[2] };
    float hi[3] = { lo[0], lo[1], lo[2] };
    for (size_t i = 1; i < vertexCount; i++) {
        for (int axis = 0; axis < 3; axis++) {
            const float v = attrib.vertices[3 * i + axis];
            if (v < lo[axis]) lo[axis] = v;
            if (v > hi[axis]) hi[axis] = v;
        }
    }

    // Step 2: the middle of that box is our centre.
    const float cx = 0.5f * (lo[0] + hi[0]);
    const float cy = 0.5f * (lo[1] + hi[1]);
    const float cz = 0.5f * (lo[2] + hi[2]);

    // Step 3: the radius is how far the farthest vertex is from the centre.
    float farthestSquared = 0.0f;
    for (size_t i = 0; i < vertexCount; i++) {
        const float dx = attrib.vertices[3 * i + 0] - cx;
        const float dy = attrib.vertices[3 * i + 1] - cy;
        const float dz = attrib.vertices[3 * i + 2] - cz;
        const float d2 = dx * dx + dy * dy + dz * dz;
        if (d2 > farthestSquared) farthestSquared = d2;
    }

    MeshBounds bounds;
    bounds.centre = Vec3(cx, cy, cz);
    bounds.radius = std::sqrt(farthestSquared);
    return bounds;
}