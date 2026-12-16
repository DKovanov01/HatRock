#include "AStar.h"
#include <VMath.h>
#include <queue>
#include <cmath>
#include <algorithm>

namespace AStar {

    static const float SQRT2 = 1.41421356f;

    namespace {

        float PlanarDist(const Vec3& a, const Vec3& b) {
            const float dx = a.x - b.x, dz = a.z - b.z;
            return std::sqrt(dx * dx + dz * dz);
        }

        // Extra cost (0 = free) of standing at point p because of the zone: 0 at the edge, 'strength' in the very middle.
        float ZonePenalty(const DangerZone* zone, const Vec3& p) {
            if (!zone || zone->radius <= 0.0f || zone->strength <= 0.0f) return 0.0f;
            const float d = PlanarDist(p, zone->centre);
            if (d >= zone->radius) return 0.0f;
            return zone->strength * (zone->radius - d) / zone->radius;
        }

        // The shared search. If goalIndex >= 0 it is A* to that square. If goalIndex < 0 it searches (Dijkstra) for the nearest square outside the zone.
        Result Search(const NavGrid& grid, const Vec3& start, const Vec3& goal, const DangerZone* zone, bool findExit, float extraOutside) {
            Result result;
            int sx, sz, gx = 0, gz = 0;
            if (!grid.NearestFreeCell(start, sx, sz)) return result;
            if (!findExit && !grid.NearestFreeCell(goal, gx, gz)) return result;

            const int total = grid.cellsX * grid.cellsZ;
            std::vector<float> g(total, 1.0e30f);
            std::vector<int>   cameFrom(total, -1);
            std::vector<unsigned char> closed(total, 0);
            std::vector<float> penalty(total, 0.0f); // zone penalty per square (computed once)
            if (zone) {
                for (int z = 0; z < grid.cellsZ; z++)
                    for (int x = 0; x < grid.cellsX; x++)
                        penalty[z * grid.cellsX + x] = ZonePenalty(zone, grid.CellToWorld(x, z));
            }

            auto heuristic = [&](int x, int z) {
                if (findExit) return 0.0f; // no single goal: plain Dijkstra
                const float dx = static_cast<float>(std::abs(x - gx)), dz = static_cast<float>(std::abs(z - gz));
                return (dx + dz) + (SQRT2 - 2.0f) * std::min(dx, dz); // never over-estimates: penalties only ADD cost
                };

            struct Entry { float f; int index; };
            auto later = [](const Entry& a, const Entry& b) { return a.f > b.f; };
            std::priority_queue<Entry, std::vector<Entry>, decltype(later)> open(later);

            const int startIndex = sz * grid.cellsX + sx, goalIndex = findExit ? -1 : gz * grid.cellsX + gx;
            g[startIndex] = 0.0f;
            open.push({ heuristic(sx, sz), startIndex });

            static const int DX[8] = { 1, -1, 0, 0, 1, 1, -1, -1 };
            static const int DZ[8] = { 0, 0, 1, -1, 1, -1, 1, -1 };

            int reachedIndex = -1;
            while (!open.empty()) {
                const Entry current = open.top();
                open.pop();
                if (closed[current.index]) continue;
                closed[current.index] = 1;
                result.nodesExpanded++;
                const int cx = current.index % grid.cellsX, cz = current.index / grid.cellsX;

                if (!findExit && current.index == goalIndex) { reachedIndex = current.index; break; }
                if (findExit && PlanarDist(grid.CellToWorld(cx, cz), zone->centre) >= zone->radius + extraOutside) { reachedIndex = current.index; break; }

                for (int k = 0; k < 8; k++) {
                    const int nx = cx + DX[k], nz = cz + DZ[k];
                    if (grid.IsBlocked(nx, nz)) continue;
                    const bool diagonal = (DX[k] != 0 && DZ[k] != 0);
                    if (diagonal && (grid.IsBlocked(cx + DX[k], cz) || grid.IsBlocked(cx, cz + DZ[k]))) continue;
                    const int ni = nz * grid.cellsX + nx;
                    if (closed[ni]) continue;
                    const float step = diagonal ? SQRT2 : 1.0f;
                    const float tentative = g[current.index] + step * (1.0f + 0.5f * (penalty[current.index] + penalty[ni]));
                    if (tentative < g[ni]) {
                        g[ni] = tentative;
                        cameFrom[ni] = current.index;
                        open.push({ tentative + heuristic(nx, nz), ni });
                    }
                }
            }
            if (reachedIndex < 0) return result;

            for (int i = reachedIndex; i != -1; i = cameFrom[i]) {
                result.rawPath.push_back(grid.CellToWorld(i % grid.cellsX, i / grid.cellsX));
            }
            std::reverse(result.rawPath.begin(), result.rawPath.end());

            Vec3 realStart = start; realStart.y = grid.planeY;
            result.rawPath.front() = realStart;
            if (!findExit) {
                Vec3 realGoal = goal; realGoal.y = grid.planeY;
                if (grid.LineIsClear(result.rawPath.back(), realGoal) || result.rawPath.size() == 1) result.rawPath.push_back(realGoal);
            }

            result.path = Smooth(grid, result.rawPath, zone);
            result.found = true;
            for (size_t i = 1; i < result.path.size(); i++) result.length += VMath::mag(result.path[i] - result.path[i - 1]);
            return result;
        }

