import bpy, bmesh, math, os, sys
from mathutils import Vector
OUT=sys.argv[-1]
os.makedirs(OUT, exist_ok=True)

def reset():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    s=bpy.context.scene
    s.unit_settings.system='METRIC'; s.unit_settings.scale_length=1.0

def mat(name, color, rough=0.5, metal=0.0, alpha=1.0, emission=None):
    m=bpy.data.materials.new(name); m.use_nodes=True
    b=m.node_tree.nodes['Principled BSDF']
    b.inputs['Base Color'].default_value=(*color,1)
    b.inputs['Roughness'].default_value=rough
    b.inputs['Metallic'].default_value=metal
    if alpha<1:
        b.inputs['Alpha'].default_value=alpha
        b.inputs['Transmission Weight'].default_value=0.6
    return m

def assign(o,m):
    o.data.materials.clear(); o.data.materials.append(m)

def smooth(o, angle=40):
    bpy.context.view_layer.objects.active=o
    for p in o.data.polygons: p.use_smooth=True
    try:
        o.modifiers.new('ws','WEIGHTED_NORMAL')
    except Exception: pass

def cyl(r,h,z0,verts=32,name='c'):
    bpy.ops.mesh.primitive_cylinder_add(vertices=verts, radius=r, depth=h, location=(0,0,z0+h/2))
    o=bpy.context.active_object; o.name=name; return o

def bevel(o,w=0.002,seg=2):
    m=o.modifiers.new('bv','BEVEL'); m.width=w; m.segments=seg; m.limit_method='ANGLE'

def lathe(profile, name, seg=48):
    # profile: list of (r,z); builds a closed solid of revolution
    me=bpy.data.meshes.new(name); bm=bmesh.new()
    rings=[]
    for i in range(seg):
        a=2*math.pi*i/seg
        rings.append([bm.verts.new((r*math.cos(a), r*math.sin(a), z)) for r,z in profile])
    for i in range(seg):
        A=rings[i]; B=rings[(i+1)%seg]
        for j in range(len(profile)-1):
            bm.faces.new((A[j],B[j],B[j+1],A[j+1]))
    bot=bm.verts.new((0,0,profile[0][1])); top=bm.verts.new((0,0,profile[-1][1]))
    for i in range(seg):
        A=rings[i]; B=rings[(i+1)%seg]
        bm.faces.new((B[0],A[0],bot)); bm.faces.new((A[-1],B[-1],top))
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    bm.to_mesh(me); bm.free()
    o=bpy.data.objects.new(name, me); bpy.context.collection.objects.link(o)
    return o

def fuse_assembly(ztop, metal, ring_side=1, side_r=0.026, side_len=0.07, tilt=-8):
    # fuse head, striker lever (spoon) down the side, pull ring
    head=cyl(0.011,0.016,ztop,24,'Fuse'); assign(head,metal); bevel(head,0.0015)
    # spoon: thin bent strip, top part horizontal then down the side
    bpy.ops.mesh.primitive_cube_add(size=1, location=(side_r/2,0,ztop+0.017))
    s1=bpy.context.active_object; s1.scale=(side_r+0.002,0.012,0.003); s1.name='SpoonTop'
    bpy.ops.mesh.primitive_cube_add(size=1, location=(side_r+0.001,0,ztop+0.018-side_len/2))
    s2=bpy.context.active_object; s2.scale=(0.003,0.012,side_len); s2.rotation_euler=(0,math.radians(tilt),0); s2.name='SpoonSide'
    for s in (s1,s2): assign(s,metal); bevel(s,0.0008)
    bpy.ops.mesh.primitive_torus_add(major_radius=0.011, minor_radius=0.0015, location=(-0.004,0.016*ring_side,ztop+0.008), rotation=(math.radians(90),0,math.radians(20)))
    ring=bpy.context.active_object; ring.name='PullRing'; assign(ring,metal)
    return [head,s1,s2,ring]

