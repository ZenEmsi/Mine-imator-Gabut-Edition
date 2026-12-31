/// @arg percent
/// @arg rotation_start Euler angles in degrees
/// @arg rotation_end Euler angles in degrees

function tl_rotation_quaternion_interpolate(percent, rotation_start, rotation_end)
{
	percent = clamp(percent, 0, 1)
	var startmatrix = matrix_create(vec3(0), rotation_start, vec3(1));
	var endmatrix = matrix_create(vec3(0), rotation_end, vec3(1));
	var quaternions = [array_create(4, 0), array_create(4, 0)];

	for (var side = 0; side < 2; side++)
	{
		var matrix = (side = 0 ? startmatrix : endmatrix);
		var trace = matrix[MAT_00] + matrix[MAT_11] + matrix[MAT_22];
		var qw, qx, qy, qz, scale;

		if (trace > 0)
		{
			scale = sqrt(trace + 1) * 2;
			qw = 0.25 * scale;
			qx = (matrix[MAT_21] - matrix[MAT_12]) / scale;
			qy = (matrix[MAT_02] - matrix[MAT_20]) / scale;
			qz = (matrix[MAT_10] - matrix[MAT_01]) / scale;
		}
		else if (matrix[MAT_00] > matrix[MAT_11] && matrix[MAT_00] > matrix[MAT_22])
		{
			scale = sqrt(1 + matrix[MAT_00] - matrix[MAT_11] - matrix[MAT_22]) * 2;
			qw = (matrix[MAT_21] - matrix[MAT_12]) / scale;
			qx = 0.25 * scale;
			qy = (matrix[MAT_01] + matrix[MAT_10]) / scale;
			qz = (matrix[MAT_02] + matrix[MAT_20]) / scale;
		}
		else if (matrix[MAT_11] > matrix[MAT_22])
		{
			scale = sqrt(1 + matrix[MAT_11] - matrix[MAT_00] - matrix[MAT_22]) * 2;
			qw = (matrix[MAT_02] - matrix[MAT_20]) / scale;
			qx = (matrix[MAT_01] + matrix[MAT_10]) / scale;
			qy = 0.25 * scale;
			qz = (matrix[MAT_12] + matrix[MAT_21]) / scale;
		}
		else
		{
			scale = sqrt(1 + matrix[MAT_22] - matrix[MAT_00] - matrix[MAT_11]) * 2;
			qw = (matrix[MAT_10] - matrix[MAT_01]) / scale;
			qx = (matrix[MAT_02] + matrix[MAT_20]) / scale;
			qy = (matrix[MAT_12] + matrix[MAT_21]) / scale;
			qz = 0.25 * scale;
		}

		quaternions[side] = [qw, qx, qy, qz]
	}

	var q0 = quaternions[0];
	var q1 = quaternions[1];
	var dot = q0[0] * q1[0] + q0[1] * q1[1] + q0[2] * q1[2] + q0[3] * q1[3];
	if (dot < 0)
	{
		for (var i = 0; i < 4; i++)
			q1[i] = -q1[i]
		dot = -dot
	}
	dot = clamp(dot, -1, 1)

	var qout = array_create(4, 0);
	if (dot > 0.9995)
	{
		for (var i = 0; i < 4; i++)
			qout[i] = lerp(q0[i], q1[i], percent)
	}
	else
	{
		var theta = radtodeg(arccos(dot));
		var sin_theta = dsin(theta);
		var weight0 = dsin((1 - percent) * theta) / sin_theta;
		var weight1 = dsin(percent * theta) / sin_theta;
		for (var i = 0; i < 4; i++)
			qout[i] = q0[i] * weight0 + q1[i] * weight1
	}

	var qlength = sqrt(qout[0] * qout[0] + qout[1] * qout[1] + qout[2] * qout[2] + qout[3] * qout[3]);
	if (qlength > 0)
		for (var i = 0; i < 4; i++)
			qout[i] /= qlength

	var w = qout[0], x = qout[1], y = qout[2], z = qout[3];
	var resultmatrix = matrix_create(vec3(0), vec3(0), vec3(1));
	resultmatrix[MAT_00] = 1 - 2 * (y * y + z * z)
	resultmatrix[MAT_01] = 2 * (x * y - z * w)
	resultmatrix[MAT_02] = 2 * (x * z + y * w)
	resultmatrix[MAT_10] = 2 * (x * y + z * w)
	resultmatrix[MAT_11] = 1 - 2 * (x * x + z * z)
	resultmatrix[MAT_12] = 2 * (y * z - x * w)
	resultmatrix[MAT_20] = 2 * (x * z - y * w)
	resultmatrix[MAT_21] = 2 * (y * z + x * w)
	resultmatrix[MAT_22] = 1 - 2 * (x * x + y * y)

	// Mine-imator composes Euler rotations as Y * X * Z. Extract the same order
	// directly; the generic global extractor uses another decomposition and can
	// return a different pose for otherwise valid quaternion matrices.
	var sinx = clamp(-resultmatrix[MAT_12], -1, 1);
	var rot_x = radtodeg(arcsin(sinx));
	var cosx = sqrt(max(0, 1 - sinx * sinx));
	var rot_y, rot_z;
	if (cosx > 0.00001)
	{
		rot_y = radtodeg(arctan2(resultmatrix[MAT_02], resultmatrix[MAT_22]));
		rot_z = radtodeg(arctan2(resultmatrix[MAT_10], resultmatrix[MAT_11]));
	}
	else
	{
		// At the gimbal singularity keep Z fixed and place the combined angle in Y.
		rot_y = radtodeg(arctan2(-resultmatrix[MAT_20], resultmatrix[MAT_00]));
		rot_z = 0;
	}
	return [rot_x, rot_y, rot_z]
}
