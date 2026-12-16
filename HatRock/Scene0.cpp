#include <glew.h>
#include <iostream>
#include "Debug.h"
#include <VMath.h>
#include "Scene0.h"
#include <MMath.h>
#include "VulkanRenderer.h"
#include "OpenGLRenderer.h"
#include "Actor.h"

// Things that can be changed to make the game easier or harder, or to swap in your own models and textures. The rest of the code should not need to be changed.
static const char* SPHERE_MESH = "./Assets/meshes/Sphere.obj"; // your sphere model
static const char* SHIP_MESH = "./Assets/meshes/Mario.obj"; // placeholder ship model
static const char* ASTEROID_TEXTURE = "./Assets/textures/mario_mime.png"; // placeholder: swap for a rock / grey texture
static const char* CARGO_TEXTURE = "./Assets/textures/mario_fire.png";
static const char* ENEMY_TEXTURE = "./Assets/textures/mario_mime.png";

static const int   CARGO_HIT_POINTS = 1; // rams the cargo ship survives + 1: with 1, being caught destroys it

static const float SHIP_RADIUS = 1.0f; // collision radius of each ship, in world units

// The field is FLAT (everything at y = 0): 100 long (x) by 60 wide (z). The camera looks straight down, so +x is screen-right.
// The cargo ship starts left of the field and has to reach the right-hand side.
static const Vec3 CARGO_START = Vec3(-60.0f, 0.0f, 0.0f);
static const Vec3 GOAL_POSITION = Vec3(60.0f, 0.0f, 0.0f);
static const Vec3 ENEMY_START = Vec3(0.0f, 0.0f, 0.0f); // the middle of the field, where the patrol's figure-eight crosses
// A* settings
static const float NAV_CELL_SIZE = 0.5f; // size of one grid square (smaller = finer routes, slower search)
static const float NAV_SLACK = 0.8f; // extra room beyond ship radius + avoidance margin. Routes keep the ship's centre
// 1 + 1 + 0.8 = 2.8 from every asteroid, so avoidance never fights the planner

static const float PLANE_Y = 0.0f; // the one flat plane everything lives on

// Enemy patrol: a figure-eight round the middle of the field.
static const float ENEMY_PATROL_HALF_WIDTH = 30.0f; // x swing
static const float ENEMY_PATROL_HALF_DEPTH = 18.0f; // z swing
static const int   ENEMY_PATROL_POINTS = 16; // waypoints on the circuit
static const float ENEMY_PATROL_SPEED = 7.0f; // slower than the cargo ship's top speed (10), so it's easy to watch
static const float ENEMY_PATROL_CLEARANCE = 4.0f; // waypoints are moved at least this far outside any asteroid
static const float GOAL_RADIUS = 5.0f;

static const float CAMERA_FOV = 45.0f; // degrees; used for the lens AND for turning mouse clicks into 3D rays

// The cargo ship's "engine". Tune these and watch how it flies.
static const float CARGO_MAX_SPEED = 10.0f; // units per second
static const float CARGO_MAX_ACCELERATION = 8.0f; // speeding up / braking power
static const float CARGO_TURN_RATE = 120.0f; // degrees per second
static const float CARGO_STOP_RADIUS = 1.0f;
static const float CARGO_MODEL_YAW_OFFSET = 0.0f; // try 180 if the ship flies backwards, +-90 if sideways
static const float CARGO_AVOID_MARGIN = 1.0f; // extra clearance kept around asteroids, beyond the ship's own radius

Scene0::Scene0(Renderer* renderer_) :
	Scene(nullptr), renderer(renderer_) {
	Debug::Info("Created Scene0: ", __FILE__, __LINE__);
}

Scene0::~Scene0() {
}

// One function that builds a complete actor entity with its OWN mesh, texture and descriptor set (used for the ships).
entt::entity Scene0::CreateActor(VulkanRenderer* vRenderer, const char* meshFile, const char* texFile, Vec3 pos, float yawDeg) {
	entt::entity entity = registry.create();
	auto& transform = registry.emplace<TransformComponent>(entity);
	transform.position = pos;
	transform.rotationMatrix = MMath::rotate(yawDeg, Vec3(0.0f, 1.0f, 0.0f));
	registry.emplace<MeshComponent>(entity).mesh = vRenderer->LoadModelIndexed(meshFile);
	auto& texture = registry.emplace<TextureComponent>(entity);
	texture.texture = vRenderer->Create2DTextureImage(texFile);
	registry.emplace<ShaderComponent>(entity).descriptorSetInfo = Actor::CreateDescriptorSet(vRenderer, texture);
	return entity;
}

