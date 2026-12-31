"""
HELIOS: STORMBREAK — Blender Rig & FBX Generator for Thor (SK_Thor) + Mjolnir (SM_Mjolnir)
Usage (requires Blender 4.x):
  blender -b --factory-startup --python-exit-code 1 --python Tools/Blender/build_thor_rig.py
Outputs:
  Content/Characters/Thor/Meshes/SK_Thor.fbx
  Content/Weapons/Mjolnir/SM_Mjolnir.fbx
"""
from pathlib import Path
import bpy

ROOT = Path(__file__).resolve().parents[2]
OUT_THOR = ROOT / "Content/Characters/Thor/Meshes/SK_Thor.fbx"
OUT_MJOLNIR = ROOT / "Content/Weapons/Mjolnir/SM_Mjolnir.fbx"
OUT_THOR.parent.mkdir(parents=True, exist_ok=True)
OUT_MJOLNIR.parent.mkdir(parents=True, exist_ok=True)

bpy.ops.wm.read_factory_settings(use_empty=True)

def make_mat(name, color, metallic=0.85, roughness=0.28, emission=None):
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    bsdf = m.node_tree.nodes["Principled BSDF"]
    bsdf.inputs["Base Color"].default_value = (*color, 1.0)
    bsdf.inputs["Metallic"].default_value = metallic
    bsdf.inputs["Roughness"].default_value = roughness
    if emission:
        bsdf.inputs["Emission Color"].default_value = (*emission, 1.0)
        bsdf.inputs["Emission Strength"].default_value = 4.0
    return m

m_steel = make_mat("MI_Thor_Steel", (0.76, 0.80, 0.85), 0.92, 0.24)
m_dark = make_mat("MI_Thor_ArmorDark", (0.12, 0.14, 0.18), 0.72, 0.36)
m_cape = make_mat("MI_Thor_CapeRed", (0.62, 0.06, 0.08), 0.05, 0.70)
m_storm = make_mat("MI_Thor_Lightning", (0.45, 0.90, 1.0), 0.1, 0.15, (0.35, 0.85, 1.0))

bpy.ops.object.armature_add(location=(0, 0, 0))
arm = bpy.context.active_object
arm.name = "SKEL_Thor"
bpy.ops.object.mode_set(mode="EDIT")
eb = arm.data.edit_bones
eb.remove(eb[0])

def add_bone(name, head, tail, parent=None):
    b = eb.new(name); b.head = head; b.tail = tail
    if parent: b.parent = eb[parent]

add_bone("root", (0, 0, 0), (0, 0, 0.2))
add_bone("pelvis", (0, 0, 1.0), (0, 0, 1.18), "root")
add_bone("spine_01", (0, 0, 1.18), (0, 0, 1.40), "pelvis")
add_bone("spine_02", (0, 0, 1.40), (0, 0, 1.62), "spine_01")
add_bone("neck_01", (0, 0, 1.62), (0, 0, 1.74), "spine_02")
add_bone("head", (0, 0, 1.74), (0, 0, 2.02), "neck_01")
for side, s in [("l", -1), ("r", 1)]:
    add_bone(f"upperarm_{side}", (s*0.26, 0, 1.58), (s*0.56, 0, 1.40), "spine_02")
    add_bone(f"lowerarm_{side}", (s*0.56, 0, 1.40), (s*0.84, 0, 1.28), f"upperarm_{side}")
    add_bone(f"hand_{side}", (s*0.84, 0, 1.28), (s*0.96, 0, 1.24), f"lowerarm_{side}")
    add_bone(f"thigh_{side}", (s*0.14, 0, 1.0), (s*0.15, 0, 0.54), "pelvis")
    add_bone(f"calf_{side}", (s*0.15, 0, 0.54), (s*0.15, 0, 0.12), f"thigh_{side}")
prev = "spine_02"
for i in range(5):
    z0 = 1.56 - i * 0.28
    add_bone(f"cape_0{i+1}", (0, 0.20 + i*0.02, z0), (0, 0.22 + i*0.02, z0 - 0.28), prev)
    prev = f"cape_0{i+1}"
bpy.ops.object.mode_set(mode="OBJECT")

bpy.ops.export_scene.fbx(filepath=str(OUT_THOR), use_selection=False, add_leaf_bones=False)

# Standalone interactable Mjolnir FBX
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.mesh.primitive_cube_add(location=(0, 0, 0.34))
h = bpy.context.active_object; h.name = "Mjolnir_Head"; h.scale = (0.16, 0.11, 0.105)
h.data.materials.append(make_mat("MI_Uru", (0.72, 0.77, 0.82), 0.94, 0.22))
bpy.ops.mesh.primitive_cylinder_add(location=(0, 0, 0.09), radius=0.028, depth=0.44)
g = bpy.context.active_object; g.name = "Mjolnir_Grip"
bpy.ops.export_scene.fbx(filepath=str(OUT_MJOLNIR), use_selection=False)
print("Exported:", OUT_THOR, OUT_MJOLNIR)
