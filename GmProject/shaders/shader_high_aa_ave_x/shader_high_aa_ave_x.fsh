uniform vec2 uScreenSize;
uniform float uPower;

uniform int uAveX;
varying vec2 vTexCoord;

void main()
{
	float reducemul = 1.0 / 8.0;
	float reducemin = 1.0 / 128.0;
	float def = 4.0;
	vec2 texelSize = 1.0 / uScreenSize;
	
	vec4 basecol = texture2D(gm_BaseTexture, vTexCoord);
	vec4 baseNW = texture2D(gm_BaseTexture, vTexCoord - texelSize);
	vec4 baseNE = texture2D(gm_BaseTexture, vTexCoord + vec2(texelSize.x, -texelSize.y));
	vec4 baseSW = texture2D(gm_BaseTexture, vTexCoord + vec2(-texelSize.x, texelSize.y));
	vec4 baseSE = texture2D(gm_BaseTexture, vTexCoord + texelSize);
	
	// Simply Upscaled edge contrast rejection preserves subtle details.
	if (uAveX != 0)
	{
		vec3 luma = vec3(0.299, 0.587, 0.114);
		float nw = dot(baseNW.rgb, luma);
		float ne = dot(baseNE.rgb, luma);
		float sw = dot(baseSW.rgb, luma);
		float se = dot(baseSE.rgb, luma);
		float mid = dot(basecol.rgb, luma);
		float lo = min(mid, min(min(nw, ne), min(sw, se)));
		float hi = max(mid, max(max(nw, ne), max(sw, se)));
		if (hi - lo < max(0.0312, hi * 0.125 * uPower))
		{
			gl_FragColor = basecol;
			return;
		}
		vec2 dir = vec2(sw + se - nw - ne, nw + sw - ne - se);
		float reduce = max((nw + ne + sw + se) / 32.0, 1.0 / 128.0);
		dir = clamp(dir / (min(abs(dir.x), abs(dir.y)) + reduce), vec2(-8.0), vec2(8.0)) * texelSize;
		vec4 a = 0.5 * (texture2D(gm_BaseTexture, vTexCoord - dir / 6.0) + texture2D(gm_BaseTexture, vTexCoord + dir / 6.0));
		vec4 b = a * 0.5 + 0.25 * (texture2D(gm_BaseTexture, vTexCoord - dir * 0.5) + texture2D(gm_BaseTexture, vTexCoord + dir * 0.5));
		float yb = dot(b.rgb, luma);
		gl_FragColor = (yb < lo || yb > hi) ? a : b;
		return;
	}
	vec4 gray = vec4(0.299, 0.587, 0.114, 0.0);
	float monocol = dot(basecol, gray);
	float monoNW = dot(baseNW, gray);
	float monoNE = dot(baseNE, gray);
	float monoSW = dot(baseSW, gray);
	float monoSE = dot(baseSE, gray);
	
	float monomin = min(monocol, min(min(monoNW, monoNE), min(monoSW, monoSE)));
	float monomax = max(monocol, max(max(monoNW, monoNE), max(monoSW, monoSE)));
	
	vec2 dir = vec2(-((monoNW + monoNE) - (monoSW + monoSE)), ((monoNW + monoSW) - (monoNE + monoSE)));
	float dirreduce = max((monoNW + monoNE + monoSW + monoSE) * reducemul * 0.25, reducemin);
	float dirmin = 1.0 / (min(abs(dir.x), abs(dir.y)) + dirreduce);
	dir = min(vec2(uPower * def), max(vec2(-uPower * def), dir * dirmin)) * texelSize;
	
	vec4 resultA = 0.5 * (texture2D(gm_BaseTexture, vTexCoord + dir * -0.166667) +
						  texture2D(gm_BaseTexture, vTexCoord + dir * 0.166667));
	vec4 resultB = resultA * 0.5 + 0.25 * (texture2D(gm_BaseTexture, vTexCoord + dir * -0.5) +
										   texture2D(gm_BaseTexture, vTexCoord + dir * 0.5));
	float monoB = dot(resultB, gray);
	
	if (monoB < monomin || monoB > monomax)
		gl_FragColor = resultA;
	else
		gl_FragColor = resultB;
}
