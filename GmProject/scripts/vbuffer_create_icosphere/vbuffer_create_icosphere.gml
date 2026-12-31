/// Icosphere and morph profile adapted from Simply Upscaled by YogaindoCR.
/// @arg radius
/// @arg tex1
/// @arg tex2
/// @arg detail
/// @arg smooth
/// @arg invert
/// @arg morph
function vbuffer_create_icosphere(rad, tex1, tex2, detail, smooth, invert, morph)
{
	// Bound both mesh size and the denominator when loading edited projects.
	var levels = clamp(round(detail), 0, 5);
	var m = clamp(morph, -1.9, 4);
	var t = (1 + sqrt(5)) / (2 + (m > 0 ? m * m : m));
	var points = [
		vec3(-1,t,0), vec3(1,t,0), vec3(-1,-t,0), vec3(1,-t,0),
		vec3(0,-1,t), vec3(0,1,t), vec3(0,-1,-t), vec3(0,1,-t),
		vec3(t,0,-1), vec3(t,0,1), vec3(-t,0,-1), vec3(-t,0,1)
	];
	var faces = [
		0,11,5, 0,5,1, 0,1,7, 0,7,10, 0,10,11,
		1,5,9, 5,11,4, 11,10,2, 10,7,6, 7,1,8,
		3,9,4, 3,4,2, 3,2,6, 3,6,8, 3,8,9,
		4,9,5, 2,4,11, 6,2,10, 8,6,7, 9,8,1
	];
	var n = negate(invert);
	var texsize = point2D_sub(tex2, tex1);
	var pending, depths, corners, us, vs;
	vbuffer_start()
	for (var f = 0; f < 60; f += 3)
	{
		// Depth-first traversal keeps at most 1 + 3 * levels triangles in memory.
		var count = 1;
		depths[0] = levels
		for (var j = 0; j < 3; j++)
			pending[j] = vec3_normalize(points[faces[f + j]])
		while (count > 0)
		{
			count--
			var depthleft = depths[count];
			var idx = 3 * count;
			var va = pending[idx], vb = pending[idx + 1], vc = pending[idx + 2];
			if (depthleft > 0)
			{
				var ab = vec3_normalize(vec3_add(va, vb));
				var bc = vec3_normalize(vec3_add(vb, vc));
				var ca = vec3_normalize(vec3_add(vc, va));
				pending[idx] = va
				pending[idx + 1] = ab
				pending[idx + 2] = ca
				pending[idx + 3] = vb
				pending[idx + 4] = bc
				pending[idx + 5] = ab
				pending[idx + 6] = vc
				pending[idx + 7] = ca
				pending[idx + 8] = bc
				pending[idx + 9] = ab
				pending[idx + 10] = bc
				pending[idx + 11] = ca
				for (var k = 0; k < 4; k++)
					depths[count + k] = depthleft - 1
				count += 4
				continue
			}

			var face_normal = vec3_normalize(vec3_cross(vec3_sub(vb, va), vec3_sub(vc, va)));
			corners[0] = va
			corners[1] = vb
			corners[2] = vc
			var pole = -1, umin = 1, umax = 0;
			for (var h = 0; h < 3; h++)
			{
				var pt = corners[h];
				vs[h] = 0.5 - arcsin(clamp(pt[Y], -1, 1)) / pi
				us[h] = 0.5
				if (abs(pt[Y]) > 0.99999999)
					pole = h
				else
				{
					us[h] = 0.5 + arctan2(pt[X], pt[Z]) / (2 * pi)
					umin = min(umin, us[h])
					umax = max(umax, us[h])
				}
			}
			// Unwrap the longitude seam and interpolate U at the poles.
			if (umax - umin > 0.5)
				for (var q = 0; q < 3; q++)
					if (us[q] < 0.5)
						us[q] += 1
			if (pole >= 0)
				us[pole] = (us[(pole + 1) mod 3] + us[(pole + 2) mod 3]) * 0.5

			for (var v = 0; v < 3; v++)
			{
				var slot = invert ? 2 - v : v;
				var pos = corners[slot];
				var norm = smooth ? pos : face_normal;
				vertex_add_real(pos[X] * rad, pos[Y] * rad, pos[Z] * rad,
					norm[X] * n, norm[Y] * n, norm[Z] * n,
					tex1[X] + us[slot] * texsize[X], tex1[Y] + vs[slot] * texsize[Y])
			}
		}
	}
	return vbuffer_done()
}
