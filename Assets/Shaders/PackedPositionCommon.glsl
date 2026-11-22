vec3 decodePackedPosition(uint packedPosition)
{
	const float inversePositionScale = 1.0 / 8191.0;

	float edgeX = float(packedPosition & 63u);
	float edgeY = float((packedPosition >> 6u) & 63u);
	uint axis = (packedPosition >> 12u) & 3u;
	float faceOffset = float((packedPosition >> 14u) & 262143u) * inversePositionScale;

	vec3 decodedPosition = vec3(edgeX, edgeY, edgeY);
	decodedPosition = mix(vec3(faceOffset, edgeX, edgeY), decodedPosition, float(axis != 0u));
	decodedPosition = mix(decodedPosition, vec3(edgeX, faceOffset, edgeY), float(axis == 1u));
	decodedPosition = mix(decodedPosition, vec3(edgeX, edgeY, faceOffset), float(axis == 2u));
	return decodedPosition;
}
