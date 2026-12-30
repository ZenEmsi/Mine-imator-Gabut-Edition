"""Static schema and packing checks for native keyframeable rig properties."""
from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[1]


def source(path):
    return (ROOT / path).read_text(encoding="utf8")


enum = source("GmProject/scripts/enums/enums.gml")
value_block = enum.split("enum e_value\n\t{", 1)[1].split("\n\t}", 1)[0]
value_names = re.findall(r"^\s*([A-Z][A-Z0-9_]*)\s*,?\s*$", value_block, re.M)
channels = ["RIG_MODE", "RIG_BLEND", "RIG_LOCK", "RIG_PARENT_SPACE", "RIG_STRETCH"]
assert value_names[-5:] == channels, value_names[-5:]

startup = source("GmProject/scripts/app_startup_lists/app_startup_lists.gml")
names = startup.split("// Values", 1)[1].split("//", 1)[0]
assert re.findall(r'"(RIG_[A-Z_]+)"', names)[-5:] == channels

batch = source("GmProject/scripts/tl_update_values_batch/tl_update_values_batch.gml")
assert "value_type[e_value_type.RIG]" in batch
assert "e_value.RIG_MODE; vid <= e_value.RIG_STRETCH" in batch
interpolation = source("GmProject/scripts/tl_value_interpolate/tl_value_interpolate.gml")
assert "case e_value.RIG_MODE:" in interpolation
assert "case e_value.RIG_PARENT_SPACE:" in interpolation

load = source("GmProject/scripts/project_load_timeline/project_load_timeline.gml")
assert "value_type[e_value_type.RIG] = true" in load
for channel in channels:
    assert f"value_default[e_value.{channel}]" in load
save_values = source("GmProject/scripts/project_save_values/project_save_values.gml")
load_values = source("GmProject/scripts/project_load_values/project_load_values.gml")
history_keys = source("GmProject/scripts/history_save_keyframes/history_save_keyframes.gml")
copy_keys = source("GmProject/scripts/tl_keyframes_copy/tl_keyframes_copy.gml")
paste_keys = source("GmProject/scripts/tl_keyframes_paste/tl_keyframes_paste.gml")
assert "for (var v = 0; v < e_value.amount; v++)" in save_values
assert "value_name_list" in save_values and "value_name_list" in load_values
assert "for (var v = 0; v < e_value.amount; v++)" in history_keys
assert "for (var v = 0; v < e_value.amount; v++)" in copy_keys
assert "for (var v = 0; v < e_value.amount; v++)" in paste_keys

render = source("GmProject/scripts/render_world_tl/render_world_tl.gml")
cpp = source("CppProject/BlenderRig.cpp")
decoder = source("CppProject/BlenderRigMode.hpp")
assert "100000000000 + rigparent * 5010005000" in render
assert "decodeBlenderRigMode" in cpp
assert "payload/5010005000LL" in decoder
assert "remaining/5005000LL" in decoder and "remaining/5000LL" in decoder

# Exercise every encoded discrete choice and representative endpoint values.
for parent in range(16):
    for mode in range(4):
        for blend in (0, 375, 1000):
            for lock in (0, 430, 1000):
                for stretch in (0, 610, 1000):
                    mode_code = mode * 1001 + (blend if mode == 3 else 0)
                    packed = (100000000000 + parent * 5010005000 + stretch * 5005000 +
                              lock * 5000 + mode_code)
                    payload = packed - 100000000000
                    got_parent = payload // 5010005000
                    remaining = payload % 5010005000
                    got_stretch = remaining // 5005000
                    remaining %= 5005000
                    got_lock = remaining // 5000
                    got_mode_code = remaining % 5000
                    assert (got_parent, got_stretch, got_lock) == (parent, stretch, lock)
                    assert got_mode_code // 1001 == mode
                    assert got_mode_code % 1001 == (blend if mode == 3 else 0)

actions = source("GmProject/scripts/tab_frame_editor_transform/tab_frame_editor_transform.gml")
for channel in channels:
    assert f"tl_value_set(e_value.{channel}," in actions
print("PASS rig timeline channel schema, discrete/continuous packing, and generic save/interpolation wiring")
