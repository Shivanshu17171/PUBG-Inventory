# Run: blender -b --python build_weapons.py -- <output folder>
# Shotgun and sniper rifle for the inventory. Barrel points along +X, top is +Z, pivot at bottom center.
import bpy, math, os, sys
from mathutils import Vector
_here = os.path.dirname(os.path.abspath(__file__)) if '__file__' in globals() else '.'
_src = os.environ.get('HELPERS') or os.path.join(_here, '..', 'Throwables', 'build.py')
exec(open(_src).read().split("items=[")[0])

def box(name, size, loc, m, rot=(0,0,0), bv=0.003):
    bpy.ops.mesh.primitive_cube_add(size=1, location=loc)
    o = bpy.context.active_object; o.name = name; o.scale = size; o.rotation_euler = rot
    bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
    assign(o, m); bevel(o, bv, 2); return o

def tube(name, r, length, x0, z, m, y=0.0, verts=24):
    bpy.ops.mesh.primitive_cylinder_add(vertices=verts, radius=r, depth=length, location=(x0 + length/2, y, z), rotation=(0, math.radians(90), 0))
    o = bpy.context.active_object; o.name = name; assign(o, m); return o

def finish(parts, name):
    for p in parts: smooth(p)
    bpy.ops.object.select_all(action='DESELECT')
    for p in parts: p.select_set(True)
    bpy.context.view_layer.objects.active = parts[0]
    bpy.ops.object.transform_apply(location=False, rotation=True, scale=True)
    o = join(parts, name)
    bb = [o.matrix_world @ Vector(c) for c in o.bound_box]
    o.location = (-(min(v.x for v in bb)+max(v.x for v in bb))/2, -(min(v.y for v in bb)+max(v.y for v in bb))/2, -min(v.z for v in bb))
    bpy.ops.object.transform_apply(location=True, rotation=False, scale=False)
    return o

def shotgun():
    reset()
    steel = mat('M_Shotgun_Steel', (0.08, 0.08, 0.09), 0.35, 1.0)
    wood = mat('M_Shotgun_Wood', (0.22, 0.10, 0.04), 0.55)
    dark = mat('M_Shotgun_Dark', (0.03, 0.03, 0.03), 0.6)
    p = []
    p.append(tube('Barrel', 0.011, 0.50, 0.20, 0.105, steel))
    p.append(tube('Magazine', 0.012, 0.40, 0.20, 0.080, steel))
    p.append(tube('Pump', 0.019, 0.18, 0.28, 0.082, wood, verts=32))
    p.append(box('Receiver', (0.22, 0.034, 0.065), (0.10, 0, 0.090), steel))
    p.append(box('TriggerGuard', (0.07, 0.010, 0.010), (0.06, 0, 0.050), dark))
    p.append(box('Trigger', (0.006, 0.006, 0.025), (0.06, 0, 0.060), dark))
    p.append(box('Grip', (0.07, 0.032, 0.11), (-0.03, 0, 0.040), wood, rot=(0, math.radians(-25), 0)))
    p.append(box('Stock', (0.30, 0.036, 0.07), (-0.19, 0, 0.055), wood, rot=(0, math.radians(6), 0), bv=0.008))
    p.append(box('ButtPad', (0.015, 0.038, 0.085), (-0.345, 0, 0.040), dark, rot=(0, math.radians(6), 0)))
    p.append(box('Bead', (0.006, 0.004, 0.006), (0.695, 0, 0.119), steel, bv=0.001))
    return finish(p, 'SM_Shotgun')

