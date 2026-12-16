#include "Collision.h"
#include <algorithm>

namespace Collision {

    namespace {

        //  small helper so std::visit can take a list of lambdas 
        template<class... Ts> struct Overloaded : Ts... { using Ts::operator()...; };
        template<class... Ts> Overloaded(Ts...) -> Overloaded<Ts...>;

        // Normalise a direction, but return (0,0,0) instead of blowing up when the direction has no length.
        Vec3 SafeNormalize(const Vec3& v) {
            return (VMath::mag(v) > VERY_SMALL) ? VMath::normalize(v) : Vec3(0.0f, 0.0f, 0.0f);
        }

        bool SameDirection(const Vec3& a, const Vec3& b) { return VMath::dot(a, b) > 0.0f; }

        // ----------------------------------------------------------------------------
        // SUPPORT FUNCTION: "If I point in direction d, which point of this shape sticks out the farthest that way?"
        // That one question is all the overlap test below ever asks a shape, which is why one routine
        // can handle every pair of shapes without writing 10 special cases.
        // ----------------------------------------------------------------------------
        Vec3 Support(const WorldShape& shape, const Vec3& d) {
            return std::visit(Overloaded{
                // Ball: the centre, pushed out by the radius in direction d.
                [&](const WorldSphere& s) -> Vec3 {
                    return s.centre + s.radius * SafeNormalize(d);
                },
                // Box: start at the centre, then walk half a width along each of the box's 3 directions, picking whichever side faces d.
                [&](const WorldBox& b) -> Vec3 {
                    Vec3 p = b.centre;
                    for (int i = 0; i < 3; i++) {
                        const float sign = (VMath::dot(d, b.axis[i]) >= 0.0f) ? 1.0f : -1.0f;
                        p = p + (sign * b.half[i]) * b.axis[i];
                    }
                    return p;
                },
                // Capsule: whichever end ball is more in direction d, pushed out by the radius.
                [&](const WorldCapsule& c) -> Vec3 {
                    const Vec3 end = (VMath::dot(d, c.b - c.a) >= 0.0f) ? c.b : c.a;
                    return end + c.radius * SafeNormalize(d);
                },
                // Cylinder: pick the end disc facing d, then slide to the rim in the sideways part of d.
                [&](const WorldCylinder& c) -> Vec3 {
                    const Vec3 axisVec = c.b - c.a;
                    const Vec3 u = (VMath::mag(axisVec) > VERY_SMALL) ? VMath::normalize(axisVec) : Vec3(0.0f, 1.0f, 0.0f);
                    const Vec3 cap = (VMath::dot(d, u) >= 0.0f) ? c.b : c.a;
                    const Vec3 sideways = d - VMath::dot(d, u) * u;
                    return cap + c.radius * SafeNormalize(sideways);
                }
                }, shape);
        }

        // A point on the "difference shape" (A minus B). If A and B overlap, this difference shape contains the origin.
        Vec3 MinkowskiSupport(const WorldShape& a, const WorldShape& b, const Vec3& d) {
            return Support(a, d) - Support(b, -d);
        }

        // ----------------------------------------------------------------------------
        // GJK: a clever "getting warmer" search.
        // We build up a tiny shape (a point, then a line, then a triangle, then a pyramid) out of the difference shape's
        // points, always aiming at the origin. If the little pyramid ends up surrounding the origin, the shapes overlap.
        // If we find a direction where we can't even reach the origin, they don't.
        // ----------------------------------------------------------------------------
        struct Simplex {
            Vec3 p[4];
            int  n = 0;
            void set(std::initializer_list<Vec3> pts) { n = 0; for (const Vec3& v : pts) p[n++] = v; }
            void pushFront(const Vec3& v) {// newest point goes first
                for (int i = std::min(n, 3); i > 0; --i) p[i] = p[i - 1];
                p[0] = v;
                n = std::min(n + 1, 4);
            }
        };

        bool NextSimplex(Simplex& s, Vec3& dir);

        // Two points: is the origin "beside" the line (aim at the line) or "past the end" (aim at the point)?
        bool HandleLine(Simplex& s, Vec3& dir) {
            const Vec3 a = s.p[0], b = s.p[1];
            const Vec3 ab = b - a, ao = -a;
            if (SameDirection(ab, ao)) {
                dir = VMath::cross(VMath::cross(ab, ao), ab);
            }
            else {
                s.set({ a });
                dir = ao;
            }
            return false;
        }

        // Three points: figure out which side of the triangle the origin is on.
        bool HandleTriangle(Simplex& s, Vec3& dir) {
            const Vec3 a = s.p[0], b = s.p[1], c = s.p[2];
            const Vec3 ab = b - a, ac = c - a, ao = -a;
            const Vec3 abc = VMath::cross(ab, ac);

            if (SameDirection(VMath::cross(abc, ac), ao)) {
                if (SameDirection(ac, ao)) {
                    s.set({ a, c });
                    dir = VMath::cross(VMath::cross(ac, ao), ac);
                }
                else {
                    s.set({ a, b });
                    return HandleLine(s, dir);
                }
            }
            else {
                if (SameDirection(VMath::cross(ab, abc), ao)) {
                    s.set({ a, b });
                    return HandleLine(s, dir);
                }
                else if (SameDirection(abc, ao)) {
                    dir = abc; // origin is above the triangle
                }
                else {
                    s.set({ a, c, b }); // origin is below: flip the triangle over
                    dir = -abc;
                }
            }
            return false;
        }

