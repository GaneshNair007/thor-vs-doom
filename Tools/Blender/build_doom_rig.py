"""
HELIOS: STORMBREAK — Blender Rig & FBX Generator for Doctor Doom (SK_Doom)
Usage (requires Blender 4.x):
  blender -b --factory-startup --python-exit-code 1 --python Tools/Blender/build_doom_rig.py
Outputs:
  Content/Characters/Doom/Meshes/SK_Doom.fbx
Inspired by Mnilax/aegis Blender -> Python modular armature methodology.
Note: Unofficial non-commercial fan prototype script.
"""
import math
from pathlib import Path
import bpy

OUT = Path(__file__).resolve().parents[2] / "Content/Characters/Doom/Meshes/SK_Doom.fbx"
OUT.parent.mkdir(parents=True, exist_ok=True)

bpy.ops.wm.read_factory_settings(use_empty=True)
col = bpy.context.collection

def make_mat(name, color, metallic=0.85, roughness=0.28, emission=None):
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    bsdf = m.node_tree.nodes["Principled BSDF"]
    bsdf.inputs["Base Color"].default_value = (*color, 1.0)
    bsdf.inputs["Metallic"].default_value = metallic
    bsdf.inputs["Roughness"].default_value = roughness
    if emission:
        bsdf.inputs["Emission Color"].default_value = (*emission, 1.0)
        bsdf.inputs["Emission Strength"].default_value = 3.5
    return m

m_silver = make_mat("MI_Doom_Alloy", (0.68, 0.72, 0.76), 0.94, 0.24)
m_green = make_mat("MI_Doom_Cloak", (0.06, 0.24, 0.11), 0.05, 0.72)
m_gold = make_mat("MI_Doom_Gold", (0.85, 0.66, 0.24), 0.92, 0.26)
m_energy = make_mat("MI_Doom_Energy", (0.14, 0.95, 0.36), 0.1, 0.2, (0.12, 1.0, 0.38))

# Build deforming UE-compatible humanoid + cloak armature
bpy.ops.object.armature_add(location=(0, 0, 0))
arm_obj = bpy.context.active_object
arm_obj.name = "SKEL_Doom"
bpy.ops.object.mode_set(mode="EDIT")
eb = arm_obj.data.edit_bones
eb.remove(eb[0])

def add_bone(name, head, tail, parent=None):
    b = eb.new(name)
    b.head = head
    b.tail = tail
    if parent:
        b.parent = eb[parent]
    return b

add_bone("root", (0, 0, 0), (0, 0, 0.2))
add_bone("pelvis", (0, 0, 0.96), (0, 0, 1.12), "root")
add_bone("spine_01", (0, 0, 1.12), (0, 0, 1.32), "pelvis")
add_bone("spine_02", (0, 0, 1.32), (0, 0, 1.54), "spine_01")
add_bone("neck_01", (0, 0, 1.54), (0, 0, 1.66), "spine_02")
add_bone("head", (0, 0, 1.66), (0, 0, 1.94), "neck_01")

for side, s in [("l", -1), ("r", 1)]:
    add_bone(f"clavicle_{side}", (s*0.08, 0, 1.50), (s*0.22, 0, 1.50), "spine_02")
    add_bone(f"upperarm_{side}", (s*0.22, 0, 1.50), (s*0.50, 0, 1.34), f"clavicle_{side}")
    add_bone(f"lowerarm_{side}", (s*0.50, 0, 1.34), (s*0.76, 0, 1.24), f"upperarm_{side}")
    add_bone(f"hand_{side}", (s*0.76, 0, 1.24), (s*0.88, 0, 1.20), f"lowerarm_{side}")
    add_bone(f"thigh_{side}", (s*0.12, 0, 0.96), (s*0.13, 0, 0.52), "pelvis")
    add_bone(f"calf_{side}", (s*0.13, 0, 0.52), (s*0.13, 0, 0.12), f"thigh_{side}")
    add_bone(f"foot_{side}", (s*0.13, 0, 0.12), (s*0.13, -0.18, 0.02), f"calf_{side}")

# Cloak secondary motion bone chain
prev = "spine_02"
for i in range(5):
    z0 = 1.48 - i * 0.26
    name = f"cloak_0{i+1}"
    add_bone(name, (0, 0.18 + i * 0.02, z0), (0, 0.20 + i * 0.02, z0 - 0.26), prev)
    prev = name

bpy.ops.object.mode_set(mode="OBJECT")

def add_part(name, prim_fn, loc, scale, mat, bone):
    prim_fn(location=loc)
    obj = bpy.context.active_object
    obj.name = name
    obj.scale = scale
    obj.data.materials.append(mat)
    bpy.ops.object.transform_apply(scale=True)
    obj.parent = arm_obj
    obj.parent_type = "BONE"
    obj.parent_bone = bone

add_part("Torso_Plate", bpy.ops.mesh.primitive_cube_add, (0, 0, 1.34), (0.24, 0.15, 0.24), m_silver, "spine_02")
add_part("Chest_Clasp_L", bpy.ops.mesh.primitive_uv_sphere_add, (-0.18, -0.14, 1.46), (0.06, 0.04, 0.06), m_gold, "spine_02")
add_part("Chest_Clasp_R", bpy.ops.mesh.primitive_uv_sphere_add, (0.18, -0.14, 1.46), (0.06, 0.04, 0.06), m_gold, "spine_02")
add_part("Mask_Head", bpy.ops.mesh.primitive_cube_add, (0, -0.02, 1.76), (0.11, 0.12, 0.14), m_silver, "head")
add_part("Hood", bpy.ops.mesh.primitive_uv_sphere_add, (0, 0.02, 1.79), (0.16, 0.17, 0.18), m_green, "head")
add_part("Cloak_Upper", bpy.ops.mesh.primitive_cube_add, (0, 0.21, 1.22), (0.34, 0.03, 0.30), m_green, "cloak_01")
add_part("Cloak_Lower", bpy.ops.mesh.primitive_cube_add, (0, 0.26, 0.65), (0.44, 0.03, 0.38), m_green, "cloak_03")
add_part("Eye_Glow", bpy.ops.mesh.primitive_cube_add, (0, -0.145, 1.78), (0.075, 0.01, 0.018), m_energy, "head")

bpy.ops.export_scene.fbx(filepath=str(OUT), use_selection=False, add_leaf_bones=False, path_mode="COPY")
print("Exported:", OUT)
