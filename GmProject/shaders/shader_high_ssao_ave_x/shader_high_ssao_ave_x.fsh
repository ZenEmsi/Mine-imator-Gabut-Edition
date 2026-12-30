#define SAMPLES 256

uniform int uSampleAmount;
varying vec2 vTexCoord;

uniform sampler2D uDepthBuffer;
uniform sampler2D uNormalBuffer;
uniform sampler2D uMaterialBuffer;
uniform sampler2D uNoiseBuffer;

uniform mat4 uProjMatrix;

uniform vec2 uScreenSize;
uniform float uNoiseSize;

uniform vec3 uKernel[SAMPLES];
uniform float uRadius;
uniform float uPower;
uniform float uRatio;
uniform float uRatioBalance;
uniform vec4 uColor;

#pragma shady: inline(common_constants.MATH)
#pragma shady: inline(common_util.TBN_LIB)
#pragma shady: inline(common_util.DEPTH_BUFFER_LIB)
#pragma shady: inline(common_util.NORMAL_BUFFER_LIB)
#pragma shady: inline(common_util.DEPTH_RECONSTRUCT_LIB)

float getSSAOstrength(vec2 uv, float emissive)
{
	return (1.0 - clamp(emissive, 0.0, 1.0)) * texture2D(uMaterialBuffer, uv).a;
}

vec3 unpackNormalBlueNoise(vec4 color)
{
	return normalize(vec3(color.r, color.g, color.b * 0.5));
}

void main()
{
	float originDepth = readDepth(vTexCoord);
	if (isDepthBackground(originDepth))
		discard;

	vec3 origin = posFromBuffer(vTexCoord, originDepth);
	vec4 originNormalData = texture2D(uNormalBuffer, vTexCoord);
	float originStrength = getSSAOstrength(vTexCoord, originNormalData.a);
	if (originStrength <= 0.0)
	{
		gl_FragColor = vec4(1.0);
		return;
	}

	vec3 normal = normalize(unpackNormal(originNormalData));
	vec2 noiseScale = uScreenSize / uNoiseSize;
	vec3 randomVec = unpackNormalBlueNoise(texture2D(uNoiseBuffer, vTexCoord * noiseScale));
	vec3 tangent = normalize(randomVec - normal * dot(randomVec, normal));
	vec3 bitangent = cross(normal, tangent);
	mat3 kernelBasis = mat3(tangent, bitangent, normal);

	float obscured = 0.0;
	for (int i = 0; i < SAMPLES / 2; i++)
	{
		if (i * 2 >= uSampleAmount) break;

		for (int pair = 0; pair < 2; pair++)
		{
			bool closeTap = (pair == 0);
			float radius = uRadius * (closeTap ? uRatio : 1.0);
			vec3 tap = origin + (kernelBasis * uKernel[i * 2 + pair]) * radius;
			vec4 clipPos = uProjMatrix * vec4(tap, 1.0);
			vec2 uv = (clipPos.xy / max(0.000001, clipPos.w)) * vec2(0.5, -0.5) + 0.5;
			if (radius <= 0.0 || min(uv.x, uv.y) < 0.0 || max(uv.x, uv.y) > 1.0)
				continue;

			float sampleDepth = readDepth(uv);
			if (isDepthBackground(sampleDepth))
				continue;

			vec3 hit = posFromBuffer(uv, sampleDepth);
			vec4 sampleNormalData = texture2D(uNormalBuffer, uv);
			float weight = closeTap ? (1.0 - uRatioBalance) : uRatioBalance;
			weight *= smoothstep(0.0001, 0.002, tap.z - hit.z - originDepth * 0.001);
			weight *= 1.0 - clamp(length(hit - origin) / radius, 0.0, 1.0);
			weight *= clamp(1.0 - dot(normal, unpackNormal(sampleNormalData)), 0.0, 1.0);
			obscured += weight * getSSAOstrength(uv, sampleNormalData.a);
		}
	}

	float occluded = 1.0 - pow(max(0.0, 1.0 - obscured / float(uSampleAmount)), uPower);
	gl_FragColor = mix(vec4(1.0), uColor, clamp(occluded * originStrength, 0.0, 1.0));
}
