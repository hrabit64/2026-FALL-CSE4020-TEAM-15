#version 330 core

layout (location = 0) in vec3 aPosition;
layout (location = 1) in vec3 aNormal;
layout (location = 2) in vec2 aTexCoord;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
uniform vec2 textureTiling;

out vec3 fragmentPosition;
out vec3 normal;
out vec2 texCoord;

void main()
{
    vec4 worldPosition = model * vec4(aPosition, 1.0);
    fragmentPosition = worldPosition.xyz;
    normal = mat3(transpose(inverse(model))) * aNormal;
    texCoord = aTexCoord * textureTiling;
    gl_Position = projection * view * worldPosition;
}
