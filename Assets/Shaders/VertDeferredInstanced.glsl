#version 330 core
#include "PackedVertexCommon.glsl"

layout (location = 0) in vec3 position;
layout (location = 1) in vec2 uv;
layout (location = 2) in vec3 tangent;
layout (location = 3) in vec3 bitangent;
layout (location = 4) in vec3 normal;
layout (location = 9) in mat4 model;
layout (location = 13) in mat3 normalModel;

out vec2 TexCoord;
out vec3 FragPos;
out mat3 TBN;

layout (std140) uniform CameraBlock
{
	mat4 PV;
	vec3 camDir;
    vec3 camPos;
};

void main()
{
	//TexCoord = unpackuv(UVTBN.x);
	TexCoord = uv;
	FragPos = vec3(model * vec4(position, 1.0f));
	gl_Position = PV * model * vec4(position, 1.0f);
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