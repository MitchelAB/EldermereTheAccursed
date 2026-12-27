"""Original weathering study on the existing Tarn beast, in centimetres."""
import sys
from pathlib import Path
from math import cos, sin, tau
from random import Random
import bpy
import bmesh
from mathutils import Vector

DIR=Path(__file__).resolve().parent
MOTION=DIR.parent/'TarnBeastMotion'
sys.path.insert(0,str(MOTION))
sys.dont_write_bytecode=True
from generate_motion import make_rig
from check_motion import load

NAME='SK_TarnScarred'
HIDE,DARK,BONE,EYE=range(4)
rand=Random(7418).uniform


def weather(obj):
    bm=bmesh.new()
    bm.from_mesh(obj.data)
    bm.verts.ensure_lookup_table()
    original=list(bm.verts)
    deform=bm.verts.layers.deform.verify()
    uv=bm.loops.layers.uv.active
    # The original sweep order is checked by make_rig. Preserve the original
    # skin, including jaw, fingers and tendons, except for the rebuilt details.
    snout=9814+72+84
    assert min(v.co.x for v in original[snout:snout+30])>70
    remove=original[snout:snout+30]
    for base in (10048,10622):
        remove+=original[base+217:base+259]
    bmesh.ops.delete(bm,geom=remove,context='VERTS')

    def sweep(rows,material,s=1,n=10,parent='head',breakage=0,rough=.05):
        centres=[Vector((x,s*y,z)) for x,y,z,*_ in rows]
        group=obj.vertex_groups[parent].index
        rings=[]
        for i,(p,row) in enumerate(zip(centres,rows)):
            a=(centres[min(i+1,len(rows)-1)]-centres[max(0,i-1)]).normalized()
            guide=Vector((0,1,0)) if abs(a.y)<.94 else Vector((0,0,1))
            u=(guide-a.dot(guide)*a).normalized()
            v=a.cross(u)
            rim=[]
            for j in range(n):
                theta=tau*j/n
                r=1+rough*(sin(5*theta+i*.26)+.4*sin(3*theta)+rand(-.4,.4))
                q=p+(u*row[3]*cos(theta)+v*row[-1]*sin(theta))*r
                if breakage and i==len(rows)-1:
                    q+=a*(breakage*rand(-.65,1.))
                vert=bm.verts.new(q)
                vert[deform][group]=1.
                rim.append(vert)
            rings.append(rim)
        def surface(points,slot,rounded=True):
            face=bm.faces.new(points)
            face.material_index=slot
            face.smooth=rounded
            face.normal_update()
            axis=max(range(3),key=lambda i:abs(face.normal[i]))
            for loop in face.loops:
                c=loop.vert.co
                loop[uv].uv=(c[(axis+1)%3]/240,c[(axis+2)%3]/240)
        surface(rings[0][::-1],material,False)
        for k,(prev,nxt) in enumerate(zip(rings,rings[1:])):
            for j in range(n):
                l=(j+1)%n
                surface((prev[j],prev[l],nxt[l],nxt[j]),material)
        surface(rings[-1],BONE if breakage else material,False)

    # Split nasal bridge around two exposed cavities. Shorten the original
    # upper muzzle at the fracture, removing the old rounded black cap.
    for v in original[snout-28:snout]:
        v.co.x-=max(0.,v.co.x-73)*.63
        v.co.z-=max(0.,v.co.x-70)*.19
    for s in (-1,1):
        sweep([(69,4.2,139,3.4,2.7),(73,4.1,138.8,3.8,3.),
               (77.8,3.6,136.8,3.,3.6),(80,3.3,135.9,2.2,2.7)],DARK,s,9)
        sweep([(60,2.5,148,2.8,1.1),(67,2.1,145.4,2.9,1.6),
               (73,1.8,143,2.2,1.4),(78,.95,141,1.2,1.4),
               (82+s*.8,.7,136,.65,.81)],BONE,s,10,breakage=1.3)
        sweep([(63,6.7,141,2.3,2.6),(71,7.5,139,1.7,2.3),
               (76,6.,135.7,1.7,1.8),(81,4.8,132,1.,1.2),
               (81.5,3.9,129.3,.46,.64)],BONE,s,9,breakage=.68)
        # Recessed orbital arch, split cheek flange and exposed fang roots.
        sweep([(56,10.4,150,2.2,2.3),(52,14.2,153.2,3.3,2.6),
               (44,17.4,157,4.8,3.4),(36,19.2,159,4.2,2.4),
               (24,23.7,158.4,.31,.45)],BONE,s,12)
        sweep([(56,10.6,144,1.6),(48,17,143,2.1),(40,18.7,144,2.6),
               (33,21.5,140.2,.13)],BONE,s)
        sweep([(47,14.1,139,2.2),(44,17,134,1.9),(38,18.8,129,.17)],BONE,s)
        for j in range(5):
            x=55+4.6*j
            z=139.5-.445*(x-55)
            sweep([(x-.9,7, z+3,1.55),(x,7.5,z,1.43),
                   (x-.73,7.2,z-rand(3,6),.17)],BONE,s,8)
        # Bent horn cores and compressed growth bands at the roots. The short
        # side breaks across a jagged, exposed cross-section.
        curve=[(41,11,156,6.8),(38,14,163,6.4),(33,18.7,169,5.7),
               (26,23,174,5.1),(18,27,177,4.3)]
        if s<0:
            curve+=[(14,28,178,3.8)]
        else:
            curve+=[(9,31,181,3.7),(1,34,187,3.1),(-3,35,193,2.2),
                    (-5,34,200,1.25),(-4,32,205,.14)]
        sweep(curve,BONE,s,18,breakage=3.9 if s<0 else 0,rough=.095)
        for k in range(3):
            start=Vector(curve[k][:3])
            stop=Vector(curve[k+1][:3])
            radius=curve[k][3]
            sweep([(*start.lerp(stop,.11),radius*.96),(*start.lerp(stop,.34),radius*1.09),
                   (*start.lerp(stop,.59),radius*.94)],BONE,s,16,rough=.08)
        if s<0:
            sweep([(25,24,173,2.3),(15,30,176,1.6),(8,31,178,.31)],BONE,s,8,breakage=1.)
        # Ragged spurs lean rearward beyond the original shoulder mantle.
        for i in range(3):
            scale=1.-.22*i
            sweep([(-5-i*4,26+i*3,149-i*4,5.3),(-18-i*5,40+i*2,153-i*5,3.8),
                   (-27-i*4,45+scale*(12 if s<0 else 5),156-i*5,2.1),
                   (-45,49+scale*(18 if s<0 else 5),162-i*6,.23)],
                  BONE if i==0 else DARK,s,11,parent='chest',breakage=1. if i==1 else 0)
    # Fracture traces on the bridge follow exposed cortex instead of crossing
    # the eye cavities. Sample the dorsal surface of the original bone.
    from mathutils.bvhtree import BVHTree
    cortical=[f for f in bm.faces if f.material_index==BONE]
    bm.verts.index_update()
    tree=BVHTree.FromPolygons([v.co for v in bm.verts],
                              [[v.index for v in f.verts] for f in cortical])
    for line in [[(46,-7),(48,-4),(47,-2),(51,0),(50,3),(53,6),(53,9)],
                 [(50,0),(54,-.7),(57,1),(62,.4)],[(63,-7),(66,-5),(65,-3),(68,-2)],
                 [(39,5),(42,3),(42,1),(45,-2),(48,-2)]]:
        samples=[]
        for a,b in zip(line,line[1:]):
            for k in range(4):
                x,y=Vector(a).lerp(Vector(b),k/4)
                p=tree.ray_cast((x,y,174),(0,0,-1))[0]
                if p:
                    samples.append((*p,rand(.14,.29)))
        if len(samples)>1:
            sweep(samples,DARK,n=5)
    bmesh.ops.triangulate(bm,faces=list(bm.faces))
    bm.to_mesh(obj.data)
    bm.free()
    obj.data.update()
    assert all(abs(sum(g.weight for g in v.groups)-1)<1e-5 for v in obj.data.vertices)


