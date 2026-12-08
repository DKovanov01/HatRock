#include "Actor.h"

// Same code as old Actor::OnCreate, but it works on a texture component instead of a member variable
DescriptorSetInfo Actor::CreateDescriptorSet(VulkanRenderer* vRenderer, TextureComponent& texture) {
    DescriptorSetBuilder descriptorSetBuilder(vRenderer->getDevice());
    descriptorSetBuilder.add(0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_SHADER_STAGE_FRAGMENT_BIT, 1, &texture.texture);
    return descriptorSetBuilder.BuildDescriptorSet(vRenderer->getNumSwapchains());
}

// Same four steps as your old Actor::Render, reading from components instead of members.
void Actor::Render(VulkanRenderer* vRenderer, const PipelineInfo& pipelineInfo,
    const TransformComponent& transform, const MeshComponent& mesh, const ShaderComponent& shader) {
    vRenderer->BindMesh(mesh.mesh);                                                                         // what model
    vRenderer->BindDescriptorSet(pipelineInfo.pipelineLayout, shader.descriptorSetInfo.descriptorSet, 1);   // what texture (set 1)
    vRenderer->SetPushConstant(pipelineInfo, transform.modelMatrix);                                        // where it is
    vRenderer->DrawIndexed(mesh.mesh);                                                                      // draw it
}


// Note: registry.clear() does not do this for you. A component is just a little struct holding Vulkan handles; the GPU memory behind them has to be freed by hand or it leaks
void Actor::OnDestroy(VulkanRenderer* vRenderer, TextureComponent& texture,
    ShaderComponent& shader, MeshComponent& mesh) {
    vRenderer->DestroyDescriptorSet(shader.descriptorSetInfo);
    vRenderer->DestroySampler2D(texture.texture);
    vRenderer->DestroyIndexedMesh(mesh.mesh);
}

void Actor::RenderDebugSphere(VulkanRenderer* vRenderer, const PipelineInfo& pipelineInfo,
    const IndexedVertexBuffer& sphereMesh, const MeshBounds& bounds,
    const Vec3& centre, float radius, const Vec4& colour) {
    // How much to scale the model so its measured radius becomes the collision radius.
    const float scale = radius / bounds.radius;

    // Read right to left: (1) move the mesh's own centre to the origin, (2) scale it, (3) move it to the collider's centre.
    Matrix4 model = MMath::translate(centre) * MMath::scale(scale, scale, scale) * MMath::translate(-bounds.centre);

    vRenderer->BindMesh(sphereMesh);
    vRenderer->SetDebugPushConstant(pipelineInfo, model, colour);
    vRenderer->DrawIndexed(sphereMesh);
}