        // Smallest distance from point c to the segment a-b (flat).
        float SegmentDistance(const Vec3& a, const Vec3& b, const Vec3& c) {
            const float abx = b.x - a.x, abz = b.z - a.z;
            const float lenSq = abx * abx + abz * abz;
            float t = 0.0f;
            if (lenSq > 1.0e-8f) t = std::max(0.0f, std::min(1.0f, ((c.x - a.x) * abx + (c.z - a.z) * abz) / lenSq));
            const float px = a.x + t * abx - c.x, pz = a.z + t * abz - c.z;
            return std::sqrt(px * px + pz * pz);
        }

    } // namespace

    Result FindPath(const NavGrid& grid, const Vec3& start, const Vec3& goal, const DangerZone* zone) {
        return Search(grid, start, goal, zone, false, 0.0f);
    }

    Result FindExit(const NavGrid& grid, const Vec3& start, const DangerZone& zone, float extraOutside) {
        return Search(grid, start, start, &zone, true, extraOutside);
    }

    float ExposureLength(const std::vector<Vec3>& path, const DangerZone& zone) {
        float inside = 0.0f;
        for (size_t i = 1; i < path.size(); i++) {
            const Vec3 a = path[i - 1], b = path[i];
            const float length = PlanarDist(a, b);
            const int samples = std::max(1, static_cast<int>(length / 0.5f));
            for (int s = 0; s < samples; s++) {
                const float t = (s + 0.5f) / samples;
                const Vec3 p = a + t * (b - a);
                if (PlanarDist(p, zone.centre) < zone.radius) inside += length / samples;
            }
        }
        return inside;
    }

    std::vector<Vec3> Smooth(const NavGrid& grid, const std::vector<Vec3>& path, const DangerZone* zone) {
        if (path.size() <= 2) return path;

        // A shortcut may not dive deeper into the danger zone than its own two ends already are.
        auto shortcutOk = [&](const Vec3& a, const Vec3& b) {
            if (!grid.LineIsClear(a, b)) return false;
            if (zone && zone->radius > 0.0f && zone->strength > 0.0f) {
                const float limit = std::min(zone->radius, std::min(PlanarDist(a, zone->centre), PlanarDist(b, zone->centre)));
                if (SegmentDistance(a, b, zone->centre) < limit - 0.5f) return false;
            }
            return true;
            };

        std::vector<Vec3> out;
        size_t anchor = 0;
        out.push_back(path[0]);
        while (anchor < path.size() - 1) {
            size_t farthest = anchor + 1;
            for (size_t j = path.size() - 1; j > anchor + 1; j--) {
                if (shortcutOk(path[anchor], path[j])) { farthest = j; break; }
            }
            out.push_back(path[farthest]);
            anchor = farthest;
        }
        return out;
    }

} // namespace AStar