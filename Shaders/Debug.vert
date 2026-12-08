#version 450
#extension GL_ARB_separate_shader_objects : enable

// Draws a mesh in ONE flat colour. No lighting, no texture. Used for the collision-sphere wireframes.

layout (location = 0) in vec4 vVertex;      // only the position is needed (normals and UVs are ignored)

// Only the first two matrices are declared. The buffer may hold more after them (the shader is allowed to read a prefix).
layout(set = 0, binding = 0) uniform CameraUBO {
    mat4 projectionMatrix;
    mat4 viewMatrix;
} camera;

layout(push_constant) uniform Push {       // identical to the main vertex shader's block
    mat4 modelMatrix;
    mat3x4 normalMatrix;
    vec4 pad;                              // for debug drawing, pad = the colour to draw in
} push;

layout (location = 0) flat out vec4 debugColor;

void main() {
    debugColor = push.pad;
    gl_Position = camera.projectionMatrix * camera.viewMatrix * push.modelMatrix * vVertex;
}