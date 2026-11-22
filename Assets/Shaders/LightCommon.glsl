float calculateDiffuseLighting(vec3 surfaceNormal, vec3 lightToSurfaceDirection)
{
	return max(0.0, dot(-surfaceNormal, lightToSurfaceDirection));
}

float calculateSpecularLighting(
	vec3 worldPosition,
	vec3 surfaceNormal,
	vec3 cameraPosition,
	vec3 lightToSurfaceDirection,
	vec4 specularMaterial
)
{
	vec3 viewReflection = normalize(-reflect(worldPosition - cameraPosition, surfaceNormal));
	return pow(max(0.0, dot(viewReflection, lightToSurfaceDirection)) * specularMaterial.z, specularMaterial.y)
		* specularMaterial.x;
}