def join(objs, name):
    bpy.ops.object.select_all(action='DESELECT')
    for o in objs: o.select_set(True)
    bpy.context.view_layer.objects.active=objs[0]
    for o in objs:
        bpy.context.view_layer.objects.active=o
        for m in list(o.modifiers): bpy.ops.object.modifier_apply(modifier=m.name)
    bpy.context.view_layer.objects.active=objs[0]
    bpy.ops.object.join(); o=bpy.context.active_object; o.name=name
    bpy.ops.object.origin_set(type='ORIGIN_CURSOR')  # origin at world origin = bottom center
    return o

def frag():
    body_m=mat('M_Frag_Body',(0.16,0.20,0.10),0.6); metal=mat('M_Grenade_Metal',(0.55,0.55,0.52),0.35,1.0)
    prof=[]
    for i in range(25):
        t=i/24; z=0.002+t*0.074; a=math.pi*t
        r=0.031*math.sin(a)**0.55+0.008
        if i in (0,24): r=0.012 if i==24 else 0.014
        prof.append((r,z))
    body=lathe(prof,'Body'); assign(body,body_m)
    # segmentation grooves: horizontal bands of a slightly darker torus
    groove=mat('M_Frag_Groove',(0.09,0.11,0.06),0.7)
    parts=[body]
    for z in (0.025,0.040,0.055):
        t=(z-0.002)/0.074; r=0.031*math.sin(math.pi*t)**0.55+0.008
        bpy.ops.mesh.primitive_torus_add(major_radius=r, minor_radius=0.0012, location=(0,0,z))
        g=bpy.context.active_object; assign(g,groove); parts.append(g)
    neck=cyl(0.010,0.006,0.074,24,'Neck'); assign(neck,metal); parts.append(neck)
    parts+=fuse_assembly(0.080,metal,side_r=0.030,side_len=0.045,tilt=-22)
    for p in parts: smooth(p)
    return join(parts,'SM_FragGrenade')

def can_grenade(name, body_color, band_color, label_color, h=0.11, r=0.03, holes=False):
    body_m=mat(name+'_Body',body_color,0.55); band=mat(name+'_Band',band_color,0.5); metal=mat('M_Grenade_Metal',(0.55,0.55,0.52),0.35,1.0)
    body=cyl(r,h,0.0,40,'Body'); assign(body,body_m); bevel(body,0.003,3)
    parts=[body]
    for z in (0.006,h-0.010):
        b=cyl(r+0.0008,0.004,z,40,'Band'); assign(b,band); parts.append(b)
    lab=cyl(r+0.0006,0.022,h*0.42,40,'Label'); assign(lab,mat(name+'_Label',label_color,0.6)); parts.append(lab)
    if holes:
        dark=mat(name+'_Holes',(0.02,0.02,0.02),0.8)
        for row,z in enumerate((h*0.25,h*0.75)):
            for k in range(10):
                a=k*2*math.pi/10+row*0.3
                bpy.ops.mesh.primitive_cylinder_add(vertices=12, radius=0.0042, depth=0.0016, location=((r-0.0002)*math.cos(a),(r-0.0002)*math.sin(a),z), rotation=(0,math.radians(90),a))
                o=bpy.context.active_object; assign(o,dark); parts.append(o)
    cap=cyl(r*0.55,0.006,h,32,'Cap'); assign(cap,metal); parts.append(cap)
    parts+=fuse_assembly(h+0.006,metal,side_r=r+0.002,side_len=h*0.6,tilt=0)
    for p in parts: smooth(p)
    return join(parts,name)

