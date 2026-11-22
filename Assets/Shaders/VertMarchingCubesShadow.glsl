#version 330 core
#include "PackedPositionCommon.glsl"

layout (location = 0) in uint position;
layout (std140) uniform CameraBlock
{
	mat4 PV;
	vec3 camDir;
	vec3 camPos;
};

uniform vec3 offset;

void main()
{
	gl_Position = PV * vec4(decodePackedPosition(position) + offset, 1.0f);
}