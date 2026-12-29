#define SAMPLES 64

uniform int uAveX;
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

void main()
{
	// Perform alpha test to ignore background
	float originDepth = readDepth(vTexCoord);
	if (isDepthBackground(originDepth))
		discard;
	
	// Get view space origin
	vec3 origin = posFromBuffer(vTexCoord, originDepth);
	
	// Get normal and origin strength
	vec4 originNormalData = texture2D(uNormalBuffer, vTexCoord);
	float originStrength = getSSAOstrength(vTexCoord, originNormalData.a);
	if (originStrength <= 0.0)
	{
		gl_FragColor = vec4(1.0);
		return;
	}
	
	// Get scaled radius
	float sampleRadius = uRadius * (1.0 - originDepth);
	
	// Get normal
	vec3 normal = normalize(unpackNormal(originNormalData));
	
	// Random angle from noise
	vec2 noiseScale = uScreenSize / uNoiseSize;
	float theta = texture2D(uNoiseBuffer, vTexCoord * noiseScale).r * TWO_PI;
	
	// Construct kernel basis matrix
	vec3 reference = (abs(normal.z) < 0.999 ? vec3(0.0, 0.0, 1.0) : vec3(0.0, 1.0, 0.0));
	mat3 kernelBasis = getTBN(normal, cross(reference, normal));
	vec3 tangent = kernelBasis * vec3(cos(theta), sin(theta), 0.0);
	kernelBasis = mat3(tangent, cross(tangent, normal), normal);
	
	// AVE-X pairs a contact sample with a full-radius sample.
	if (uAveX != 0)
	{
		float obscured = 0.0;
		for (int j = 0; j < SAMPLES; j++)
		{
			if (j >= uSampleAmount) break;
			bool closeTap = mod(float(j), 2.0) < 1.0;
			float radius = uRadius * (closeTap ? uRatio : 1.0);
			vec3 tap = origin + (kernelBasis * uKernel[j]) * radius;
			vec4 clipPos = uProjMatrix * vec4(tap, 1.0);
			vec2 uv = (clipPos.xy / max(0.000001, clipPos.w)) * vec2(0.5, -0.5) + 0.5;
			if (radius > 0.0 && min(uv.x, uv.y) >= 0.0 && max(uv.x, uv.y) <= 1.0)
			{
				float d = readDepth(uv);
				if (!isDepthBackground(d))
				{
					vec3 hit = posFromBuffer(uv, d);
					vec4 dataN = texture2D(uNormalBuffer, uv);
					float weight = closeTap ? (1.0 - uRatioBalance) : uRatioBalance;
					weight *= smoothstep(0.0001, 0.002, tap.z - hit.z - originDepth * 0.001);
					weight *= max(0.0, 1.0 - length(hit - origin) / radius);
					weight *= clamp(1.0 - dot(normal, unpackNormal(dataN)), 0.0, 1.0);
					obscured += weight * getSSAOstrength(uv, dataN.a);
				}
			}
		}
		float occluded = 1.0 - pow(max(0.0, 1.0 - obscured / float(uSampleAmount)), uPower);
		gl_FragColor = mix(vec4(1.0), uColor, clamp(occluded * originStrength, 0.0, 1.0));
		return;
	}
	// Calculate occlusion factor
	float occlusion = 0.0;
	float contact = 0.0;
	float bias = originDepth * 50.0;
	float depthRange = uFar - uNear;
	for (int i = 0; i < 12; i++)
	{
		// Get sample position
		vec3 samplePos = origin + (kernelBasis * uKernel[i]) * sampleRadius;
		
		// Project sample position
		vec4 sampleScreen = uProjMatrix * vec4(samplePos, 1.0);
		vec2 sampleCoord = (sampleScreen.xy / sampleScreen.w) * 0.5 + 0.5;
		sampleCoord.y = 1.0 - sampleCoord.y;
		
		// Get linear view-space sample depth directly without inverse projection
		float sampleDepth = uNear + readDepth(sampleCoord) * depthRange;
		
		// Sample normal and strength with one normal buffer fetch
		vec4 sampleNormalData = texture2D(uNormalBuffer, sampleCoord);
		float sampleStrength = getSSAOstrength(sampleCoord, sampleNormalData.a);
		vec3 sampleNormal = unpackNormal(sampleNormalData);
		
		// Add occlusion if checks succeed
		float depthCheck = (sampleDepth <= (samplePos.z - bias)) ? 1.0 : 0.0;
		float rangeCheck = smoothstep(0.0, 1.0, sampleRadius / max(0.000001, abs(origin.z - sampleDepth)));
		float angleCheck = clamp((1.0 - dot(sampleNormal, normal)) * 2.0, 0.0, 1.0);
		occlusion += depthCheck * rangeCheck * sampleStrength * angleCheck;
		
		// Second, smaller radius for contact shading (from AVE-X)
		if (uRatioBalance > 0.0)
		{
			float contactRadius = sampleRadius * uRatio;
			vec3 contactPos = origin + (kernelBasis * uKernel[i]) * contactRadius;
			vec4 contactScreen = uProjMatrix * vec4(contactPos, 1.0);
			vec2 contactCoord = (contactScreen.xy / contactScreen.w) * 0.5 + 0.5;
			contactCoord.y = 1.0 - contactCoord.y;
			
			float contactDepth = uNear + readDepth(contactCoord) * depthRange;
			vec4 contactNormalData = texture2D(uNormalBuffer, contactCoord);
			float contactStrength = getSSAOstrength(contactCoord, contactNormalData.a);
			float contactAngle = clamp((1.0 - dot(unpackNormal(contactNormalData), normal)) * 2.0, 0.0, 1.0);
			
			float contactCheck = (contactDepth <= (contactPos.z - bias)) ? 1.0 : 0.0;
			float contactRange = smoothstep(0.0, 1.0, contactRadius / max(0.000001, abs(origin.z - contactDepth)));
			contact += contactCheck * contactRange * contactStrength * contactAngle;
		}
	}
	
	occlusion = mix(occlusion, contact, uRatioBalance);
	
	// Raise to power
	occlusion = clamp(1.0 - pow(max(0.0, 1.0 - occlusion / 12.0), uPower), 0.0, 1.0);
	
	// Apply strength
	occlusion *= originStrength;
	occlusion = clamp(occlusion, 0.0, 1.0);
	
	// Mix
	gl_FragColor = mix(vec4(1.0), uColor, occlusion);
}
