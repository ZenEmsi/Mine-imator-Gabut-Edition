function action_toolbar_export_image()
{
	if (!physics_before_export())
		return 0
	popup_show(popup_exportimage)
}
