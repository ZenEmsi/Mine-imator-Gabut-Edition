#define SAMPLES 16
#define KERNEL_RADIUS 4.5

varying vec2 vTexCoord;

uniform sampler2D uDepthBuffer;
uniform sampler2D uNormalBuffer;
uniform sampler2D uNoiseBuffer;
uniform sampler2D uMask;
uniform vec2 uScreenSize;
uniform vec2 uPixelCheck;

uniform float uNoiseSize;
uniform float uSamples;
uniform float uBlurSize;

#pragma shady: inline(common_util.DEPTH_BUFFER_LIB)
#pragma shady: inline(common_util.DEPTH_RECONSTRUCT_LIB)
#pragma shady: inline(common_util.NORMAL_BUFFER_LIB)
#pragma shady: inline(common_util.NEIGHBOR_FILTER_LIB)
#pragma shady: inline(common_constants.MATH)

void main()
{
	vec2 texelSize = 1.0 / uScreenSize;
	vec2 blurScale = texelSize * KERNEL_RADIUS * (uBlurSize / KERNEL_RADIUS);
	
	float centerDepth = readDepth(vTexCoord);
	if (isDepthBackground(centerDepth))
		discard;
	
	vec3 centerNormal = unpackNormal(texture2D(uNormalBuffer, vTexCoord));
	vec3 centerPos = posFromBuffer(vTexCoord, centerDepth);
	
	// Generate random direction
	float theta, cosTheta, sinTheta;
	theta = texture2D(uNoiseBuffer, vTexCoord * (uScreenSize / uNoiseSize)).r * TWO_PI;
	cosTheta = cos(theta);
	sinTheta = sin(theta);
	
	vec2 taps[SAMPLES];
	
	// 4-tap: Nearly symmetric outer coverage (16 and on samples)
	taps[0]  = vec2(-3.219028,   2.85465);
	taps[1]  = vec2(-3.376766,  -2.81844);
	taps[2]  = vec2( 2.951887,   3.186624);
	taps[3]  = vec2( 3.142686,  -2.656329);
	
	// 8-tap: Fill inner gaps
	taps[4]  = vec2( 0.7786853, -2.235639);
	taps[5]  = vec2(-0.8835609,  2.523391);
	taps[6]  = vec2(-2.083908,  -0.6921188);
	taps[7]  = vec2( 2.814727,  -0.3216669);
	
	// 16-tap: Add progressive density to taps
	taps[8]  = vec2(-0.7396695, -1.702466);
	taps[9]  = vec2( 0.6326182,  1.14569);
	taps[10] = vec2(-1.387375,   1.056318);
	taps[11] = vec2( 1.33941,   -0.166395);
	taps[12] = vec2(-0.6708734, -0.36875);
	taps[13] = vec2( 1.331515,   3.637297);
	taps[14] = vec2( 2.116917,  -1.789436);
	taps[15] = vec2(-1.863933,  -2.742254);
	
	float weight = 1.0;
	vec3 color = texture2D(gm_BaseTexture, vTexCoord).rgb;
	float sampleAmount = clamp(ceil(16.0 / sqrt(max(uSamples, 1.0))), 4.0, 16.0);
	
	for (int i = 0; i < SAMPLES; i++)
	{
		if (float(i) >= sampleAmount)
			break;

		vec2 tap = taps[i];
		vec2 samplePos = vec2(tap.x * cosTheta - tap.y * sinTheta,
								tap.x * sinTheta + tap.y * cosTheta);
		
		samplePos = vTexCoord + samplePos * blurScale;
		
		float sampleWeight = getNeighborSurfaceWeight(samplePos, centerPos, centerNormal);
		
		// A divergent continue here can hang AMD's Direct3D driver
		if (sampleWeight >= 0.001)
		{
			vec3 neighbor = texture2D(gm_BaseTexture, samplePos).rgb;
			color += neighbor * sampleWeight;
			weight += sampleWeight;
		}
	}
	
	color /= weight;
	
	gl_FragColor = vec4(color, texture2D(uMask, vTexCoord).a);
}
