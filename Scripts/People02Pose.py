"""Measure local template limb positions for tailoring, without exporting mesh or animations."""
from pathlib import Path
import unreal as u

mesh = u.load_asset('/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple')
pose = u.AnimPoseExtensions.get_reference_pose(mesh.get_editor_property('skeleton'))
out = []
for name in u.AnimPoseExtensions.get_bone_names(pose):
    p = u.AnimPoseExtensions.get_bone_pose(pose, name, u.AnimPoseSpaces.WORLD).translation
    out.append(f'{name} {p.x:.2f} {p.y:.2f} {p.z:.2f}')
Path(u.Paths.project_saved_dir(), 'People02Pose.txt').write_text('\n'.join(out))
u.log('People02 pose measured')