// An asteroid is the SHARED sphere mesh, scaled to its radius. It deliberately has NO TextureComponent:
// the per-entity cleanup in OnDestroy only frees entities that have one, so the shared pieces are freed exactly once, there.
entt::entity Scene0::CreateAsteroid(const AsteroidSpec& spec) {
	entt::entity entity = registry.create();

	auto& transform = registry.emplace<TransformComponent>(entity);
	transform.position = spec.position;
	transform.rotationMatrix = MMath::rotate(0.0f, Vec3(0.0f, 1.0f, 0.0f));
	transform.scale = spec.radius / sphereBounds.radius; // makes the mesh's real radius equal spec.radius

	registry.emplace<MeshComponent>(entity).mesh = sphereMesh; // copy of the handles, not a new mesh
	registry.emplace<ShaderComponent>(entity).descriptorSetInfo = asteroidDescriptorSetInfo; // the one shared descriptor set

	// The collider is the sphere mesh's own size; the entity's scale then grows it to spec.radius, same as the visible mesh.
	registry.emplace<CollisionComponent>(entity) = CollisionComponent::MakeSphere(sphereBounds.radius, sphereBounds.centre);

	registry.emplace<AsteroidTag>(entity);
	registry.emplace<StaticTag>(entity);
	return entity;
}

void Scene0::ResetDemo() {
	// Cargo ship: back at the start, stopped, full health.
	registry.remove<MissionOverTag>(cargoShip);
	auto& cargoT = registry.get<TransformComponent>(cargoShip);
	cargoT.position = CARGO_START;
	auto& cargoP = registry.get<PhysicsComponent>(cargoShip);
	cargoP.velocity = Vec3(0.0f, 0.0f, 0.0f);
	cargoP.acceleration = Vec3(0.0f, 0.0f, 0.0f);
	auto& cargoS = registry.get<SteeringComponent>(cargoShip);
	cargoS.hasTarget = false;
	cargoS.arrived = false;
	cargoS.heading = Vec3(1.0f, 0.0f, 0.0f);
	auto& cargoPath = registry.get<PathComponent>(cargoShip);
	cargoPath.hasPath = false;
	cargoPath.waypoints.clear();
	rawPathDots.clear();
	{
		auto& cb = registry.get<CargoBrainComponent>(cargoShip);
		cb.active = false;
		cb.state = CargoState::Travel;
		cb.waitTime = 0.0f; cb.dodgeLeft = 0.0f; cb.dodgeCool = 0.0f; cb.dodges = 0;
	}
	auto& health = registry.get<HealthComponent>(cargoShip);
	health.hp = health.maxHp;
	health.invulnerable = 0.0f;

	// Enemy: back on the patrol's first waypoint, calm.
	auto& patrol = registry.get<PatrolComponent>(enemyShip);
	registry.get<TransformComponent>(enemyShip).position = patrol.waypoints[0];
	patrol.current = 1;
	patrol.active = true;
	auto& enemyP = registry.get<PhysicsComponent>(enemyShip);
	enemyP.velocity = Vec3(0.0f, 0.0f, 0.0f);
	enemyP.acceleration = Vec3(0.0f, 0.0f, 0.0f);
	auto& enemyPath = registry.get<PathComponent>(enemyShip);
	enemyPath.hasPath = false;
	enemyPath.waypoints.clear();
	auto& brain = registry.get<EnemyBrainComponent>(enemyShip);
	brain.state = BrainState::Patrol;
	brain.rams = 0;
	std::cout << "--- demo reset ---  (press G to send the cargo ship)" << std::endl;
}

void Scene0::PlanCargoPath(const Vec3& destination) {
	// The cargo ship's brain does the planning now (and re-plans around the enemy). We just give it somewhere to go.
	auto& brain = registry.get<CargoBrainComponent>(cargoShip);
	brain.destination = destination;
	brain.active = true;
	brain.state = CargoState::Travel;
	brain.sinceReplan = 1.0e9f; // plan on the next frame
	brain.waitTime = 0.0f;
	auto& path = registry.get<PathComponent>(cargoShip);
	path.hasPath = false;
	path.finished = false;
	registry.get<SteeringComponent>(cargoShip).arrived = false;
	rawPathDots.clear();
	std::cout << "Cargo ship: heading for (" << destination.x << ", " << destination.z << ")" << std::endl;
}

const char* Scene0::NameOf(entt::entity entity) const {
	if (registry.all_of<CargoShipTag>(entity)) return "cargo ship";
	if (registry.all_of<EnemyShipTag>(entity)) return "enemy ship";
	if (registry.all_of<GoalTag>(entity))      return "goal zone";
	if (registry.all_of<AsteroidTag>(entity))  return "asteroid";
	return "unknown";
}

