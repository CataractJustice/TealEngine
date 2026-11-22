#version 460 core

#define MAX_CASCADES 8
#define CASCADE_EDGE_BIAS 0.01

#include "LightCommon.glsl"

in vec2 TexCoord;

layout (location = 5) out vec4 LightColor;

uniform sampler2D PositionMap;
uniform sampler2D NormalMap;
uniform sampler2D TransparentPositionMap;
uniform sampler2D TransparentNormalMap;
uniform sampler2D SpecularMap;

uniform sampler2D ShadowMap[MAX_CASCADES];
uniform mat4 lightViewProjection[MAX_CASCADES];

uniform int cascadeCount;
uniform vec3 lightDirection;
uniform vec3 cameraPosition;
uniform vec4 lightColor;
uniform vec4 indirectLightColor;

bool isInsideShadowCascade(vec3 projectedPosition)
{
	return all(lessThanEqual(abs(projectedPosition), vec3(1.0 - CASCADE_EDGE_BIAS)));
}

float calculateShadowVisibility(vec3 worldPosition)
{
	for (int cascadeIndex = 0; cascadeIndex < cascadeCount; cascadeIndex++)
	{
		vec4 lightSpacePosition = lightViewProjection[cascadeIndex] * vec4(worldPosition, 1.0);
		vec3 projectedPosition = lightSpacePosition.xyz / lightSpacePosition.w;

		if (!isInsideShadowCascade(projectedPosition))
		{
			continue;
		}

		vec3 shadowCoordinates = projectedPosition * 0.5 + 0.5;
		float shadowDepth = texture(ShadowMap[cascadeIndex], shadowCoordinates.xy).r;
		return shadowDepth > shadowCoordinates.z - 0.0001 ? 1.0 : 0.0;
	}

	return 1.0;
}

float calculateIndirectIntensity(vec3 surfaceNormal)
{
	return dot(-surfaceNormal, lightDirection) * 0.5 + 0.5;
}

void main()
{
	vec3 opaquePosition = texture(PositionMap, TexCoord).xyz;
	vec3 opaqueNormal = texture(NormalMap, TexCoord).xyz;
	vec4 transparentPositionAlpha = texture(TransparentPositionMap, TexCoord);
	vec4 specularMaterial = texture(SpecularMap, TexCoord);

	float specular = calculateSpecularLighting(
		opaquePosition, opaqueNormal, cameraPosition, lightDirection, specularMaterial
	);
	float diffuse = calculateDiffuseLighting(opaqueNormal, lightDirection);
	float shadowVisibility = calculateShadowVisibility(opaquePosition);
	float indirectIntensity = calculateIndirectIntensity(opaqueNormal);

	if (transparentPositionAlpha.w > 0.0)
	{
		float transparency = clamp(transparentPositionAlpha.w, 0.0, 1.0);
		vec3 transparentNormal = texture(TransparentNormalMap, TexCoord).xyz;
		float transparentDiffuse = calculateDiffuseLighting(transparentNormal, lightDirection);
		float transparentShadowVisibility = calculateShadowVisibility(transparentPositionAlpha.xyz);
		float transparentIndirectIntensity = calculateIndirectIntensity(transparentNormal);

		specular = mix(specular, 0.0, transparency);
		diffuse = mix(diffuse, transparentDiffuse, transparency);
		shadowVisibility = mix(shadowVisibility, transparentShadowVisibility, transparency);
		indirectIntensity = mix(indirectIntensity, transparentIndirectIntensity, transparency);
	}

	LightColor = vec4(lightColor.rgb * lightColor.a, 1.0)
		* (specular / (1.0 + diffuse) + diffuse) * shadowVisibility
		+ indirectLightColor * indirectIntensity;
}
