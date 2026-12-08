#include <glew.h>
#include <iostream>
#include "Debug.h"
#include "Scene0.h"
#include <MMath.h>
#include "VulkanRenderer.h"
#include "OpenGLRenderer.h"

Scene0::Scene0(Renderer* renderer_) :
	Scene(nullptr), renderer(renderer_) {
	Debug::Info("Created Scene0: ", __FILE__, __LINE__);
}

Scene0::~Scene0() {
}

// One function that builds a complete "actor" entity.
entt::entity Scene0::CreateActor(VulkanRenderer* vRenderer, const char* meshFile, const char* texFile, Vec3 pos, float yawDeg) {
	entt::entity entity = registry.create(); // Create registry of entities;
	auto& transform = registry.emplace<TransformComponent>(entity); // Create a TransformComponent and associate it with the entity
	transform.position = pos; // Assign the position to the TransformComponent
	transform.rotationMatrix = MMath::rotate(yawDeg, Vec3(0.0f, 1.0f, 0.0f)); // Assign the rotation to the TransformComponent
	registry.emplace<MeshComponent>(entity).mesh = vRenderer->LoadModelIndexed(meshFile); // Create a MeshComponent and associate it with the entity, then assign the mesh to the MeshComponent
	auto& texture = registry.emplace<TextureComponent>(entity); // Create a TextureComponent and associate it with the entity
	texture.texture = vRenderer->Create2DTextureImage(texFile); // Assign the texture to the TextureComponent
	registry.emplace<ShaderComponent>(entity).descriptorSetInfo = Actor::CreateDescriptorSet(vRenderer, texture); // Create a ShaderComponent and associate it with the entity, then assign the descriptor set to the ShaderComponent

	return entity; 
}

