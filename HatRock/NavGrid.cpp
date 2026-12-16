#include "NavGrid.h"
#include <cmath>
#include <algorithm>

void NavGrid::Build(const Vec3& minCorner, const Vec3& maxCorner, float cellSize_, float clearance_, const std::vector<NavDisc>& asteroids) {
    cellSize = cellSize_;
    clearance = clearance_;
    minX = minCorner.x;
    minZ = minCorner.z;
    planeY = minCorner.y;
    cellsX = std::max(1, static_cast<int>(std::ceil((maxCorner.x - minCorner.x) / cellSize)));
    cellsZ = std::max(1, static_cast<int>(std::ceil((maxCorner.z - minCorner.z) / cellSize)));
    discs = asteroids;
    blocked.assign(static_cast<size_t>(cellsX) * cellsZ, 0);

    // For each asteroid, mark only the cells in its (oversized) bounding square: cheaper than testing every cell against every asteroid.
    for (const NavDisc& d : discs) {
        const float reach = d.radius + clearance;
        int x0, z0, x1, z1;
        WorldToCell(Vec3(d.centre.x - reach, 0, d.centre.z - reach), x0, z0);
        WorldToCell(Vec3(d.centre.x + reach, 0, d.centre.z + reach), x1, z1);
        for (int iz = std::max(0, z0); iz <= std::min(cellsZ - 1, z1); iz++) {
            for (int ix = std::max(0, x0); ix <= std::min(cellsX - 1, x1); ix++) {
                const Vec3 c = CellToWorld(ix, iz);
                const float dx = c.x - d.centre.x, dz = c.z - d.centre.z;
                if (dx * dx + dz * dz < reach * reach) blocked[iz * cellsX + ix] = 1;
            }
        }
    }
}

void NavGrid::WorldToCell(const Vec3& p, int& ix, int& iz) const {
    ix = static_cast<int>(std::floor((p.x - minX) / cellSize));
    iz = static_cast<int>(std::floor((p.z - minZ) / cellSize));
}

Vec3 NavGrid::CellToWorld(int ix, int iz) const {
    return Vec3(minX + (ix + 0.5f) * cellSize, planeY, minZ + (iz + 0.5f) * cellSize);
}

bool NavGrid::LineIsClear(const Vec3& a, const Vec3& b) const {
    return SegmentClear(a, b, clearance);
}

bool NavGrid::SegmentClear(const Vec3& a, const Vec3& b, float clearance) const {
    // Distance from each asteroid's centre to the segment a-b (flat, so x and z only).
    const float abx = b.x - a.x, abz = b.z - a.z;
    const float lenSq = abx * abx + abz * abz;
    for (const NavDisc& d : discs) {
        float t = 0.0f;
        if (lenSq > 1.0e-8f) t = std::max(0.0f, std::min(1.0f, ((d.centre.x - a.x) * abx + (d.centre.z - a.z) * abz) / lenSq));
        const float px = a.x + t * abx - d.centre.x;
        const float pz = a.z + t * abz - d.centre.z;
        const float need = d.radius + clearance;
        if (px * px + pz * pz < need * need) return false;
    }
    return true;
}

bool NavGrid::NearestFreeCell(const Vec3& p, int& ix, int& iz) const {
    int cx, cz;
    WorldToCell(p, cx, cz);
    cx = std::max(0, std::min(cellsX - 1, cx));
    cz = std::max(0, std::min(cellsZ - 1, cz));
    if (!IsBlocked(cx, cz)) { ix = cx; iz = cz; return true; }
    // Search in growing square rings round the cell.
    const int maxRing = std::max(cellsX, cellsZ);
    for (int ring = 1; ring < maxRing; ring++) {
        float bestDist = 1.0e30f; bool found = false;
        for (int dz = -ring; dz <= ring; dz++) {
            for (int dx = -ring; dx <= ring; dx++) {
                if (std::max(std::abs(dx), std::abs(dz)) != ring) continue; // ring edge only
                if (IsBlocked(cx + dx, cz + dz)) continue;
                const float dist = static_cast<float>(dx * dx + dz * dz);
                if (dist < bestDist) { bestDist = dist; ix = cx + dx; iz = cz + dz; found = true; }
            }
        }
        if (found) return true;
    }
    return false;
}