bool Scene0::OnCreate() {
	switch (renderer->getRendererType()) {
	case RendererType::VULKAN:
	{
		VulkanRenderer* vRenderer;
		vRenderer = dynamic_cast<VulkanRenderer*>(renderer);

		camera = new Camera();
		camera->OnCreate(vRenderer);
		{   // Set the lens here too, so the far plane is the same on every (re)start, whatever Camera::OnCreate does.
			int w = 0, h = 0;
			SDL_GetWindowSizeInPixels(vRenderer->getWindow(), &w, &h);
			lastWidth = w; lastHeight = h;
			camera->SetPerspective(CAMERA_FOV, (h > 0) ? static_cast<float>(w) / static_cast<float>(h) : 16.0f / 9.0f, 0.5f, 1000.0f);
		}

		lights = new Lights();
		lights->OnCreate(vRenderer);

		// ---- shared sphere assets ----
		sphereMesh = vRenderer->LoadModelIndexed(SPHERE_MESH);
		sphereBounds = ComputeObjBounds(SPHERE_MESH);
		std::cout << "Sphere mesh: centre (" << sphereBounds.centre.x << ", " << sphereBounds.centre.y << ", "
			<< sphereBounds.centre.z << ")  radius " << sphereBounds.radius << std::endl;

		asteroidTexture = vRenderer->Create2DTextureImage(ASTEROID_TEXTURE);
		{
			TextureComponent shared; // only used to hand the texture to the builder
			shared.texture = asteroidTexture;
			asteroidDescriptorSetInfo = Actor::CreateDescriptorSet(vRenderer, shared);
		}

		// ---- the asteroid field (same seed = same field every run) ----
		FieldConfig field;
		field.keepClear = { CARGO_START, GOAL_POSITION, ENEMY_START };
		std::vector<AsteroidSpec> asteroids = GenerateAsteroidField(field);
		for (const AsteroidSpec& spec : asteroids) {
			CreateAsteroid(spec);
		}
		{   // The navigation grid: a ship's CENTRE must stay (ship radius + margin + a little slack) away from every asteroid surface.
			std::vector<NavDisc> discs;
			for (const AsteroidSpec& spec : asteroids) { NavDisc d; d.centre = spec.position; d.radius = spec.radius; discs.push_back(d); }
			navGrid.Build(Vec3(-75.0f, PLANE_Y, -45.0f), Vec3(75.0f, PLANE_Y, 45.0f), NAV_CELL_SIZE, SHIP_RADIUS + CARGO_AVOID_MARGIN + NAV_SLACK, discs);
		}
		std::cout << "Asteroids placed: " << asteroids.size() << " of " << field.count << std::endl;

		// ---- the two ships (Mario meshes & textures becuase I do not have ship models at hand) ----
		// Scale each ship so its collision sphere has radius SHIP_RADIUS and encloses the whole mesh.
		const MeshBounds shipBounds = ComputeObjBounds(SHIP_MESH);
		const float shipScale = SHIP_RADIUS / shipBounds.radius;

		cargoShip = CreateActor(vRenderer, SHIP_MESH, CARGO_TEXTURE, CARGO_START, 0.0f);
		registry.get<TransformComponent>(cargoShip).scale = shipScale;
		registry.emplace<CollisionComponent>(cargoShip) = CollisionComponent::MakeSphere(shipBounds.radius, shipBounds.centre);
		registry.emplace<CargoShipTag>(cargoShip);

		// Make the cargo ship steerable: PhysicsComponent (how it moves) + SteeringComponent (what it's trying to do).
		auto& cargoPhysics = registry.emplace<PhysicsComponent>(cargoShip);
		cargoPhysics.useGravity = false;                     // it's in space
		auto& cargoSteering = registry.emplace<SteeringComponent>(cargoShip);
		cargoSteering.maxSpeed = CARGO_MAX_SPEED;
		cargoSteering.maxAcceleration = CARGO_MAX_ACCELERATION;
		cargoSteering.maxTurnRateDegrees = CARGO_TURN_RATE;
		cargoSteering.stopRadius = CARGO_STOP_RADIUS;
		cargoSteering.modelYawOffsetDegrees = CARGO_MODEL_YAW_OFFSET;
		cargoSteering.lockToPlane = true; // 2D demo: the ship never leaves the plane y = planeY
		cargoSteering.planeY = PLANE_Y;
		cargoSteering.heading = Vec3(1.0f, 0.0f, 0.0f); // starts pointing at the goal

		// ...and able to dodge asteroids.
		auto& cargoAvoidance = registry.emplace<AvoidanceComponent>(cargoShip);
		cargoAvoidance.agentRadius = SHIP_RADIUS; // the ship's own collision radius
		cargoAvoidance.margin = CARGO_AVOID_MARGIN;

		registry.emplace<PathComponent>(cargoShip); // routes made by A* are stored here
		{   // Hit points: the enemy rams it. 1 = a single ram destroys the cargo ship.
			auto& hull = registry.emplace<HealthComponent>(cargoShip);
			hull.hp = hull.maxHp = CARGO_HIT_POINTS;
		}
		registry.emplace<CargoBrainComponent>(cargoShip).destination = GOAL_POSITION;   // its mind: travel / evade / wait / dodge

		enemyShip = CreateActor(vRenderer, SHIP_MESH, ENEMY_TEXTURE, ENEMY_START, 0.0f);
		registry.get<TransformComponent>(enemyShip).scale = shipScale;
		registry.emplace<CollisionComponent>(enemyShip) = CollisionComponent::MakeSphere(shipBounds.radius, shipBounds.centre);
		registry.emplace<EnemyShipTag>(enemyShip);

		// The enemy flies a patrol: it has the same kind of "engine" as any ship, plus a loop of waypoints.
		auto& enemyPhysics = registry.emplace<PhysicsComponent>(enemyShip);
		enemyPhysics.useGravity = false;
		auto& enemySteering = registry.emplace<SteeringComponent>(enemyShip);
		enemySteering.maxSpeed = ENEMY_PATROL_SPEED;
		enemySteering.maxAcceleration = CARGO_MAX_ACCELERATION;
		enemySteering.maxTurnRateDegrees = CARGO_TURN_RATE;
		enemySteering.modelYawOffsetDegrees = CARGO_MODEL_YAW_OFFSET;
		enemySteering.arriveAtTarget = false;                // patrols fly through waypoints, they don't stop at them
		enemySteering.lockToPlane = true;
		enemySteering.planeY = PLANE_Y;

		auto& enemyAvoidance = registry.emplace<AvoidanceComponent>(enemyShip);   // the patrol must not hit asteroids either
		enemyAvoidance.agentRadius = SHIP_RADIUS;
		enemyAvoidance.margin = CARGO_AVOID_MARGIN;
		registry.emplace<PathComponent>(enemyShip);          // the patrol gets A* routes between its waypoints
		registry.emplace<EnemyBrainComponent>(enemyShip);    // the mind: patrol / chase / search / recover

		auto& patrol = registry.emplace<PatrolComponent>(enemyShip);
		patrol.cruiseSpeed = ENEMY_PATROL_SPEED;
		patrol.waypoints = Patrol::MakeFigureEight(Vec3(0.0f, PLANE_Y, 0.0f), ENEMY_PATROL_HALF_WIDTH, ENEMY_PATROL_HALF_DEPTH, ENEMY_PATROL_POINTS);
		{   // move any waypoint that landed inside an asteroid out into open space
			std::vector<Avoidance::Obstacle> rocks;
			for (const AsteroidSpec& spec : asteroids) {
				Avoidance::Obstacle o;
				o.centre = spec.position;
				o.radius = spec.radius;
				rocks.push_back(o);
			}
			Patrol::SnapToFreeSpace(patrol.waypoints, rocks, ENEMY_PATROL_CLEARANCE);
		}
		// Start on the circuit, facing the way it will fly.
		registry.get<TransformComponent>(enemyShip).position = patrol.waypoints[0];
		enemySteering.heading = VMath::normalize(patrol.waypoints[1] - patrol.waypoints[0]);
		patrol.current = 1;

		// ---- the goal: no model, just an invisible zone (it shows up as a yellow cage) ----
		goal = registry.create();
		auto& goalTransform = registry.emplace<TransformComponent>(goal);
		goalTransform.position = GOAL_POSITION;
		goalTransform.rotationMatrix = MMath::rotate(0.0f, Vec3(0.0f, 1.0f, 0.0f));
		registry.emplace<CollisionComponent>(goal) = CollisionComponent::MakeSphere(GOAL_RADIUS);
		registry.emplace<GoalTag>(goal);
		registry.emplace<StaticTag>(goal);

		{
			DescriptorSetBuilder descriptorSetBuilder(vRenderer->getDevice());
			descriptorSetBuilder.add(0, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, VK_SHADER_STAGE_VERTEX_BIT, 1, camera->getCameraUBO());
			descriptorSetBuilder.add(1, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 1, lights->getLightsUBO());
			cameraDescriptorSetInfo = descriptorSetBuilder.BuildDescriptorSet(vRenderer->getNumSwapchains());
		}

		actorDescriptorSetLayoutArray.push_back(cameraDescriptorSetInfo.descriptorSetLayout);
		actorDescriptorSetLayoutArray.push_back(asteroidDescriptorSetInfo.descriptorSetLayout);
		pipelineInfo = vRenderer->CreateGraphicsPipeline(actorDescriptorSetLayoutArray, "./Shaders/multiPhong.vert.spv", "./Shaders/multiPhong.frag.spv");

		debugPipelineInfo = vRenderer->CreateGraphicsPipeline({ cameraDescriptorSetInfo.descriptorSetLayout },
			"./Shaders/Debug.vert.spv", "./Shaders/Debug.frag.spv", nullptr, nullptr, nullptr, true, false);
	}
	break;

	case RendererType::OPENGL:
		break;
	}

	return true;
}

