#pragma once

struct HealthComponent {
    int   hp = 3;
    int   maxHp = 3;
    float invulnerable = 0.0f; // seconds left during which further rams don't count (so one ram = one hit)
};

// Added to the cargo ship when the demo is over for it (delivered, or destroyed): the enemy then goes back to patrolling.
struct MissionOverTag {};