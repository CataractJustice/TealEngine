vec3 decodePackedNormal(uint packedNormal)
{
	float x = float((packedNormal >> 8u) & 0xFFu) / 255.0 * 2.0 - 1.0;
	float y = float(packedNormal & 0xFFu) / 255.0 * 2.0 - 1.0;
	vec3 normal = vec3(x, y, 1.0 - abs(x) - abs(y));
	if (normal.z < 0.0)
		normal.xy = (1.0 - abs(normal.yx)) * sign(normal.xy);
	return normalize(normal);
}

vec2 decodePackedUV(uint packedUV)
{
	return vec2(
		float(packedUV & 0xFFFFu) / 65535.0,
		float((packedUV >> 16u) & 0xFFFFu) / 65535.0
	);
}