void Scene0::HandleEvents(const SDL_Event& sdlEvent) {

	switch (sdlEvent.type) {
	case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED: {
		// Rebuild the swapchain (and what hangs off it) for the new size. The camera's aspect ratio is fixed up in
		// Update() every frame, so it also stays right if the size change is noticed somewhere else (e.g. in Render()).
		if (renderer->getRendererType() == RendererType::VULKAN) {
			dynamic_cast<VulkanRenderer*>(renderer)->RecreateSwapChain();
		}
		break;
	}
	case SDL_EVENT_MOUSE_MOTION:
		if (sdlEvent.motion.state & SDL_BUTTON_RMASK) {        // hold the RIGHT mouse button and drag to orbit
			orbitCamera.Rotate(sdlEvent.motion.xrel, sdlEvent.motion.yrel);
		}
		break;
	case SDL_EVENT_MOUSE_WHEEL:                                // scroll to zoom
		orbitCamera.Zoom(sdlEvent.wheel.y);
		break;
	case SDL_EVENT_MOUSE_BUTTON_DOWN:
		// LEFT click = "fly there". A click is a ray from the camera through that pixel; we land it on the invisible
		// horizontal plane at height PLANE_Y (the demo is flat, so that is just the plane everything lives on).
		if (sdlEvent.button.button == SDL_BUTTON_LEFT && renderer->getRendererType() == RendererType::VULKAN) {
			VulkanRenderer* vRenderer = dynamic_cast<VulkanRenderer*>(renderer);
			int w = 0, h = 0;
			SDL_GetWindowSizeInPixels(vRenderer->getWindow(), &w, &h);   // pixels, like the mouse coordinates and the swapchain
			if (w > 0 && h > 0) {
				const Vec3 eye = orbitCamera.EyePosition();
				const Vec3 dir = orbitCamera.MouseRayDirection(sdlEvent.button.x, sdlEvent.button.y,
					static_cast<float>(w), static_cast<float>(h), CAMERA_FOV);
				if (std::fabs(dir.y) > 1.0e-4f) {                       // a ray parallel to the plane never hits it
					const float t = (PLANE_Y - eye.y) / dir.y;     // how far along the ray the plane is
					if (t > 0.0f && t < 1000.0f) {                      // in front of the camera, and not absurdly far
						const Vec3 clicked = eye + t * dir;
						std::cout << "Target set: (" << clicked.x << ", " << clicked.z << ")" << std::endl;
						PlanCargoPath(clicked);              // A* finds the route; the ship then follows it
					}
				}
			}
		}
		break;
	case SDL_EVENT_KEY_DOWN:
		if (!sdlEvent.key.repeat) {
			if (sdlEvent.key.key == SDLK_C) colliderDrawMode = (colliderDrawMode + 1) % 3; // C: cycle the collision cages
			if (sdlEvent.key.key == SDLK_R) orbitCamera = OrbitCamera(); // R: reset the camera
			if (sdlEvent.key.key == SDLK_G) PlanCargoPath(GOAL_POSITION); // G: cargo ship, go to the goal
			if (sdlEvent.key.key == SDLK_E) { // E: cargo ship evasion on / off
				auto& cb = registry.get<CargoBrainComponent>(cargoShip);
				cb.evasionEnabled = !cb.evasionEnabled;
				std::cout << "Cargo ship evasion: " << (cb.evasionEnabled ? "ON" : "OFF (it ignores the enemy)") << std::endl;
			}
			if (sdlEvent.key.key == SDLK_T) ResetDemo(); // T: reset the demo
			if (sdlEvent.key.key == SDLK_B) showBrainDebug = !showBrainDebug; // B: enemy sight circle / aim point
			if (sdlEvent.key.key == SDLK_P) showPath = !showPath; // P: show / hide the planned route
			if (sdlEvent.key.key == SDLK_V) showAvoidanceDebug = !showAvoidanceDebug; // V: show / hide the avoidance debug markers
		}
		break;
	}
}

