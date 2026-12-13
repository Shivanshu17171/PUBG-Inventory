# Run: blender -b --python build_adrenaline.py -- <output folder>
# Uses the helpers from ..\Throwables\build.py
import bpy, math, os, sys
from mathutils import Vector
exec(open(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'Throwables', 'build.py')).read().split("items=[")[0].replace("ortho_scale=h*1.25","ortho_scale=h*0.9"))

def lathe_x(profile, name, seg=40):
    o = lathe(profile, name, seg)
    o.rotation_euler = (0, math.radians(90), 0)
    return o

def adrenaline():
    reset()
    barrel_m = mat('M_Adrenaline_Barrel', (0.95, 0.62, 0.06), 0.35)
    liquid_m = mat('M_Adrenaline_Liquid', (1.0, 0.38, 0.0), 0.2)
    plastic = mat('M_Adrenaline_Plastic', (0.85, 0.12, 0.10), 0.45)
    white = mat('M_Adrenaline_White', (0.9, 0.9, 0.88), 0.5)
    metal = mat('M_Adrenaline_Needle', (0.75, 0.75, 0.78), 0.2, 1.0)
    label = mat('M_Adrenaline_Label', (0.92, 0.92, 0.90), 0.6)
    R = 0.011
    parts = []
    # all built along Z first, then the whole thing is laid down on its side
    barrel = lathe([(R, 0.0), (R, 0.11)], 'Barrel'); assign(barrel, barrel_m); parts.append(barrel)
    liq = lathe([(R*0.85, 0.012), (R*0.85, 0.085)], 'Liquid'); assign(liq, liquid_m); parts.append(liq)
    lab = cyl(R + 0.0005, 0.022, 0.045, 40, 'Label'); assign(lab, label); parts.append(lab)
    tip = lathe([(R, 0.0), (0.004, -0.012), (0.0025, -0.016)], 'Tip'); assign(tip, white); parts.append(tip)
    needle = cyl(0.0007, 0.022, -0.038, 12, 'Needle'); assign(needle, metal); parts.append(needle)
    cap = lathe([(0.0042, -0.014), (0.0042, -0.044), (0.0, -0.046)], 'NeedleCap'); assign(cap, plastic); parts.append(cap)
    # finger flange at the back
    bpy.ops.mesh.primitive_cube_add(size=1, location=(0, 0, 0.112))
    fl = bpy.context.active_object; fl.scale = (0.016, 0.044, 0.004); assign(fl, white); bevel(fl, 0.0015, 2); parts.append(fl)
    # plunger rod and thumb press
    rod = cyl(0.0035, 0.045, 0.085, 16, 'Rod'); assign(rod, white); parts.append(rod)
    stopper = cyl(R*0.92, 0.006, 0.084, 32, 'Stopper'); assign(stopper, plastic); parts.append(stopper)
    thumb = cyl(0.012, 0.004, 0.130, 32, 'Thumb'); assign(thumb, plastic); bevel(thumb, 0.0012, 2); parts.append(thumb)
    for p in parts: smooth(p)
    o = join(parts, 'SM_Adrenaline')
    # lay it down: long axis along X, resting on the ground, pivot at bottom center
    o.rotation_euler = (0, math.radians(90), math.radians(0))
    bpy.ops.object.transform_apply(location=False, rotation=True, scale=False)
    bb = [o.matrix_world @ Vector(c) for c in o.bound_box]
    minx = min(v.x for v in bb); maxx = max(v.x for v in bb); minz = min(v.z for v in bb)
    miny = min(v.y for v in bb); maxy = max(v.y for v in bb)
    o.location = (-(minx + maxx) / 2, -(miny + maxy) / 2, -minz)
    bpy.ops.object.transform_apply(location=True, rotation=False, scale=False)
    return o

o = adrenaline()
print('SM_Adrenaline dims', tuple(round(x, 3) for x in o.dimensions), 'tris', sum(len(p.vertices) - 2 for p in o.data.polygons))
export(o, 'SM_Adrenaline')
render_icon(o, 'T_Icon_Adrenaline')
