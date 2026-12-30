uniform vec2 uScreenSize;
uniform float uAveAmount;
uniform float uGamma;
varying vec2 vTexCoord;

void main()
{
	vec2 texel = 1.0 / uScreenSize;
	vec2 halfTexel = texel * 0.5;
	vec4 color = vec4(0.0);

	// A fixed 4x4 box kernel gives a stable reduction at both 1.5x and 2x.
	for (int y = 0; y < 4; y++)
	{
		for (int x = 0; x < 4; x++)
		{
			vec2 offset = (vec2(float(x), float(y)) + vec2(0.5)) / 4.0 - vec2(0.5);
			vec2 uv = clamp(vTexCoord + offset * uAveAmount * texel, halfTexel, vec2(1.0) - halfTexel);
			vec4 sampleColor = texture2D(gm_BaseTexture, uv);
			sampleColor.rgb = pow(max(sampleColor.rgb, vec3(0.0)), vec3(uGamma));
			color += sampleColor;
		}
	}

	color /= 16.0;
	color.rgb = pow(max(color.rgb, vec3(0.0)), vec3(1.0 / max(uGamma, 0.01)));
	gl_FragColor = color;
}