        // Four points (a pyramid): if the origin is behind all four faces, it's inside, and the shapes overlap.
        bool HandleTetrahedron(Simplex& s, Vec3& dir) {
            const Vec3 a = s.p[0], b = s.p[1], c = s.p[2], d = s.p[3];
            const Vec3 ab = b - a, ac = c - a, ad = d - a, ao = -a;
            const Vec3 abc = VMath::cross(ab, ac);
            const Vec3 acd = VMath::cross(ac, ad);
            const Vec3 adb = VMath::cross(ad, ab);

            if (SameDirection(abc, ao)) { s.set({ a, b, c }); return HandleTriangle(s, dir); }
            if (SameDirection(acd, ao)) { s.set({ a, c, d }); return HandleTriangle(s, dir); }
            if (SameDirection(adb, ao)) { s.set({ a, d, b }); return HandleTriangle(s, dir); }
            return true; // inside all four faces: overlap!
        }

        bool NextSimplex(Simplex& s, Vec3& dir) {
            switch (s.n) {
            case 2: return HandleLine(s, dir);
            case 3: return HandleTriangle(s, dir);
            case 4: return HandleTetrahedron(s, dir);
            }
            return false;
        }

    } // anonymous namespace

    // ----------------------------------------------------------------------------
    // Local shape + entity transform -> world shape
    // "position + rotation * (scale * localPoint)" resizes, turns and moves each local point into world space.
    // Scale is UNIFORM (one number), so radii and half-sizes simply get multiplied by it.
    // ----------------------------------------------------------------------------
    WorldShape ToWorld(const TransformComponent& t, const CollisionComponent& c) {
        Matrix3 R = Matrix3(t.rotationMatrix);     // just the turning part of the entity's transform
        Vec3 origin = t.position;
        const float s = t.scale;
        auto place = [&](const Vec3& local) -> Vec3 { return origin + R * (s * local); };

        return std::visit(Overloaded{
            [&](const SphereShape& sh) -> WorldShape {
                WorldSphere w;
                w.centre = place(sh.centre);
                w.radius = s * sh.radius;
                return w;
            },
            [&](const BoxShape& b) -> WorldShape {
                WorldBox w;
                w.centre = place(b.centre);
                w.axis[0] = R * Vec3(1.0f, 0.0f, 0.0f);
                w.axis[1] = R * Vec3(0.0f, 1.0f, 0.0f);
                w.axis[2] = R * Vec3(0.0f, 0.0f, 1.0f);
                w.half[0] = s * b.halfExtents.x;
                w.half[1] = s * b.halfExtents.y;
                w.half[2] = s * b.halfExtents.z;
                return w;
            },
            [&](const CapsuleShape& sh) -> WorldShape {
                WorldCapsule w;
                w.a = place(sh.capCentreA);
                w.b = place(sh.capCentreB);
                w.radius = s * sh.radius;
                return w;
            },
            [&](const CylinderShape& sh) -> WorldShape {
                WorldCylinder w;
                w.a = place(sh.capCentreA);
                w.b = place(sh.capCentreB);
                w.radius = s * sh.radius;
                return w;
            }
            }, c.shape);
    }

    bool Overlaps(const WorldShape& a, const WorldShape& b) {
        // FAST PATH: two balls overlap exactly when their centres are closer than the two radii added together.
        // (No need for the general search; most of this project's collisions are ball vs ball.)
        if (const WorldSphere* sa = std::get_if<WorldSphere>(&a)) {
            if (const WorldSphere* sb = std::get_if<WorldSphere>(&b)) {
                const Vec3 d = sa->centre - sb->centre;
                const float r = sa->radius + sb->radius;
                return VMath::dot(d, d) <= r * r;
            }
        }

        Vec3 dir(1.0f, 0.0f, 0.0f); // any starting direction will do
        Vec3 point = MinkowskiSupport(a, b, dir);

        Simplex simplex;
        simplex.pushFront(point);
        dir = -point; // aim back at the origin

        for (int iteration = 0; iteration < 64; ++iteration) {
            // Aiming direction has collapsed to nothing: the origin is exactly on our little shape, so the shapes touch.
            if (VMath::dot(dir, dir) < VERY_SMALL * VERY_SMALL) return true;

            point = MinkowskiSupport(a, b, dir);
            // The farthest we can reach in this direction doesn't even get to the origin: a gap exists, so no overlap.
            if (VMath::dot(point, dir) < 0.0f) return false;

            simplex.pushFront(point);
            if (NextSimplex(simplex, dir)) return true;
        }
        return false; // never settled: treat as "not overlapping"
    }

    bool Overlaps(const TransformComponent& ta, const CollisionComponent& ca,
        const TransformComponent& tb, const CollisionComponent& cb) {
        return Overlaps(ToWorld(ta, ca), ToWorld(tb, cb));
    }

} // namespace Collision