def sniper():
    reset()
    steel = mat('M_Sniper_Steel', (0.07, 0.07, 0.08), 0.3, 1.0)
    wood = mat('M_Sniper_Wood', (0.20, 0.10, 0.04), 0.5)
    dark = mat('M_Sniper_Dark', (0.03, 0.03, 0.03), 0.55)
    glass = mat('M_Sniper_Lens', (0.10, 0.25, 0.35), 0.05, 0.6)
    p = []
    p.append(tube('Barrel', 0.010, 0.62, 0.20, 0.100, steel))
    p.append(tube('Muzzle', 0.013, 0.05, 0.80, 0.100, steel))
    p.append(box('Forestock', (0.42, 0.038, 0.045), (0.32, 0, 0.082), wood, bv=0.008))
    p.append(box('Receiver', (0.20, 0.032, 0.045), (0.05, 0, 0.100), steel))
    p.append(tube('BoltHandle', 0.004, 0.04, -0.01, 0.105, steel, y=0.03))
    bpy.ops.mesh.primitive_uv_sphere_add(radius=0.008, location=(0.0, 0.05, 0.105)); k = bpy.context.active_object; assign(k, steel); p.append(k)
    p[-2].rotation_euler = (0, math.radians(90), math.radians(90))
    p.append(box('Magazine', (0.06, 0.026, 0.05), (0.07, 0, 0.060), dark))
    p.append(box('TriggerGuard', (0.07, 0.010, 0.010), (-0.02, 0, 0.045), dark))
    p.append(box('Grip', (0.08, 0.034, 0.10), (-0.09, 0, 0.055), wood, rot=(0, math.radians(-20), 0)))
    p.append(box('Stock', (0.30, 0.036, 0.075), (-0.25, 0, 0.070), wood, rot=(0, math.radians(4), 0), bv=0.01))
    p.append(box('CheekRest', (0.14, 0.034, 0.02), (-0.22, 0, 0.115), wood, bv=0.006))
    p.append(box('ButtPad', (0.015, 0.038, 0.09), (-0.405, 0, 0.058), dark, rot=(0, math.radians(4), 0)))
    # scope
    p.append(tube('ScopeBody', 0.015, 0.26, -0.06, 0.160, dark, verts=32))
    p.append(tube('ScopeFront', 0.022, 0.07, 0.20, 0.160, dark, verts=32))
    p.append(tube('ScopeBack', 0.019, 0.05, -0.10, 0.160, dark, verts=32))
    p.append(tube('Lens', 0.019, 0.003, 0.27, 0.160, glass, verts=32))
    p.append(box('Turret', (0.02, 0.02, 0.03), (0.07, 0, 0.180), dark, bv=0.002))
    for x in (0.0, 0.14):
        p.append(box('Mount', (0.02, 0.02, 0.04), (x, 0, 0.130), steel, bv=0.002))
    return finish(p, 'SM_SniperRifle')

def render_side(o, fname):
    s = bpy.context.scene
    s.render.engine = 'CYCLES'; s.cycles.samples = 64; s.cycles.device = 'CPU'
    s.render.film_transparent = True; s.render.resolution_x = s.render.resolution_y = 256
    s.view_settings.view_transform = 'AgX'
    w = bpy.data.worlds.new('W'); s.world = w; w.use_nodes = True
    w.node_tree.nodes['Background'].inputs['Strength'].default_value = 0.35
    d = o.dimensions; center = Vector((0, 0, d.z/2))
    cam_d = bpy.data.cameras.new('Cam'); cam_d.type = 'ORTHO'; cam_d.ortho_scale = d.x * 1.08
    cam = bpy.data.objects.new('Cam', cam_d); s.collection.objects.link(cam); s.camera = cam
    v = Vector((0.15, -1.0, 0.25)).normalized(); cam.location = center + v * 2.0
    cam.rotation_euler = (center - cam.location).to_track_quat('-Z', 'Y').to_euler()
    cam.rotation_euler.rotate_axis('Z', math.radians(-20))
    for loc, en, sz in (((0.4, -1.0, 1.0), 14.0, 0.6), ((-1.0, -0.3, 0.4), 4.0, 0.6), ((0.2, 1.0, 0.6), 8.0, 0.5)):
        ld = bpy.data.lights.new('L', 'AREA'); ld.energy = en; ld.size = sz
        lo = bpy.data.objects.new('L', ld); s.collection.objects.link(lo)
        lo.location = center + Vector(loc) * 0.8
        lo.rotation_euler = (center - lo.location).to_track_quat('-Z', 'Y').to_euler()
    s.render.filepath = os.path.join(OUT, fname + '.png')
    bpy.ops.render.render(write_still=True)

for sm, tex, fn in (('SM_Shotgun', 'T_Icon_Shotgun', shotgun), ('SM_SniperRifle', 'T_Icon_SniperRifle', sniper)):
    o = fn(); o.name = sm
    print(sm, 'dims', tuple(round(x, 3) for x in o.dimensions), 'tris', sum(len(q.vertices) - 2 for q in o.data.polygons))
    export(o, sm)
    render_side(o, tex)
