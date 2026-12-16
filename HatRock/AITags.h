#pragma once

// Tags => components with no data. They just label an entity so systems can find it.
// EnTT stores these almost for free.
struct StaticTag {}; // never moves. Two static things are never collision-tested against each other.
struct AsteroidTag {};
struct CargoShipTag {};
struct EnemyShipTag {}; 
struct GoalTag {};