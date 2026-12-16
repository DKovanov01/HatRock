#include "Camera.h"

bool Camera::OnCreate(VulkanRenderer* vRenderer_) {
	int width = 0, height = 0;
	float aspectRatio;

	VulkanRenderer* vRenderer = vRenderer_;

	cameraUBO = vRenderer->CreateUniformBuffers<CameraData>();

	SDL_GetWindowSize(vRenderer->getWindow(), &width, &height);
	aspectRatio = static_cast<float>(width) / static_cast<float>(height);
	camera.projectionMatrix = MMath::perspective(45.0f, aspectRatio, 0.5f, 100.0f);
	camera.projectionMatrix[5] *= -1.0f;
	camera.viewMatrix = MMath::translate(0.0f, 0.0f, -5.0f);
	//camera.viewMatrix = MMath::toMatrix4(DQMath::inverse(orientationPosition));

	vRenderer->UpdateUniformBuffer<CameraData>(camera, cameraUBO);

	return true;
}

void Camera::SetPerspective(float fovDegrees, float aspectRatio, float zNear, float zFar) {
	camera.projectionMatrix = MMath::perspective(fovDegrees, aspectRatio, zNear, zFar);
	camera.projectionMatrix[5] *= -1.0f;      // the same Y flip you already use for Vulkan
}

void Camera::UploadUBO(VulkanRenderer* vRenderer_) {
	VulkanRenderer* vRenderer = vRenderer_;
	vRenderer->UpdateUniformBuffer<CameraData>(camera, cameraUBO);
}

// In Camera::OnCreate, replace the two projection lines
//     camera.projectionMatrix = MMath::perspective(45.0f, aspectRatio, 0.5f, 100.0f);
//     camera.projectionMatrix[5] *= -1.0f;
// with:
//     SetPerspective(45.0f, aspectRatio, 0.5f, 1000.0f);    // far plane 1000: the field is 100 long and the camera orbits at ~140
// Everything else in OnCreate stays.

// Optional tidy-up: getViewMatrix() still returns the broken dual-quaternion matrix. Nothing in this milestone calls it,
// but you can make it honest: Matrix4 getViewMatrix() { return camera.viewMatrix; }

/*void Camera::UpdateUniformBuffer(VulkanRenderer* renderer) {
	if (renderer == nullptr || cameraUBO.empty()) {
		return;
	}

	CameraData data;
	data.projectionMatrix = projectionMatrix;
	data.viewMatrix = getViewMatrix();

	renderer->UpdateUniformBuffer<CameraData>(data, cameraUBO);
}*/