def molotov():
    glass=mat('M_Molotov_Glass',(0.20,0.45,0.18),0.08,0.0,alpha=0.55)
    liquid=mat('M_Molotov_Liquid',(0.85,0.45,0.05),0.2)
    rag=mat('M_Molotov_Rag',(0.42,0.30,0.18),0.95)
    prof=[(0.0,0.0),(0.031,0.0),(0.034,0.004),(0.035,0.012),(0.035,0.120),(0.032,0.140),(0.022,0.160),(0.013,0.175),(0.012,0.215),(0.0135,0.222),(0.0135,0.228),(0.0,0.228)]
    prof=prof[1:-1]
    bottle=lathe(prof,'Bottle'); assign(bottle,glass)
    lp=[(0.030,0.004),(0.0318,0.010),(0.0318,0.085)]
    liq=lathe(lp,'Liquid'); assign(liq,liquid)
    # rag stuffed in the neck and hanging out
    r1=cyl(0.0105,0.03,0.205,16,'RagNeck'); assign(r1,rag)
    bpy.ops.mesh.primitive_cube_add(size=1, location=(0.012,0,0.245))
    r2=bpy.context.active_object; r2.scale=(0.03,0.022,0.006); r2.rotation_euler=(0,math.radians(-35),math.radians(15)); assign(r2,rag)
    sub=r2.modifiers.new('s','SUBSURF'); sub.levels=2
    bpy.ops.mesh.primitive_cube_add(size=1, location=(0.024,0.004,0.225))
    r3=bpy.context.active_object; r3.scale=(0.006,0.018,0.04); r3.rotation_euler=(0,math.radians(15),0); assign(r3,rag)
    sub=r3.modifiers.new('s','SUBSURF'); sub.levels=2
    parts=[bottle,liq,r1,r2,r3]
    for p in parts: smooth(p)
    return join(parts,'SM_Molotov')

def export(o, fname):
    bpy.ops.object.select_all(action='DESELECT'); o.select_set(True)
    bpy.ops.export_scene.fbx(filepath=os.path.join(OUT,fname+'.fbx'), use_selection=True, apply_unit_scale=True,
        apply_scale_options='FBX_SCALE_UNITS', axis_forward='-Z', axis_up='Y', mesh_smooth_type='FACE', add_leaf_bones=False, bake_space_transform=True)

def render_icon(o, fname):
    s=bpy.context.scene
    s.render.engine='CYCLES'; s.cycles.samples=64; s.cycles.device='CPU'
    s.render.film_transparent=True; s.render.resolution_x=s.render.resolution_y=256
    s.view_settings.view_transform='AgX'
    w=bpy.data.worlds.new('W'); s.world=w; w.use_nodes=True
    w.node_tree.nodes['Background'].inputs['Strength'].default_value=0.25
    dims=o.dimensions; h=max(dims)
    center=Vector((0,0,dims.z/2))
    cam_d=bpy.data.cameras.new('Cam'); cam_d.type='ORTHO'; cam_d.ortho_scale=h*1.25
    cam=bpy.data.objects.new('Cam',cam_d); s.collection.objects.link(cam); s.camera=cam
    d=Vector((1.0,-1.2,0.55)).normalized()
    cam.location=center+d*1.0
    cam.rotation_euler=(center-cam.location).to_track_quat('-Z','Y').to_euler()
    for loc,en,sz in (((0.6,-0.8,1.0),3.0,0.15),((-0.8,-0.2,0.4),0.8,0.2),((0.2,0.9,0.6),1.6,0.12)):
        ld=bpy.data.lights.new('L','AREA'); ld.energy=en; ld.size=sz
        lo=bpy.data.objects.new('L',ld); s.collection.objects.link(lo)
        lo.location=center+Vector(loc)*0.3
        lo.rotation_euler=(center-lo.location).to_track_quat('-Z','Y').to_euler()
    s.render.filepath=os.path.join(OUT,fname+'.png')
    bpy.ops.render.render(write_still=True)

items=[('SM_FragGrenade','T_FragGrenade',frag),
       ('SM_SmokeGrenade','T_SmokeGrenade',lambda: can_grenade('SM_SmokeGrenade',(0.32,0.36,0.30),(0.85,0.85,0.85),(0.9,0.9,0.9),0.115,0.03)),
       ('SM_StunGrenade','T_StunGrenade',lambda: can_grenade('SM_StunGrenade',(0.10,0.10,0.11),(0.7,0.6,0.1),(0.12,0.12,0.13),0.105,0.025,holes=True)),
       ('SM_Molotov','T_Molotov',molotov)]
only=os.environ.get('ONLY')
for sm,tex,fn in items:
    if only and only!=sm: continue
    reset(); o=fn(); o.name=sm
    print(sm,'dims',tuple(round(x,3) for x in o.dimensions),'tris',sum(len(p.vertices)-2 for p in o.data.polygons))
    export(o,sm)
    render_icon(o,tex)
