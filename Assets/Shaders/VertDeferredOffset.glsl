#version 330 core
#include "PackedVertexCommon.glsl"

layout (location = 0) in vec3 position;
layout (location = 1) in vec2 uv;
layout (location = 2) in vec3 tangent;
layout (location = 3) in vec3 bitangent;
layout (location = 4) in vec3 normal;

out vec2 TexCoord;
out vec3 FragPos;
out vec4 ClipPos;
out mat3 TBN;

layout (std140) uniform CameraBlock
{
	mat4 PV;
	vec3 camDir;
    vec3 camPos;
};

uniform vec3 offset;

void main()
{
	//TexCoord = unpackuv(UVTBN.x);
	TexCoord = uv;
	FragPos = position + offset;
	gl_Position = PV * vec4(FragPos, 1.0f);
	ClipPos = gl_Position;
	TBN = mat3(
		tangent,
		bitangent,
		normal
	);
}