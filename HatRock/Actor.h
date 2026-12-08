#pragma once
#include <Matrix.h>
#include <Quaternion.h>
#include "DescriptorSetBuilder.h"
#include "VulkanRenderer.h"
#include "CoreStructs.h"
#include "TextureComponent.h"
#include "MeshComponent.h"
#include "ShaderComponent.h"
#include "TransformComponent.h"
#include "MeshBounds.h"

using namespace MATH;

// With ECS, the data lives in components (position, mesh, texture, descriptor set) stored in the registry.
// "Actor" is now just a toolbox of functions that know how to do the Vulkan work for an entity's components.
// There is no Actor object any more, so every function is static and is handed the components it needs.
class Actor {
public:
    // Build the descriptor set (the "which texture should the shader look at" note) for one entity.
    static DescriptorSetInfo CreateDescriptorSet(VulkanRenderer* vRenderer, TextureComponent& texture);

    // Draw one entity into the current frame.
    static void Render(VulkanRenderer* vRenderer, const PipelineInfo& pipelineInfo, const TransformComponent& transform, const MeshComponent& mesh, const ShaderComponent& shader);

    // Give back everything this entity put on the GPU.
    static void OnDestroy(VulkanRenderer* vRenderer, TextureComponent& texture, ShaderComponent& shader, MeshComponent& mesh);

    static void RenderDebugSphere(VulkanRenderer* vRenderer, const PipelineInfo& pipelineInfo,
        const IndexedVertexBuffer& sphereMesh, const MeshBounds& bounds,
        const Vec3& centre, float radius, const Vec4& colour);
};