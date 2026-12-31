/// CppSeparate RealType ease_bezier_curve(VecType, VecType, VecType, VecType, RealType)
/// @desc Evaluates a cubic Bezier easing curve at normalized timeline progress
/// @arg point1
/// @arg point2
/// @arg point3
/// @arg point4
/// @arg progress

function ease_bezier_curve(p1, p2, p3, p4, t)
{
	if (t <= 0)
		return 0
	if (t >= 1)
		return 1

	// A time easing must have a monotonic x axis. Clamp only handle time
	// coordinates; y remains free so overshoot curves are still supported.
	var p2x = clamp(p2[X], p1[X], p4[X])
	var p3x = clamp(p3[X], p2x, p4[X])
	var lower = 0
	var upper = 1
	var perc = 0.5
	var curve;

	// Solve x(perc) = t with bisection. This stays stable for flat tangents,
	// which are common in user-edited handles and defeat an unguarded Newton step.
	for (var i = 0; i < 24; i++)
	{
		perc = (lower + upper) * 0.5
		curve = bezier_curve_cubic(p1, [ p2x, p2[Y] ], [ p3x, p3[Y] ], p4, perc)
		if (curve[X] < t)
			lower = perc
		else
			upper = perc
	}

	curve = bezier_curve_cubic(p1, [ p2x, p2[Y] ], [ p3x, p3[Y] ], p4, (lower + upper) * 0.5)
	return curve[Y]
}
