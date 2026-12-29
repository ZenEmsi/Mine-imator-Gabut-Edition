function action_project_render_ssao(enabled)
{
	action_project_render_preset_edit_locked()
	
	var settings = render_preset_edit.renderer[renderer_edit];
	
	if (!history_undo && !history_redo)
		history_set_var(action_project_render_ssao, settings.ssao, enabled, true)
	
	settings.ssao = enabled
}

function action_project_render_ssao_ratio(value, add)
{
	if (!history_undo && !history_redo)
		history_set_var(action_project_render_ssao_ratio, project_render_ssao_ratio, project_render_ssao_ratio * add + value / 100, true)
	
	project_render_ssao_ratio = project_render_ssao_ratio * add + value / 100
}

function action_project_render_ssao_ratio_balance(value, add)
{
	if (!history_undo && !history_redo)
		history_set_var(action_project_render_ssao_ratio_balance, project_render_ssao_ratio_balance, project_render_ssao_ratio_balance * add + value / 100, true)
	
	project_render_ssao_ratio_balance = project_render_ssao_ratio_balance * add + value / 100
}
