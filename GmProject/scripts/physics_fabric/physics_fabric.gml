// A grid of distance constraints with structural and shear links.
function physics_fabric(dt)
{
	var side = ph_grid + 1;
	if (dt = 0)
		gabut_jolt(1, 0.2, 0.2, 0.2, ph_mass / (side * side), ph_friction, ph_bounce, ph_damping, 0)
	for (var iy = 0; iy < side; iy++)
	for (var ix = 0; ix < side; ix++)
	{
		var idx = iy * side + ix;
		var pinned = (iy = 0 && (!ph_corners || ix = 0 || ix = ph_grid));
		var anchorpos = point3D_mul_matrix(point3D(-8 + ix * 16 / ph_grid, 0, 8 - iy * 16 / ph_grid), matrix_render);
		if (dt = 0)
		{
			var handle = gabut_jolt(3, anchorpos[X], anchorpos[Y], anchorpos[Z], pinned ? 2 : 1, 1, 1, 0, 0);
			array_push(ph_nodes, handle)
			if (ix > 0)
				gabut_jolt(7, handle, ph_nodes[idx - 1], 0, 0, 0, 0, 0, 0)
			if (iy > 0)
			{
				gabut_jolt(7, handle, ph_nodes[idx - side], 0, 0, 0, 0, 0, 0)
				if (ix > 0)
					gabut_jolt(7, handle, ph_nodes[idx - side - 1], 0, 0, 0, 0, 0, 0)
				if (ix < ph_grid)
					gabut_jolt(7, handle, ph_nodes[idx - side + 1], 0, 0, 0, 0, 0, 0)
			}
		}
		else if (pinned)
			gabut_jolt(6, ph_nodes[idx], anchorpos[X], anchorpos[Y], anchorpos[Z], dt, 0, 0, 0)
		else if (app.ph_wind > 0)
			gabut_jolt(8, ph_nodes[idx], 0, 0, 0, 0, 0, app.ph_wx, app.ph_wy)
	}
}

function physics_draw_fabric()
{
	if (ph_mesh != null)
		vbuffer_destroy(ph_mesh)
	var invmat = matrix_inverse_ext(matrix_render);
	var side = ph_grid + 1;
	var points = [];
	for (var idx = 0; idx < array_length(ph_nodes); idx++)
	{
		var vertexpos = point3D_mul_matrix(physics_position(ph_nodes[idx]), invmat);
		var texu = temp.shape_tex_hoffset + temp.shape_tex_hrepeat * (idx mod side) / ph_grid;
		var texv = temp.shape_tex_voffset + temp.shape_tex_vrepeat * floor(idx / side) / ph_grid;
		if (temp.shape_tex_hmirror != temp.shape_invert)
			texu = 1 - texu
		if (temp.shape_tex_vmirror != temp.shape_invert)
			texv = 1 - texv
		array_push(points, [vertexpos[X], vertexpos[Y], vertexpos[Z], texu, texv])
	}
	vbuffer_start()
	for (var iy = 0; iy < ph_grid; iy++)
	for (var ix = 0; ix < ph_grid; ix++)
	{
		var idx = iy * side + ix;
		physics_triangle(points[idx], points[idx + 1], points[idx + side + 1], temp.shape_invert)
		physics_triangle(points[idx + side], points[idx], points[idx + side + 1], temp.shape_invert)
	}
	ph_mesh = vbuffer_done()
}

function physics_triangle(va, vb, vc, flip)
{
	vbuffer_add_triangle_real(va[0],va[1],va[2],vb[0],vb[1],vb[2],vc[0],vc[1],vc[2],va[3],va[4],vb[3],vb[4],vc[3],vc[4],flip)
}