void Scene0::Update(const float deltaTime) {
	// Order matters:
	{ // The enemy decides first: can it see the cargo ship? chase? ram?
		const BrainEvents ev = EnemyBrainSystem::Update(registry, deltaTime, navGrid);
		if (ev.spotted)   std::cout << "ENEMY: spotted the cargo ship! Intercepting." << std::endl;
		if (ev.lostSight) std::cout << "ENEMY: lost sight, heading to the last known position." << std::endl;
		if (ev.gaveUp)    std::cout << "ENEMY: gave up, back on patrol." << std::endl;
		if (ev.rammed) {
			auto& health = registry.get<HealthComponent>(cargoShip);
			if (health.invulnerable <= 0.0f) {
				health.hp--;
				health.invulnerable = 2.0f;
				if (health.hp > 0) std::cout << "RAMMED! Cargo hull " << health.hp << " / " << health.maxHp << std::endl;
				else std::cout << "RAMMED! The cargo ship has been caught." << std::endl;
			}
		}
	}
	{   // The cargo ship decides: dodge / evade / wait / travel.
		const CargoEvents ev = CargoBrainSystem::Update(registry, deltaTime, navGrid);
		if (ev.startedEvading) std::cout << "CARGO: enemy range ahead! Getting out of its detection range." << std::endl;
		if (ev.safe)           std::cout << "CARGO: clear of its range, holding position." << std::endl;
		if (ev.resumed)        std::cout << "CARGO: the way is clear, back on course." << std::endl;
		if (ev.gaveUpWaiting)  std::cout << "CARGO: waited long enough, going anyway." << std::endl;
		if (ev.dodged)         std::cout << "CARGO: dodge!" << std::endl;
	}
	{   // Win / lose checks for the cargo ship.
		auto& health = registry.get<HealthComponent>(cargoShip);
		health.invulnerable = std::max(0.0f, health.invulnerable - deltaTime);
		if (!registry.all_of<MissionOverTag>(cargoShip)) {
			const Vec3 p = registry.get<TransformComponent>(cargoShip).position;
			const float gx = p.x - GOAL_POSITION.x, gz = p.z - GOAL_POSITION.z;
			const bool delivered = (gx * gx + gz * gz) < GOAL_RADIUS * GOAL_RADIUS;
			if (delivered || health.hp <= 0) {
				registry.emplace<MissionOverTag>(cargoShip);
				auto& s = registry.get<SteeringComponent>(cargoShip);
				s.hasTarget = false;
				registry.get<PathComponent>(cargoShip).hasPath = false;
				registry.get<CargoBrainComponent>(cargoShip).active = false;
				std::cout << (delivered ? "*** CARGO DELIVERED ***" : "*** CARGO SHIP DESTROYED ***") << "   (T = reset)" << std::endl;
			}
		}
	}
	PatrolSystem::Update(registry, deltaTime, &navGrid); // -2. patrols: next waypoint (and an A* route to it)
	PathFollowSystem::Update(registry); // -1. ships with an A* route: aim at the current waypoint
	AvoidanceSystem::Update(registry, deltaTime); // 0. look ahead: which asteroids are in each ship's way?
	SteeringSystem::Update(registry, deltaTime); // 1. decide how each steered ship should accelerate (goal + swerve)
	PhysicsSystem::Update(registry, deltaTime); // 2. accelerate and move
	SteeringSystem::LateUpdate(registry, deltaTime); // 3. speed limit, and turn the nose towards where it's heading
	TransformSystem::Update(registry, deltaTime); // 4. build the model matrices (then ask "who's touching whom?")

	// The camera only STORES its new view here. The GPU copy is written in Render(), once the GPU is idle.
	camera->SetView(orbitCamera.ViewMatrix());

	// Keep the lens matched to the window's CURRENT shape (cheap: only does anything when the size actually changed).
	if (VulkanRenderer* vRenderer = dynamic_cast<VulkanRenderer*>(renderer)) {
		int w = 0, h = 0;
		SDL_GetWindowSizeInPixels(vRenderer->getWindow(), &w, &h);
		if (w > 0 && h > 0 && (w != lastWidth || h != lastHeight)) {
			camera->SetPerspective(CAMERA_FOV, static_cast<float>(w) / static_cast<float>(h), 0.5f, 1000.0f);
			lastWidth = w;
			lastHeight = h;
		}
	}

	// Collisions: print only when a contact STARTS or ENDS, so the console doesn't flood.
	std::set<std::pair<uint32_t, uint32_t>> contactsNow;
	for (const CollisionPair& pair : CollisionSystem::Update(registry)) {
		uint32_t a = static_cast<uint32_t>(entt::to_integral(pair.a));
		uint32_t b = static_cast<uint32_t>(entt::to_integral(pair.b));
		if (a > b) std::swap(a, b);
		contactsNow.insert({ a, b });
	}
	for (const auto& c : contactsNow) {
		if (!activeContacts.count(c)) {
			std::cout << "Collision STARTED: " << NameOf(static_cast<entt::entity>(c.first)) << " <-> "
				<< NameOf(static_cast<entt::entity>(c.second)) << std::endl;
		}
	}
	for (const auto& c : activeContacts) {
		if (!contactsNow.count(c)) {
			std::cout << "Collision ENDED:   " << NameOf(static_cast<entt::entity>(c.first)) << " <-> "
				<< NameOf(static_cast<entt::entity>(c.second)) << std::endl;
		}
	}
	activeContacts = contactsNow;
}

