#version 330 core

/* Shadow-map vertex shader. */

// Position in model-local space.
layout(location = 0) in vec3 aPosition;

// Transform from model-local space to world space.
uniform mat4 model;

// Transform from world space to light clip space:
// light projection matrix * light view matrix.
uniform mat4 lightSpaceMatrix;

void main() {
    // Transform the local-space vertex into the light's clip space.
    gl_Position = lightSpaceMatrix * model * vec4(aPosition, 1.0);
}
