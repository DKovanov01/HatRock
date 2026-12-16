#pragma once
#include <vector>
#include <Vector.h>
#include "CargoBrainComponent.h"
#include "NavGrid.h"

using namespace MATH;

// The cargo ship's decision-making file;
namespace CargoBrain {

    struct Input {
        Vec3 pos, vel;
		Vec3 enemyPos, enemyVel; // Tracks enemy for detection and evasion.
        float enemySight = 18.0f; // the enemy's sight radius (as the cargo ship sees it; it's the "intel" evasion is built on) 
        // Note: Evasion was played around with but ultimately not implemented in the final version because the cargo ship was too good at it and it made demonstrating the enemy ship's chasing difficult.
        bool enemyActiveHunter = true; // false if there is no enemy at all
        bool routeFinished = false; // PathFollowSystem says the last route reached its end
        float deltaTime = 0.016f;
        const NavGrid* grid = nullptr;
    };

    enum class Mode { 
        KeepGoing, 
        Hold, 
        Dodge 
    };

    struct Orders {
        Mode mode = Mode::KeepGoing; // KeepGoing: follow the current route. Hold: stop. Dodge: fly at dodgeTarget now.
        bool newRoute = false; // true: replace the route with 'route'
        std::vector<Vec3> route;
        bool routeEndsAtDestination = false; // true: brake at the end of the route. false: it's only a stepping stone (an exit route)
        Vec3 dodgeTarget;

        bool startedEvading = false, safe = false, resumed = false, gaveUpWaiting = false, dodged = false, arrived = false; // events for console messages
    };

    Orders Think(CargoBrainComponent& brain, const Input& in);
}