void Scene0::Render() const {
	switch (renderer->getRendererType()) {

	case RendererType::VULKAN: {
		VulkanRenderer* vRenderer;
		vRenderer = dynamic_cast<VulkanRenderer*>(renderer);

		vRenderer->RecordCommandBuffers(Recording::START);   // (this waits for the GPU to go idle first)

		// Safe to rewrite the camera buffers now: the GPU isn't using them. If this were done in Update(), the GPU could
		// still be reading last frame's copy while we overwrite it.
		camera->UploadUBO(vRenderer);

		vRenderer->BindPipeline(pipelineInfo.pipeline);
		vRenderer->BindDescriptorSet(pipelineInfo.pipelineLayout, cameraDescriptorSetInfo.descriptorSet, 0);

		// "Give me every entity that has a transform, a mesh and a shader component", then draw each one.
		auto view = registry.view<TransformComponent, MeshComponent, ShaderComponent>();
		for (auto entity : view) {
			Actor::Render(vRenderer, pipelineInfo,
				view.get<TransformComponent>(entity),
				view.get<MeshComponent>(entity),
				view.get<ShaderComponent>(entity));
		}

		// ---- wireframe: collision cages, plus a white marker where the cargo ship was told to go ----
		const auto& cargoSteer = registry.get<SteeringComponent>(cargoShip);
		const auto& cargoAvoid = registry.get<AvoidanceComponent>(cargoShip);
		const bool showMarker = cargoSteer.hasTarget;
		if (colliderDrawMode != 0 || showMarker) {
			vRenderer->BindPipeline(debugPipelineInfo.pipeline);
			vRenderer->BindDescriptorSet(debugPipelineInfo.pipelineLayout, cameraDescriptorSetInfo.descriptorSet, 0);

			if (colliderDrawMode != 0) {
				auto colliders = registry.view<TransformComponent, CollisionComponent>();
				for (auto entity : colliders) {
					const bool isAsteroid = registry.all_of<AsteroidTag>(entity);
					const bool isThreat = showAvoidanceDebug && cargoAvoid.threatened
						&& static_cast<uint32_t>(entt::to_integral(entity)) == cargoAvoid.threatEntity;
					if (colliderDrawMode == 1 && isAsteroid && !isThreat) continue;   // mode 1: skip the asteroid cages (except the one being dodged)

					// The SAME world-space shape the collision test uses, so what you see here IS what collides.
					Collision::WorldShape world = Collision::ToWorld(colliders.get<TransformComponent>(entity),
						colliders.get<CollisionComponent>(entity));
					const Collision::WorldSphere* sphere = std::get_if<Collision::WorldSphere>(&world);
					if (!sphere) continue;                                  // only sphere colliders can be drawn (we only have a sphere mesh)

					Vec4 colour(0.5f, 0.5f, 0.5f, 1.0f);                    // asteroids: grey
					if (registry.all_of<CargoShipTag>(entity)) {                                           // cargo: colour shows what it's doing
						switch (registry.get<CargoBrainComponent>(entity).state) {
						case CargoState::Travel: colour = Vec4(0.0f, 1.0f, 0.0f, 1.0f); break;    // green: travelling
						case CargoState::Evade:  colour = Vec4(1.0f, 0.65f, 0.0f, 1.0f); break;   // amber: escaping its range
						case CargoState::Wait:   colour = Vec4(0.2f, 0.5f, 1.0f, 1.0f); break;    // blue: holding still
						case CargoState::Dodge:  colour = Vec4(1.0f, 1.0f, 1.0f, 1.0f); break;    // white: dodging
						}
					}
					if (registry.all_of<EnemyShipTag>(entity)) {                                         // enemy: colour shows what it's thinking
						switch (registry.get<EnemyBrainComponent>(entity).state) {
						case BrainState::Patrol:  colour = Vec4(1.0f, 0.2f, 0.2f, 1.0f); break;   // red: patrolling
						case BrainState::Chase:   colour = Vec4(0.8f, 0.2f, 1.0f, 1.0f); break;   // purple: chasing
						case BrainState::Search:  colour = Vec4(1.0f, 0.5f, 0.8f, 1.0f); break;   // pink: searching
						case BrainState::Recover: colour = Vec4(0.5f, 0.1f, 0.1f, 1.0f); break;   // dark red: just rammed
						}
					}
					if (registry.all_of<GoalTag>(entity))      colour = Vec4(1.0f, 0.9f, 0.0f, 1.0f);   // goal: yellow
					if (isThreat)                              colour = Vec4(1.0f, 0.5f, 0.0f, 1.0f);   // the asteroid being dodged: orange

					Actor::RenderDebugSphere(vRenderer, debugPipelineInfo, sphereMesh, sphereBounds,
						sphere->centre, sphere->radius, colour);
				}
			}

			// A* route: yellow-ish... small CYAN squares = raw A* squares (every 6th), white dots = the smoothed waypoints followed.
			if (showPath) {
				const auto& route = registry.get<PathComponent>(cargoShip);
				for (const Vec3& p : rawPathDots) {
					Actor::RenderDebugSphere(vRenderer, debugPipelineInfo, sphereMesh, sphereBounds, p, 0.25f, Vec4(0.0f, 0.8f, 1.0f, 1.0f));
				}
				for (size_t k = route.current; k < route.waypoints.size() && route.hasPath; k++) {
					Actor::RenderDebugSphere(vRenderer, debugPipelineInfo, sphereMesh, sphereBounds, route.waypoints[k], 0.7f, Vec4(1.0f, 1.0f, 1.0f, 1.0f));
				}
			}

			// Enemy brain: a big circle for its sight range, and where it is aiming (the intercept point).
			if (showBrainDebug) {
				const auto& brain = registry.get<EnemyBrainComponent>(enemyShip);
				const Vec3 enemyPos = registry.get<TransformComponent>(enemyShip).position;
				Actor::RenderDebugSphere(vRenderer, debugPipelineInfo, sphereMesh, sphereBounds,
					enemyPos, brain.sightRadius, Vec4(0.35f, 0.1f, 0.1f, 1.0f));
				const auto& cargoBrain = registry.get<CargoBrainComponent>(cargoShip);
				if (cargoBrain.enemyKnown) {     // the zone the cargo ship is steering clear of (the enemy's sight range + a safety margin)
					Actor::RenderDebugSphere(vRenderer, debugPipelineInfo, sphereMesh, sphereBounds,
						cargoBrain.zoneCentre, cargoBrain.zoneRadius, Vec4(0.9f, 0.55f, 0.0f, 1.0f));
				}
				if (brain.state == BrainState::Chase || brain.state == BrainState::Search) {
					Actor::RenderDebugSphere(vRenderer, debugPipelineInfo, sphereMesh, sphereBounds,
						brain.aimPoint, 0.9f, Vec4(0.8f, 0.2f, 1.0f, 1.0f));
				}
			}

			// Enemy patrol route: small red dots on the waypoints, the next one slightly bigger.
			if (showAvoidanceDebug) {
				const auto& patrol = registry.get<PatrolComponent>(enemyShip);
				for (size_t k = 0; k < patrol.waypoints.size(); k++) {
					Actor::RenderDebugSphere(vRenderer, debugPipelineInfo, sphereMesh, sphereBounds,
						patrol.waypoints[k], (k == patrol.current) ? 0.8f : 0.4f, Vec4(1.0f, 0.2f, 0.2f, 1.0f));
				}
			}

			if (showMarker) {
				Actor::RenderDebugSphere(vRenderer, debugPipelineInfo, sphereMesh, sphereBounds,
					cargoSteer.target, 0.6f, Vec4(1.0f, 1.0f, 1.0f, 1.0f));   // white
				if (showAvoidanceDebug) {                                    // cyan dot = how far ahead the ship is looking
					Actor::RenderDebugSphere(vRenderer, debugPipelineInfo, sphereMesh, sphereBounds,
						cargoAvoid.probeEnd, 0.4f, Vec4(0.0f, 1.0f, 1.0f, 1.0f));
					// Whiskers: magenta dots at their tips (bigger while that whisker is touching an asteroid's zone).
					Actor::RenderDebugSphere(vRenderer, debugPipelineInfo, sphereMesh, sphereBounds,
						cargoAvoid.whiskerEndL, cargoAvoid.whiskerHitL ? 0.6f : 0.3f, Vec4(1.0f, 0.0f, 1.0f, 1.0f));
					Actor::RenderDebugSphere(vRenderer, debugPipelineInfo, sphereMesh, sphereBounds,
						cargoAvoid.whiskerEndR, cargoAvoid.whiskerHitR ? 0.6f : 0.3f, Vec4(1.0f, 0.0f, 1.0f, 1.0f));
				}
			}
		}

		vRenderer->RecordCommandBuffers(Recording::STOP);
		vRenderer->Render();
		break;
	}

	case RendererType::OPENGL:
		OpenGLRenderer* glRenderer;
		glRenderer = dynamic_cast<OpenGLRenderer*>(renderer);
		glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
		glEnable(GL_DEPTH_TEST);
		glEnable(GL_CULL_FACE);
		glUseProgram(0);
		break;
	}
}

