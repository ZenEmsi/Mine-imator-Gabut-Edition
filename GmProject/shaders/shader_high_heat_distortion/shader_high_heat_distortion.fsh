varying vec2 vTexCoord;

uniform float uTime;
uniform float uStrength;
uniform float uSize;
uniform vec2 uScreenSize;

float hash(vec2 p)
{
	return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453123);
}

float noise(vec2 p)
{
	vec2 i = floor(p);
	vec2 f = fract(p);
	f = f * f * (3.0 - 2.0 * f);
	float a = hash(i);
	float b = hash(i + vec2(1.0, 0.0));
	float c = hash(i + vec2(0.0, 1.0));
	float d = hash(i + vec2(1.0, 1.0));
	return mix(mix(a, b, f.x), mix(c, d, f.x), f.y);
}

float fbm(vec2 p)
{
	float value = 0.0;
	float amplitude = 0.5;
	float frequency = 1.0;
	for (int i = 0; i < 4; i++)
	{
		value += amplitude * noise(p * frequency);
		frequency *= 2.0;
		amplitude *= 0.5;
	}
	return value;
}

void main()
{
	vec2 aspect = vec2(uScreenSize.x / max(uScreenSize.y, 1.0), 1.0);
	vec2 p = (vTexCoord - 0.5) * aspect * uSize + vec2(0.0, uTime * 0.1);
	float noiseX = fbm(p + vec2(uTime * 0.3, 0.0));
	float noiseY = fbm(p + vec2(0.0, uTime * 0.2));
	vec2 uv = vTexCoord + (vec2(noiseX, noiseY) * 2.0 - 1.0) * vec2(uStrength / aspect.x, uStrength);
	uv = clamp(uv, 0.0, 1.0);
	gl_FragColor = texture2D(gm_BaseTexture, uv);
}
