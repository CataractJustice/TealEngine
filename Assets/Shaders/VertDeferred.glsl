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

layout (std140) uniform TransformBlock
{
	mat4 model;
	mat4 normalModel;
};

void main()
{
	//TexCoord = unpackuv(UVTBN.x);
	TexCoord = uv;
	FragPos = vec3(model * vec4(position, 1.0f));
	gl_Position = PV * model * vec4(position, 1.0f);
	ClipPos = gl_Position;
	TBN = mat3(normalModel) * mat3(
		tangent,
		bitangent,
		normal
	);
	/*
	TBN = normalModel * mat3(
		unpacknorm(UVTBN.y & 0xFFFFu), 
		unpacknorm((UVTBN.y << 16u) & 0xFFFFu), 
		unpacknorm(UVTBN.z & 0xFFFFu)
	);*/
}