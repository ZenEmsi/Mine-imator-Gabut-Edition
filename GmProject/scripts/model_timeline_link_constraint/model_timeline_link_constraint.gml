/// @desc Links a model part to another part using a built-in timeline modifier.
/// @arg timeline
/// @arg modifier type
/// @arg target part name
/// @arg target value ID

function model_timeline_link_constraint(timeline, modifiertype, targetname, valueid)
{
	if (targetname = "" || timeline.part_of = null)
		return 0
	
	var root = timeline;
	while (root.part_of != null && root.part_of.type = e_tl_type.MODEL_PART)
		root = root.part_of
	
	var owner = (root.part_of != null ? root.part_of : root);
	var target = null;
	with (owner)
		target = tl_part_find(targetname)
	if (target = null || target = timeline)
		return 0
	
	var modifier = tl_modifier_find(timeline, modifiertype);
	if (modifier = null)
	{
		modifier = new_tl(e_tl_type.MODIFIER)
		modifier.modifier_type = modifiertype
		modifier.animated = timeline.animated
		modifier.modifier_parent = null
		modifier.name = ""
		with (modifier)
		{
			tl_update()
			tl_set_parent(timeline)
		}
	}
	
	modifier.value_default[valueid] = target
	modifier.value[valueid] = target
	modifier.update_matrix = true
	tl_modifier_apply(timeline, modifiertype)
	return modifier
}