bool Scene0::OnCreate() {
	switch (renderer->getRendererType()) {
	case RendererType::VULKAN:
	{
		VulkanRenderer* vRenderer;
		vRenderer = dynamic_cast<VulkanRenderer*>(renderer);

		VkPhysicalDeviceProperties deviceProperties;
		vkGetPhysicalDeviceProperties(vRenderer->getPhysicalDevice(), &deviceProperties); // !possibly make this a Singleton !
		uint32_t maxPushConstantSize = deviceProperties.limits.maxPushConstantsSize;
		std::cout << "Max Push Constant Size: " << maxPushConstantSize << " bytes" << std::endl;

		camera = new Camera();
		camera->OnCreate(vRenderer);

		lights = new Lights();
		lights->OnCreate(vRenderer);

		mario = CreateActor(vRenderer, "./Assets/meshes/Mario.obj", "./Assets/textures/mario_fire.png", Vec3(0, 0, 0), 0.0f);
		luigi = CreateActor(vRenderer, "./Assets/meshes/Mario.obj", "./Assets/textures/mario_mime.png", Vec3(2, 0, 0), 180.0f);

		// Mario: a capsule standing upright (its two end balls are 0.8 above and below the origin).
		//registry.emplace<CollisionComponent>(mario);
		//registry.get<CollisionComponent>(mario) = CollisionComponent::MakeCapsule(0.5f, Vec3(0.0f, -0.8f, 0.0f), Vec3(0.0f, 0.8f, 0.0f));

		//// Luigi: a box (half-sizes: 0.6 wide, 1.2 tall, 0.4 deep).
		//registry.emplace<CollisionComponent>(luigi);
		//registry.get<CollisionComponent>(luigi) = CollisionComponent::MakeBox(Vec3(0.6f, 1.2f, 0.4f));

		registry.emplace<CollisionComponent>(mario) = CollisionComponent::MakeSphere(0.4f);
		registry.emplace<CollisionComponent>(luigi) = CollisionComponent::MakeSphere(0.4f);

		auto& luigiPhysics = registry.emplace<PhysicsComponent>(luigi);
		luigiPhysics.velocity = Vec3(-1.0f, 0.0f, 0.0f);
		luigiPhysics.useGravity = false;
		// To see gravity instead, give an entity a PhysicsComponent and leave useGravity = true: it falls until y = -3.

		{ // set 0 
			DescriptorSetBuilder descriptorSetBuilder(vRenderer->getDevice()); // get the device from the renderer, and pass it to the descriptorSetBuilder constructor
			descriptorSetBuilder.add(0, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, VK_SHADER_STAGE_VERTEX_BIT, 1, camera->getCameraUBO()); // add a descriptor to the builder, binding point 0, type uniform buffer, stage flags vertex shader, count 1, and pass the camera UBO
			descriptorSetBuilder.add(1, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 1, lights->getLightsUBO()); // add another descriptor to the builder, binding point 1, type uniform buffer, stage flags vertex shader and fragment shader, count 1, and pass the lights UBO
			cameraDescriptorSetInfo = descriptorSetBuilder.BuildDescriptorSet(vRenderer->getNumSwapchains()); // build the descriptor set, and pass the number of swapchains to the builder
		}

		/// Pipeline layout: set 0 = camera/lights, set 1 = a texture. Every entity's descriptor set has the same layout, so Mario's layout stands in for all of them
		actorDescriptorSetLayoutArray.push_back(cameraDescriptorSetInfo.descriptorSetLayout);
		actorDescriptorSetLayoutArray.push_back(registry.get<ShaderComponent>(mario).descriptorSetInfo.descriptorSetLayout);

		pipelineInfo = vRenderer->CreateGraphicsPipeline(actorDescriptorSetLayoutArray, "./Shaders/multiPhong.vert.spv", "./Shaders/multiPhong.frag.spv"); // need to recompile these for assignment 1
		//pipelineInfo = vRenderer->CreateGraphicsPipeline(actorDescriptorSetLayoutArray, "./Shaders/multiPhong.vert.spv", "./Shaders/multiPhong.frag.spv", nullptr, nullptr, nullptr, true, true);

		debugSphereMesh = vRenderer->LoadModelIndexed("./Assets/meshes/Sphere.obj");
		debugSphereBounds = ComputeObjBounds("./Assets/meshes/Sphere.obj");
		std::cout << "Debug sphere mesh: centre (" << debugSphereBounds.centre.x << ", " << debugSphereBounds.centre.y << ", "
			<< debugSphereBounds.centre.z << ")  radius " << debugSphereBounds.radius << std::endl;   // sanity check

		// Camera set only (the debug shader needs nothing else). Wireframe ON, depth test OFF.
		debugPipelineInfo = vRenderer->CreateGraphicsPipeline({ cameraDescriptorSetInfo.descriptorSetLayout },
			"./Shaders/debug.vert.spv", "./Shaders/debug.frag.spv", nullptr, nullptr, nullptr, true, false);

	}
	break;

	case RendererType::OPENGL:
		break;
	}

	return true;
}

void Scene0::HandleEvents(const SDL_Event& sdlEvent) {

	switch (sdlEvent.type) {
	case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
		printf("size changed %d %d\n", sdlEvent.window.data1, sdlEvent.window.data2);
		float aspectRatio = static_cast<float>(sdlEvent.window.data1) / static_cast<float>(sdlEvent.window.data2);
		///camera->Perspective(45.0f, aspectRatio, 0.5f, 20.0f);
		if (renderer->getRendererType() == RendererType::VULKAN) {
			dynamic_cast<VulkanRenderer*>(renderer)->RecreateSwapChain();
		}
		break;
	}

}

void Scene0::Update(const float deltaTime) {
	rotation += 90.0f * deltaTime;
	
	// Spin Mario. Only the rotation is set here; the system below turns it into a model matrix.
	registry.get<TransformComponent>(mario).rotationMatrix = MMath::rotate(rotation, Vec3(0, 1, 0)); // Rotate Mario around the Y-axis
	PhysicsSystem::Update(registry, deltaTime);
	TransformSystem::Update(registry, deltaTime); // physics integration + modelMatrix, in one place


	std::set<std::pair<uint32_t, uint32_t>> contactsNow;
	for (const CollisionPair& pair : CollisionSystem::Update(registry)) {
		uint32_t a = static_cast<uint32_t>(entt::to_integral(pair.a));
		uint32_t b = static_cast<uint32_t>(entt::to_integral(pair.b));
		if (a > b) std::swap(a, b);
		contactsNow.insert({ a, b });
	}
	for (const auto& c : contactsNow)    if (!activeContacts.count(c)) std::cout << "Collision STARTED: entities " << c.first << " and " << c.second << std::endl;
	for (const auto& c : activeContacts) if (!contactsNow.count(c))    std::cout << "Collision ENDED:   entities " << c.first << " and " << c.second << std::endl;
	activeContacts = contactsNow;
}

