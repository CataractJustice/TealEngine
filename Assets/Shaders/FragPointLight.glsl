#version 330 core

#include "LightCommon.glsl"

in vec2 TexCoord;

layout (location = 5) out vec4 LightColor;

uniform vec3 cameraPosition;
uniform sampler2D PositionMap;
uniform sampler2D NormalMap;
uniform sampler2D TransparentPositionMap;
uniform sampler2D TransparentNormalMap;
uniform sampler2D SpecularMap;
uniform vec4 lightColor;
uniform vec3 lightPosition;
uniform float attenuationConstant;
uniform float attenuationLinear;
uniform float attenuationQuadratic;

float calculateDistanceAttenuation(float lightDistance, vec3 normalizedAttenuation)
{
	return normalizedAttenuation.x
		+ (1.0 / lightDistance) * normalizedAttenuation.y
		+ (1.0 / lightDistance / lightDistance) * normalizedAttenuation.z;
}

void main()
{
	vec3 opaquePosition = texture(PositionMap, TexCoord).xyz;
	vec3 opaqueNormal = texture(NormalMap, TexCoord).xyz;
	vec4 transparentPositionAlpha = texture(TransparentPositionMap, TexCoord);
	vec4 specularMaterial = texture(SpecularMap, TexCoord);

	vec3 attenuationRatios = vec3(attenuationConstant, attenuationLinear, attenuationQuadratic);
	vec3 normalizedAttenuation = attenuationRatios / (attenuationConstant + attenuationLinear + attenuationQuadratic);
	vec3 opaqueLightToSurface = opaquePosition - lightPosition;
	float opaqueDistance = length(opaqueLightToSurface);
	vec3 opaqueLightDirection = opaqueLightToSurface / opaqueDistance;
	float specular = calculateSpecularLighting(
		opaquePosition, opaqueNormal, cameraPosition, opaqueLightDirection, specularMaterial
	);
	float diffuse = calculateDiffuseLighting(opaqueNormal, opaqueLightDirection);
	float attenuation = calculateDistanceAttenuation(opaqueDistance, normalizedAttenuation);

	if (transparentPositionAlpha.w > 0.0)
	{
		float transparency = clamp(transparentPositionAlpha.w, 0.0, 1.0);
		vec3 transparentNormal = texture(TransparentNormalMap, TexCoord).xyz;
		vec3 transparentDirection = transparentPositionAlpha.xyz - lightPosition;
		float transparentDistance = length(transparentDirection);
		vec3 transparentLightDirection = transparentDirection / transparentDistance;
		float transparentDiffuse = calculateDiffuseLighting(transparentNormal, transparentLightDirection);
		float transparentAttenuation = calculateDistanceAttenuation(transparentDistance, normalizedAttenuation);

		specular = mix(specular, 0.0, transparency);
		diffuse = mix(diffuse, transparentDiffuse, transparency);
		attenuation = mix(attenuation, transparentAttenuation, transparency);
	}

	LightColor = vec4(lightColor.rgb * lightColor.a, 1.0) * (specular + diffuse) * attenuation;
}