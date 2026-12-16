#ifndef SCENE0_H
#define SCENE0_H
#include "Scene.h"
#include "Vector.h"
#include "Renderer.h"
#include "Camera.h"
#include "Lights.h"
#include "CoreStructs.h"
#include "Actor.h"

#include <entt/entt.hpp>
#include "TransformComponent.h"
#include "MeshComponent.h"
#include "PhysicsComponent.h"
#include "TextureComponent.h"
#include "ShaderComponent.h"
#include "CollisionComponent.h"

#include "Collision.h"
#include "CollisionSystem.h"
#include "PhysicsSystem.h"
#include "TransformSystem.h"

#include "MeshBounds.h"
#include "OrbitCamera.h"
#include "AsteroidField.h"
#include "AITags.h"
#include "SteeringComponent.h"
#include "SteeringSystem.h"
#include "AvoidanceComponent.h"
#include "AvoidanceSystem.h"
#include "PatrolComponent.h"
#include "PatrolSystem.h"
#include "Patrol.h"
#include "NavGrid.h"
#include "HealthComponent.h"
#include "EnemyBrainComponent.h"
#include "EnemyBrainSystem.h"
#include "CargoBrainComponent.h"
#include "CargoBrainSystem.h"
#include "AStar.h"
#include "PathComponent.h"
#include "PathFollowSystem.h"

#include <set>

using namespace MATH;

/// Forward declarations 
union SDL_Event;


class Scene0 : public Scene {
private:

	Renderer* renderer;
	Camera* camera;
	Lights* lights;

	entt::registry registry; // EnTT operates through its own registry system for actor creation and deletion;
	DescriptorSetInfo cameraDescriptorSetInfo;
	std::vector<VkDescriptorSetLayout> actorDescriptorSetLayoutArray;

	PipelineInfo pipelineInfo; // normal solid, lit, textured drawing
	PipelineInfo debugPipelineInfo; // wireframe, flat colour, on top of everything
	CommandBufferData commandBufferData;

	// ---- ONE sphere mesh, shared: it's every asteroid (solid) AND every collision cage (wireframe) ----
	IndexedVertexBuffer sphereMesh;
	MeshBounds          sphereBounds;
	// ---- one texture + one descriptor set shared by ALL asteroids (so 200 asteroids don't mean 200 copies) ----
	Sampler2D           asteroidTexture;
	DescriptorSetInfo   asteroidDescriptorSetInfo;

	entt::entity cargoShip = entt::null;
	entt::entity enemyShip = entt::null;
	entt::entity goal = entt::null;

	OrbitCamera orbitCamera;
	NavGrid navGrid; // the flat world cut into free / blocked squares, for A*
	bool showBrainDebug = true; // B toggles the enemy's sight circle and aim point
	bool showPath = true; // P toggles the planned route
	std::vector<Vec3> rawPathDots; // the raw A* squares (thinned) for the debug view
	int lastWidth = 0, lastHeight = 0; // window size (pixels) the camera lens was last set for
	bool showAvoidanceDebug = true; // orange cage on the asteroid being dodged + cyan dot at the end of the look-ahead line (V toggles)
	int colliderDrawMode = 2; // 0 = no cages, 1 = ships + goal only, 2 = everything (press C to cycle)

	std::set<std::pair<uint32_t, uint32_t>> activeContacts;   // who was touching last frame

	// helpers
	entt::entity CreateActor(VulkanRenderer* vRenderer, const char* meshFile, const char* texFile, Vec3 pos, float yawDeg);
	entt::entity CreateAsteroid(const AsteroidSpec& spec);
	void ResetDemo(); // T: put both ships back at the start
	void PlanCargoPath(const Vec3& destination); // run A* from the cargo ship to here and start following the result
	const char* NameOf(entt::entity entity) const;

public:

	explicit Scene0(Renderer* renderer_);
	virtual ~Scene0();

	virtual bool OnCreate() override;
	virtual void OnDestroy() override;
	virtual void Update(const float deltaTime) override;
	virtual void Render() const override;
	virtual void HandleEvents(const SDL_Event& sdlEvent) override;
};


#endif // SCENE0_H