def build():
    obj,rig=make_rig()
    obj.name=obj.data.name=NAME
    weather(obj)
    obj.select_set(True)
    bpy.ops.export_scene.fbx(filepath=str(DIR/(NAME+'.fbx')),use_selection=True,
        object_types={'ARMATURE','MESH'},axis_forward='-Y',axis_up='Z',
        apply_unit_scale=True,apply_scale_options='FBX_SCALE_UNITS',add_leaf_bones=False,
        mesh_smooth_type='FACE',bake_anim=False)
    bpy.ops.wm.save_as_mainfile(filepath=str(DIR/'TarnScarred.blend'),compress=True)


def verify():
    import check_motion
    base=load('SK_TarnBeast')
    rest={b.name:(b.matrix_local.copy(),b.parent.name if b.parent else None) for b in base.data.bones}
    check_motion.DIR=DIR
    rig=load(NAME)
    for b in rig.data.bones:
        matrix,parent=rest[b.name]
        assert all((u-v).length<.001 for u,v in zip(matrix.row,b.matrix_local.row))
        assert (b.parent.name if b.parent else None)==parent
    obj,=[o for o in bpy.context.scene.objects if o.type=='MESH']
    assert [m.name for m in obj.data.materials]==['GraveHide','GraveShadow','GraveBone','GraveEyes']
    assert all(abs(sum(g.weight for g in v.groups)-1)<.0001 for v in obj.data.vertices)
    assert len(obj.data.uv_layers)==1 and abs(min(v.co.z for v in obj.data.vertices))<.001
    print('Verified 21 bind transforms and parents, 4 slots, weights, UV and pivot',
          obj.dimensions[:],len(obj.data.loop_triangles),'triangles')
    # Transfer the variant onto each imported clip and check the actual
    # skinned vertices at every sample, including the prone contact pose.
    check_motion.DIR=MOTION
    for clip in ('Idle','Run','Attack','Death'):
        animated=load('AN_TarnBeast_'+clip)
        with bpy.data.libraries.load(str(DIR/'TarnScarred.blend')) as (_,data):
            data.objects=[NAME]
        variant=data.objects[0]
        scene=bpy.context.scene
        scene.collection.objects.link(variant)
        variant.parent=animated
        variant.modifiers[0].object=animated
        start,end=map(round,animated.animation_data.action.frame_range)
        heights=[]
        for frame in range(start,end+1):
            scene.frame_set(frame)
            evaluated=variant.evaluated_get(bpy.context.evaluated_depsgraph_get())
            heights.append(min(v.co.z for v in evaluated.data.vertices))
            if heights[-1]<-.1:
                bottom=min(evaluated.data.vertices,key=lambda v:v.co.z)
                print('Ground penetration',frame,bottom.index,variant.data.vertices[bottom.index].co[:])
        print(clip,len(heights),'samples, deepest point cm',min(heights))
        assert min(heights)>-.1


