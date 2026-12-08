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

#include <set>

using namespace MATH;

/// Forward declarations 
union SDL_Event;


class Scene0 : public Scene {
private:

	Renderer* renderer;
	Camera* camera;
	Lights* lights;

	//std::vector<Actor*> actors;
	entt::registry registry; // EnTT operates through its own registry system for actor creation and deletion;
	DescriptorSetInfo cameraDescriptorSetInfo;
	std::vector<VkDescriptorSetLayout> actorDescriptorSetLayoutArray;

	PipelineInfo pipelineInfo;
	CommandBufferData commandBufferData;

	//Actor* mario;
	//Actor* luigi;
	entt::entity mario = entt::null;
	entt::entity luigi = entt::null;
	float rotation = 0.0f;

	std::set<std::pair<uint32_t, uint32_t>> activeContacts;

	IndexedVertexBuffer debugSphereMesh;      // the one sphere model, shared by every collider
	MeshBounds          debugSphereBounds;    // its measured centre and radius
	PipelineInfo        debugPipelineInfo;    // wireframe + flat colour + no depth test
	bool                drawColliders = true; // flip to false to hide the wire spheres

public:

	explicit Scene0(Renderer* renderer_);
	virtual ~Scene0();

	entt::entity CreateActor(VulkanRenderer* vRenderer, const char* meshFile, const char* texFile, Vec3 pos, float yawDeg);

	virtual bool OnCreate() override;
	virtual void OnDestroy() override;
	virtual void Update(const float deltaTime) override;
	virtual void Render() const override;
	virtual void HandleEvents(const SDL_Event& sdlEvent) override;
};


#endif // SCENE0_H