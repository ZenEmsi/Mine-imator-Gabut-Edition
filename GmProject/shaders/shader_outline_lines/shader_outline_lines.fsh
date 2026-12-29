uniform int uOutlinePass;
uniform vec2 uTexSize;
uniform float uNear;
uniform float uFar;
uniform float uThreshold;
uniform float uRadius; // Outer radius in pixels
uniform float uPower; // Inner radius in pixels
uniform vec4 uColor;

varying vec2 vTexCoord;

float viewDepth(vec2 off)
{
	float d = texture2D(gm_BaseTexture, vTexCoord + off / uTexSize).r;
	return uNear + d * (uFar - uNear);
}

// 1/depth changes linearly across a flat surface, so its second difference only reacts to edges
vec2 findEdge(vec2 dir, float z)
{
	float zp = viewDepth(dir);
	float zm = viewDepth(-dir);
	float bend = abs((1.0 / zp + 1.0 / zm - 2.0 / z) * z);
	float diffp = (zp - z) / z;
	float diffm = (zm - z) / z;
	vec2 edge = vec2(0.0, 0.0);
	
	// Silhouette, marked on the nearer surface
	if (bend > 0.02 && max(diffp, diffm) > 0.03)
		edge.x = 1.0;
	
	// Crease within a shape
	if (bend > uThreshold && abs(diffp) < 0.03 && abs(diffm) < 0.03)
		edge.y = 1.0;
	
	return edge;
}

void main()
{
	if (uOutlinePass == 0) // Detect edges
	{
		float z = viewDepth(vec2(0.0, 0.0));
		vec2 edge = findEdge(vec2(1.0, 0.0), z);
		edge = max(edge, findEdge(vec2(0.0, 1.0), z));
		edge = max(edge, findEdge(vec2(1.0, 1.0), z));
		edge = max(edge, findEdge(vec2(1.0, -1.0), z));
		gl_FragColor = vec4(edge.x, edge.y * (1.0 - edge.x), 0.0, 1.0);
	}
	else if (uOutlinePass == 1) // Horizontal distance to the nearest edge
	{
		vec2 dist = vec2(1.0, 1.0);
		for (int i = -32; i <= 32; i++)
		{
			vec4 mask = texture2D(gm_BaseTexture, vTexCoord + vec2(float(i), 0.0) / uTexSize);
			float d = abs(float(i)) / 64.0;
			if (mask.r > 0.5)
				dist.x = min(dist.x, d);
			if (mask.g > 0.5)
				dist.y = min(dist.y, d);
		}
		gl_FragColor = vec4(dist.x, dist.y, 0.0, 1.0);
	}
	else // Round distance and draw both lines
	{
		float outer = 1000.0;
		float inner = 1000.0;
		for (int j = -32; j <= 32; j++)
		{
			vec4 row = texture2D(gm_BaseTexture, vTexCoord + vec2(0.0, float(j)) / uTexSize);
			float dy = float(j) * float(j);
			float dx = floor(row.r * 64.0 + 0.5);
			float ex = floor(row.g * 64.0 + 0.5);
			if (row.r < 0.99)
				outer = min(outer, sqrt(dx * dx + dy));
			if (row.g < 0.99)
				inner = min(inner, sqrt(ex * ex + dy));
		}
		
		float alpha = 0.0;
		if (uRadius > 0.0)
			alpha = clamp(uRadius - outer + 0.5, 0.0, 1.0);
		if (uPower > 0.0)
			alpha = max(alpha, clamp(uPower - inner + 0.5, 0.0, 1.0));
		
		gl_FragColor = vec4(uColor.rgb, alpha);
	}
}