def preview():
    bpy.ops.wm.open_mainfile(filepath=str(DIR/'TarnScarred.blend'))
    scene=bpy.context.scene
    scene.render.engine='CYCLES'
    scene.cycles.device='CPU'
    scene.cycles.samples=6
    scene.cycles.max_bounces=2
    scene.view_settings.look='AgX - Medium High Contrast'
    scene.render.resolution_x=900
    scene.render.resolution_y=1050
    scene.render.resolution_percentage=100
    scene.world=bpy.data.worlds.new('Dusk')
    scene.world.color=(.067,.078,.083)
    for location,colour,energy,size in [((300,-190,290),(.91,.89,.84),2900000,212),
        ((-80,135,230),(.72,.86,1.),2600000,140),((-120,-80,138),(1.,.56,.31),870000,83)]:
        bpy.ops.object.light_add(type='AREA',location=location)
        light=bpy.context.object
        light.data.color=colour
        light.data.energy=energy
        light.data.size=size
        light.rotation_euler=(Vector((0,0,132))-light.location).to_track_quat('-Z','Y').to_euler()
    bpy.ops.object.camera_add(location=(485,-308,236))
    cam=scene.camera=bpy.context.object
    cam.data.lens=86
    cam.data.clip_end=2000
    cam.rotation_euler=(Vector((0,0,103))-cam.location).to_track_quat('-Z','Y').to_euler()
    scene.render.filepath=str(DIR/'TarnScarred.png')
    bpy.ops.render.render(write_still=True)


if __name__=='__main__':
    build()
    verify()
    if 'preview' in sys.argv:
        preview()