void Scene0::Render() const {
	switch (renderer->getRendererType()) {

	case RendererType::VULKAN: {
		VulkanRenderer* vRenderer;
		vRenderer = dynamic_cast<VulkanRenderer*>(renderer);


		vRenderer->RecordCommandBuffers(Recording::START); // tell the commandBuffers (plural, keep that in mind) to start recording; Then send it a bunch of commands
		vRenderer->BindPipeline(pipelineInfo.pipeline); // go bind the pipeline
		vRenderer->BindDescriptorSet(pipelineInfo.pipelineLayout, cameraDescriptorSetInfo.descriptorSet, 0); // next go bind a descriptor set(s) to the pipeline layout; This is a vector of descriptor sets, so we can bind more than 1 at a time
		
		// "Give me every entity that has a transform, a mesh and a shader component", then draw each one.
		auto view = registry.view<TransformComponent, MeshComponent, ShaderComponent>();
		for (auto entity : view) {
			Actor::Render(vRenderer, pipelineInfo,
				view.get<TransformComponent>(entity),
				view.get<MeshComponent>(entity),
				view.get<ShaderComponent>(entity));
		}

		if (drawColliders) {
			vRenderer->BindPipeline(debugPipelineInfo.pipeline);
			// Re-bind set 0 after changing pipeline (the debug layout only has set 0), to be safe.
			vRenderer->BindDescriptorSet(debugPipelineInfo.pipelineLayout, cameraDescriptorSetInfo.descriptorSet, 0);

			auto colliders = registry.view<TransformComponent, CollisionComponent>();
			for (auto entity : colliders) {
				// The SAME world-space shape the collision test uses: whatever you see here IS what collides.
				Collision::WorldShape world = Collision::ToWorld(colliders.get<TransformComponent>(entity),
					colliders.get<CollisionComponent>(entity));
				// We only have a sphere mesh, so only sphere colliders are drawn; other shapes are skipped.
				if (const auto* sphere = std::get_if<Collision::WorldSphere>(&world)) {
					Actor::RenderDebugSphere(vRenderer, debugPipelineInfo, debugSphereMesh, debugSphereBounds,
						sphere->centre, sphere->radius, Vec4(0.0f, 1.0f, 0.0f, 1.0f));   // green
				}
			}
		}

		vRenderer->RecordCommandBuffers(Recording::STOP); // Then turn the recorder off and submit it
		vRenderer->Render();
		break;
	}

	case RendererType::OPENGL:
		OpenGLRenderer* glRenderer;
		glRenderer = dynamic_cast<OpenGLRenderer*>(renderer);
		/// Clear the screen
		glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
		glEnable(GL_DEPTH_TEST);
		glEnable(GL_CULL_FACE);
		/// Draw your scene here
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
		
		// Free every entity's GPU stuff BEFORE the registry is cleared (clear() only forgets the handles, it doesn't free them).
		auto view = registry.view<TextureComponent, ShaderComponent, MeshComponent>();
		for (auto entity : view) {
			Actor::OnDestroy(vRenderer,
				view.get<TextureComponent>(entity),
				view.get<ShaderComponent>(entity),
				view.get<MeshComponent>(entity));
		}

		vRenderer->DestroyPipeline(debugPipelineInfo);
		vRenderer->DestroyIndexedMesh(debugSphereMesh);

		// Remove all entities and their components
		registry.clear();
		vRenderer->DestroyDescriptorSet(cameraDescriptorSetInfo);
		vRenderer->DestroyUBO(lights->getLightsUBO());
		vRenderer->DestroyUBO(camera->getCameraUBO()); // dis
		delete lights;
		delete camera;
	}


}

