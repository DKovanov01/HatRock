#pragma once
#include <vector>
#include <Vector.h>

using namespace MATH;

// The flat world cut into little squares. Each square is either free (a ship's centre may be there) or blocked (too close to an asteroid). A* searches this grid.
struct NavDisc { // one asteroid, as a flat circle
    Vec3 centre;
    float radius = 1.0f;
};

struct NavGrid {
    float minX = 0, minZ = 0; // world position of the grid's low corner
    float cellSize = 0.5f;
    int cellsX = 0, cellsZ = 0;
    float clearance = 2.2f; // how far a ship's centre must stay from an asteroid's surface
    float planeY = 0.0f; // the flat world's height (paths are made at this y)
    std::vector<unsigned char> blocked; // cellsX * cellsZ entries, 1 = blocked
    std::vector<NavDisc> discs; // kept so path smoothing can do exact "is this straight line clear?" tests

    // Builds the grid covering [minCorner, maxCorner] in x and z.
    // clearance = ship radius + safety margin (+ a little slack). Every asteroid is "inflated" by this much, which turns the
    // question "does my fat ship fit?" into "is this single point free?".
    void Build(const Vec3& minCorner, const Vec3& maxCorner, float cellSize_, float clearance_, const std::vector<NavDisc>& asteroids);

    bool InBounds(int ix, int iz) const { return ix >= 0 && iz >= 0 && ix < cellsX && iz < cellsZ; }
    bool IsBlocked(int ix, int iz) const { return !InBounds(ix, iz) || blocked[iz * cellsX + ix] != 0; }
    void WorldToCell(const Vec3& p, int& ix, int& iz) const;
    Vec3 CellToWorld(int ix, int iz) const; // centre of the cell

 
    bool LineIsClear(const Vec3& a, const Vec3& b) const; // uses the grid's clearance - can a ship fly this line?
    bool SegmentClear(const Vec3& a, const Vec3& b, float clearance) const; // Can a ship see along this line? (only asteroids block sight)
    bool NearestFreeCell(const Vec3& p, int& ix, int& iz) const; // The free cell nearest to p (p itself if it's free). Returns false if there is none.
};