void Scene0::OnDestroy() {
	VulkanRenderer* vRenderer;
	vRenderer = dynamic_cast<VulkanRenderer*>(renderer);
	if (vRenderer) {
		vkDeviceWaitIdle(vRenderer->getDevice()); // make sure the GPU isn't still using anything
		vRenderer->DestroyCommandBuffers();
		vRenderer->DestroyPipeline(pipelineInfo);
		vRenderer->DestroyPipeline(debugPipelineInfo);

		// Free the ships' own GPU stuff. (Asteroids have no TextureComponent, so they're skipped here on purpose.)
		auto view = registry.view<TextureComponent, ShaderComponent, MeshComponent>();
		for (auto entity : view) {
			Actor::OnDestroy(vRenderer,
				view.get<TextureComponent>(entity),
				view.get<ShaderComponent>(entity),
				view.get<MeshComponent>(entity));
		}
		registry.clear();

		// The shared pieces, each freed exactly once.
		vRenderer->DestroyDescriptorSet(asteroidDescriptorSetInfo);
		vRenderer->DestroySampler2D(asteroidTexture);
		vRenderer->DestroyIndexedMesh(sphereMesh);

		vRenderer->DestroyDescriptorSet(cameraDescriptorSetInfo);
		vRenderer->DestroyUBO(lights->getLightsUBO());
		vRenderer->DestroyUBO(camera->getCameraUBO());
		delete lights;
		delete camera;
	}
}