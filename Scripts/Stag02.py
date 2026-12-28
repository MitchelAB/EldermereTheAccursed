"""Author the Briarhaven stag, its seven clips and a crypt skin for the project Tarn."""
from pathlib import Path
from math import pi, tau, cos, sin, sqrt
from random import Random
import sys
import bpy
from mathutils import Vector as V, Quaternion

D = Path(__file__).resolve().parents[1] / 'Assets' / 'Stag02'
D.mkdir(exist_ok=True)
R = Random(211)
rand = R.uniform
P, links = {}, {}
verts, weights, paints, faces, uv, slots = [], [], [], [], [], []
clips = dict(Idle=96, Run=18, Attack=33, Charge=33, Stomp=33, Hazard=33, Death=45)
sides = [(-1, '_R'), (1, '_L')]


def joint(name, xyz, parent=None):
    P[name], links[name] = V(xyz), parent


joint('root', (0,0,0))
joint('rump', (-44,0,103), 'root')
joint('rib', (-7,0,99), 'rump')
joint('neck', (40,0,112), 'rib')
joint('poll', (76,0,157), 'neck')
joint('tail', (-62,0,112), 'rump')
for s,side in sides:
    joint('ear'+side, (74,s*8,162), 'poll')
    for front in (True, False):
        tag = ('F' if front else 'H') + side
        x,z,a,b,c,d,e = (47,101,31,72,47,39,45) if front else (-46,102,-24,70,-53,39,-49)
        y = s * (14 if front else 15)
        shift = s*(5 if front else -5)
        joint('upper'+tag, (x,y,z), 'rib' if front else 'rump')
        joint('lower'+tag, (a+shift*.45,y,b), 'upper'+tag)
        joint('cannon'+tag, (c+shift,y,d), 'lower'+tag)
        joint('hoof'+tag, (e+shift,y,9), 'cannon'+tag)


def blend(a,b,t=.5):
    return {a: 1-t,b: t}


def mix(a,b,t):
    return tuple(x*(1-t)+y*t for x,y in zip(a,b))


# Linear reflectances. The tips take dry, mineral colours and dark roots.
coal=(.022,.022,.027)
seal=(.043,.035,.034)
umber=(.113,.073,.055)
bay=(.175,.119,.082)
grey=(.126,.123,.122)
ash=(.274,.241,.186)
cream=(.61,.53,.368)
black=(.008,.006,.009)
wine=(.154,.034,.025)
ember=(.95,.118,.027)
gold=(1,.412,.095)


def sweep(rows, bind, paint, n=12, side=1, grit=.025, axis=None, glow=False, steps=1):
    """Elliptical cross-sections, transport width around bends, UV along grain."""
    points=[V((x,side*y,z)) for x,y,z,*_ in rows]
    if not isinstance(bind,list):
        bind=[bind]*len(rows)
    if not isinstance(paint,list):
        paint=[paint]*len(rows)
    groups=[{b:1} if isinstance(b,str) else b for b in bind]
    rings=[]
    for i in range(len(rows)-1):
        a,b=points[i:i+2]
        m=(b-points[max(0,i-1)])*.5
        l=(points[min(i+2,len(rows)-1)]-a)*.5
        for j in range(steps):
            t=j/steps
            p=a.lerp(b,t*t*(3-2*t))+m*t*(1-t)**2-l*t*t*(1-t)
            w={k:groups[i].get(k,0)*(1-t)+groups[i+1].get(k,0)*t for k in groups[i].keys()|groups[i+1].keys()}
            radii=mix((rows[i][3],rows[i][-1]), (rows[i+1][3],rows[i+1][-1]),t)
            rings.append((p,radii,w,mix(paint[i],paint[i+1],t)))
    rings.append((points[-1],(rows[-1][3],rows[-1][-1]),groups[-1],paint[-1]))
    def add(indices, coords):
        faces.append(indices)
        uv.extend(coords)
        slots.append(int(glow))
    start=len(verts)
    ref=V((0,1,0)) if abs((points[-1]-points[0]).normalized().y)<.84 else V((1,0,0))
    length=rand(0,15)
    phase=rand(0,tau)
    for i,(p,(a,b),w,col) in enumerate(rings):
        tangent=V(axis) if axis else (rings[min(i+1,len(rings)-1)][0]-rings[max(i-1,0)][0]).normalized()
        ref=(ref-ref.dot(tangent)*tangent).normalized()
        cross=tangent.cross(ref)
        prev=length
        if i:
            length+=(p-rings[i-1][0]).length/29
        base=len(verts)
        for j in range(n):
            r=tau*j/n
            grain=sin(r*5+phase+i*.36)+.55*cos(r*7-i*.23)
            normal=ref*cos(r)+cross*sin(r)
            v=p+(ref*(cos(r)*a)+cross*(sin(r)*b))*(1+grit*grain)
            verts.append(tuple(v))
            shade=(1+.155*grain+rand(-.095,.095))*(.85+.2*normal.z)
            paints.append(tuple(min(1,k*shade) for k in col))
            weights.append(w)
            if i:
                k=(j+1)%n
                u,v0=j/n,(j+1)/n
                add((base-n+j,base-n+k,base+k,base+j),[(u,prev),(v0,prev),(v0,length),(u,length)])
    for first,order in [(start,reversed(range(n))),(len(verts)-n,range(n))]:
        ids=list(order)
        add([first+j for j in ids],[(.5+.49*cos(tau*j/n),.5+.49*sin(tau*j/n)) for j in ids])


def tuft(a,b,c,r,group,col,s=1,n=6):
    sweep([(*a,r),(*b,r*.71),(*c,.105)],group,col,n,s,.08)


def trunk():
    sweep([(-68,0,106,4,9),(-63,0,102,14,20),(-52,0,101,20,25),(-39,0,99,19,26),
           (-23,0,100,16,23),(-8,0,98,18,25),(10,0,96,22,31),(27,0,97,23,35),
           (40,0,98,21,34),(51,0,98,17,27),(59,0,101,10,18),(62,0,105,4,9)],
          ['rump']*3+[blend('rump','rib',.22),blend('rump','rib',.68)]+['rib']*7,
          [ash,bay,umber,umber,bay,bay,umber,seal,seal,seal,coal,coal],28,axis=(1,0,0),steps=3)
    sweep([(29,0,106,18,26),(41,0,113,23,32),(50,0,123,21,29),(58,0,136,17,22),
           (65,0,148,13,17),(74,0,157,11,13),(80,0,159,8,9)],
          ['rib',blend('rib','neck'), 'neck','neck','neck',blend('neck','poll'),'poll'],
          [seal,seal,coal,seal,seal,grey,grey],26,steps=3)
    sweep([(-60,0,114,5),(-69,0,111,6,7),(-75,0,102,6,4),(-73,0,94,2),(-72,0,91,.2)],
          'tail',[bay,seal,umber,ash,cream],14,steps=2)
    # Russet mantle, long throat hackles, dorsal crest and loose locks.
    for s,side in sides:
        for j in range(57):
            t=rand(0,1)
            a=rand(-.85,1.15)
            x=47+21*t+(22-10*t)*sin(a)
            z=115+34*t-(18-8*t)*sin(a)
            y=(20-8*t)*cos(a)
            h=rand(9,23)*(1.22-t*.45)
            col=R.choice([coal,seal,seal,umber])
            g='neck' if t>.25 else blend('rib','neck',.5+t)
            tuft((x,y-3,z),(x-4,y+2,z-h*.28),(x-rand(4,16),y+rand(1,5),z-h),rand(2.1,5.1),g,[seal,col,mix(col,grey,.42)],s)
        for j in range(15):
            t=j/14
            x,z=60+21*t,95+48*t
            tuft((x,4,z),(x+5,6,z-6),(x+rand(-5,4),rand(4,10),z-rand(14,25)),4.2,
                 'rib' if t<.34 else 'neck',[seal,coal,grey if j%4==1 else seal],s)
        for j in range(14):
            t=j/13
            x=34-65*t
            z=129-9*t
            group='rib' if x>-25 else 'rump'
            tuft((x,4,z-4),(x-4,5,z+2),(x-11,rand(3,7),z+rand(3,9)),3,group,[seal,seal,umber],s)
        # Dark thorn growth stitched through the crest.
        for j in range(6):
            x=49-j*9
            z=139-j*2.8
            g='rib' if j>1 else 'neck'
            h=rand(14,22)-j
            tuft((x,7,z-10),(x-3,9,z+3),(x-h,12,z+h),4.2,g,[wine,coal,ash],s,10)
            sweep([(x+1,10,z-9,1.3),(x,12,z-3,1),(x-3,12,z+3,.5),(x-7,12,z+7,.1)],g,ember,6,s,glow=True)


def legs(s,side,front):
    tag=('F' if front else 'H')+side
    a,b,c,f=[n+tag for n in ('upper','lower','cannon','hoof')]
    root='rib' if front else 'rump'
    h,k,w,p=[P[g] for g in (a,b,c,f)]
    x,y,z=h
    def pt(q,dx,dz,r,d):
        return (q.x+dx,y,q.z+dz,r,d)
    # Shoulder blade, elbow, forearm and knee or haunch, stifle, shin and hock.
    sweep([pt(h,-9 if front else -4,20,5,8),pt(h,-5,12,9,15),pt(h,0,0,10 if front else 12,16 if front else 20),
           pt(h,(-7 if front else 8),-15,9,12 if front else 16),pt(k,0,2,6.3,8.5),
           pt(k,0,-5,5.5,7.3),pt(k.lerp(w,.52),0,0,4.6,5.6),pt(w,0,5,3.2,4.2),pt(w,0,0,4,5),
           pt(w,0,-5,3.1,3.6),pt(p,0,9,2.5,3.1),pt(p,0,3,3.4,4.2),pt(p,1,0,3.4,3.6),pt(p,3,-4,3,3)],
          [root,blend(root,a),a,a,blend(a,b,.4),b,b,b,blend(b,c),c,c,c,blend(c,f),f],
          [seal,umber,umber,bay,umber,seal,grey,coal,seal,seal,coal,seal,coal,black],16,axis=(0,0,-1),steps=2)
    # Split hooves, pale coronet and rear dewclaws.
    for i in (-1,1):
        yy=y+i*2.16
        sweep([(p.x+2,yy,8,1.7,3),(p.x+3,yy,6.5,2.1,5),(p.x+4,yy,5,2.15,5.7),
               (p.x+4.6,yy,1.5,2.16,6.3),(p.x+4.6,yy,0,1.86,5.8)],f,[ash,grey,coal,black,coal],12)
        tuft((p.x-1,yy,13),(p.x-4,yy,10),(p.x-5,yy,7),1.35,f,[seal,black,grey])
    for i in range(9):
        t=rand(0,.83)
        q=h.lerp(k,t)
        tuft((q.x-7,y+s*6,q.z),(q.x-11,y+s*7,q.z-4),(q.x-rand(12,19),y+s*9,q.z-11),3,a,[umber,seal,grey])


def face():
    g='poll'
    sweep([(67,0,157,6,8),(74,0,157,12,13),(81,0,155,13,14),(89,0,153,11,12),
           (95,0,149,8,9),(102,0,144,7,7),(108,0,141,7,6),(111,0,140,5,4)],
           g,[seal,grey,ash,ash,bay,ash,grey,coal],24,steps=3)
    sweep([(78,0,150,8,8),(86,0,144,9,7),(99,0,136,6,3.3),(108,0,134,5,2),(110,0,135,3,1)],
           g,[grey,ash,cream,ash,grey],16,steps=2)
    sweep([(104,0,143,6,4),(109,0,141,7.4,5.5),(113,0,141,6,4),(114,0,141,4,2)],
           g,[seal,coal,black,black],16,steps=2)
    for s,side in sides:
        def draw(rows,col,n=12,glow=False,group=g):
            sweep(rows,group,col,n,s,glow=glow,steps=2)
        ear='ear'+side
        draw([(74,8,162,3),(70,15,164,4,6),(65,23,167,3,5.5),(61,31,172,.2)], [umber,grey,umber,coal],16,False,ear)
        draw([(75,11,163,1),(73,17,165,2,4),(68,23,168,1.5,3),(63,29,171,.1)], [seal,coal,seal,ash],12,False,ear)
        draw([(78,10,153,2),(85,12,154,2.3,4.6),(90,11,155,2.1,3.8),(95,8,153,.4) ],black)
        draw([(80,10,159,3),(85,13,159,2.5),(90,12,158,2),(95,8,155,.25)],[grey,cream,ash,grey])
        draw([(83,13.3,155,.4),(87,13.6,154,2,1.9),(89,13,154,1.8),(92,11.5,154,.25)],gold,12,True)
        draw([(87,12,150,1),(92,10,147,1.6),(98,7,143,.8),(105,6,143,.14)],[seal,coal,seal,grey])
        draw([(106,6,142,.3),(109,7,142,1.1,1.8),(112,5,142,.28)],black)
        draw([(90,8,141,.45),(101,6.6,137,.6),(111,4,136,.32)],black)
        draw([(83,5,168,1.8),(89,4,163,2),(92,3,160,1),(96,0,157,.25)],wine)
        draw([(82,5,169,.94),(89,4,164,1.1),(92,3,161,.81),(97,0,157,.1)],ember,8,True)
        for i in range(8):
            x=rand(74,85)
            tuft((x,9,153),(x-4,12,149),(x-8,rand(12,16),144),2.5,g,[grey,ash,seal],s)


def antlers(s):
    # Scalloped burrs, weathered beam, brow, bez and trez tines and forked crown.
    g='poll'
    def beam(points,main=False):
        last=len(points)-1
        rows=[]
        for i,(x,y,z,r) in enumerate(points):
            d=(i/last)**1.35
            rows.append((x+rand(-4,4)*d,y+rand(-4,4)*d,z+rand(-6,6)*d,r))
        cols=[mix(seal,cream,(i/last)**1.35) for i in range(last+1)]
        if main:
            cols[:4]=[coal,ash,umber,bay]
        sweep(rows,g,cols,16 if main else 10,s,.074,steps=3)
    beam([(79,7,163,5),(78,10,171,6.8),(77,12,174,5.2),(76,19,179,5.6),
          (69,31,184,5),(59,41,190,5.2),(45,52,194,4.6),(34,62,201,4.1),
          (29,70,210,3.5),(31,74,221,2.3),(37,75,235,.18)],True)
    beam([(77,15,177,3.8),(86,18,181,3.4),(99,18,184,2.6),(110,16,192,.18)])
    beam([(69,29,184,3.8),(78,32,191,3.1),(86,34,200,2.1),(90,33,215,.18)])
    beam([(58,42,190,4),(61,49,200,3.5),(68,51,210,2.7),(73,49,224,.15)])
    beam([(44,52,194,3.6),(42,51,205,3.2),(47,49,219,2.2),(54,44,232,.12)])
    beam([(34,62,201,3.8),(25,71,204,3.1),(17,80,211,2),(15,86,223,.15)])
    beam([(31,69,209,3.5),(39,80,212,3),(45,87,220,2.3),(49,95,232,.15)])
    beam([(28,70,211,3.1),(20,66,222,2.3),(19,62,234,.15)])
    if s>0:
        beam([(47,54,195,2.6),(52,62,200,2.1),(57,69,210,.1)])
    for i in range(14):
        a=tau*i/14
        tuft((77+4*cos(a),11+4*sin(a),172),(78+7*cos(a),11+7*sin(a),171),
             (78+8*cos(a),11+8*sin(a),169),1.6,g,[umber,bay,ash],s)
    # Corruption splits the lower beams. Irregular charcoal barbs gather at the base.
    for j in range(6):
        t=j/6
        x,y,z=78-17*t,14+29*t,175+15*t
        tuft((x,y,z),(x-3,y,z+6),(x-rand(5,13),y-3,z+rand(8,14)),2.5,g,[wine,coal,ash],s)
    sweep([(80,9,166,1),(82,13,174,1.2),(81,19,179,1.1),(76,23,183,.72),(73,29,187,.65),
           (64,39,193,.2)],g,[ember,ember,gold,ember,ember,wine],8,s,glow=True,steps=2)


def setup():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version=0
    bpy.context.preferences.filepaths.file_preview_type='NONE'
    scene=bpy.context.scene
    scene.unit_settings.system='METRIC'
    scene.unit_settings.scale_length=.01
    scene.render.fps=30


def pigment(mesh, colours):
    data=mesh.data
    colour=data.color_attributes.new(name='Pigment',type='FLOAT_COLOR',domain='POINT')
    for cell,col in zip(colour.data,colours):
        cell.color=(*col,1)
    data.materials.clear()
    for name in ('Pelt','Cinder'):
        mat=bpy.data.materials.new(name)
        mat.use_nodes=True
        nodes=mat.node_tree.nodes
        paint=nodes.new('ShaderNodeVertexColor')
        paint.layer_name='Pigment'
        shader=nodes.get('Principled BSDF')
        mat.node_tree.links.new(paint.outputs[0],shader.inputs['Base Color'])
        shader.inputs['Roughness'].default_value=.81
        if name=='Cinder':
            mat.node_tree.links.new(paint.outputs[0],shader.inputs['Emission Color'])
            shader.inputs['Emission Strength'].default_value=3
        data.materials.append(mat)


def author():
    setup()
    trunk()
    face()
    for s,side in sides:
        antlers(s)
        legs(s,side,True)
        legs(s,side,False)
    name='SK_Stag02'
    data=bpy.data.meshes.new(name)
    data.from_pydata(verts,[],faces)
    mesh=bpy.data.objects.new(name,data)
    bpy.context.scene.collection.objects.link(mesh)
    texture=data.uv_layers.new()
    for coord,xy in zip(texture.data,uv):
        coord.uv=xy
    pigment(mesh,paints)
    for p,m in zip(data.polygons,slots):
        p.material_index=m
        p.use_smooth=True
    assert not data.validate()
    bpy.ops.object.armature_add(enter_editmode=True)
    rig=bpy.context.object
    rig.name='Armature'
    rig.data.name='Stag02'
    edit=rig.data.edit_bones
    edit.remove(edit[0])
    for name,pt in P.items():
        bone=edit.new(name)
        bone.head=pt
        bone.tail=pt+V((0,0,8))
        if links[name]:
            bone.parent=edit[links[name]]
    bpy.ops.object.mode_set(mode='OBJECT')
    groups={k:mesh.vertex_groups.new(name=k) for k in P}
    for i,w in enumerate(weights):
        for k,f in w.items():
            if f>.0001:
                groups[k].add([i],f,'REPLACE')
    mesh.parent=rig
    mesh.modifiers.new('Skin','ARMATURE').object=rig
    rig.data.display_type='STICK'
    mesh.select_set(True)
    return mesh,rig


def arc(x=0,y=0,z=0):
    return Quaternion((0,0,1),z) @ Quaternion((0,1,0),y) @ Quaternion((1,0,0),x)


def smooth(t,a,b):
    u=max(0,min(1,(t-a)/(b-a)))
    return u*u*(3-2*u)


def pose(name,i):
    world={}
    def put(k,r,pt=None):
        if pt is None:
            parent=links[k]
            loc,q=world[parent]
            pt=loc+q@(P[k]-P[parent])
        world[k]=(pt,r)

    def pulse(a,b,c):
        return smooth(i,a,b)-smooth(i,b,c)
    rest=name=='Idle'
    run=name=='Run'
    death=name=='Death'
    swing=name=='Attack'
    charge=name=='Charge'
    stomp=name=='Stomp'
    hazard=name=='Hazard'
    strike=swing or charge or stomp or hazard
    wind=pulse(0,7,12)*strike
    hit=pulse(6,12,23)*strike
    drag=pulse(12,16,30)*strike
    rush=pulse(0,4,15)*charge
    rear=wind*stomp
    collapse=smooth(i,6,25)*death
    recoil=pulse(0,5,12)*death
    slump=smooth(i,11,30)*death
    bounce=pulse(23,27,35)*death
    phase=tau*i/clips[name]
    breath=sin(phase)*rest
    gait=sin(phase*2)*run
    twist=(-.43*wind+.39*hit+.26*drag)*swing
    put('root',arc(),P['root'])
    drift=V((10*hit-7*wind+5*collapse,2*breath+8*collapse,1.1*breath-5*run+3*gait-6*wind-5*hit-6*rush))
    put('rump',arc(.57*collapse,.06*wind-.05*hit,.023*breath+twist*.06),P['rump']+drift)
    put('rib',arc(.53*collapse,.032*gait-.032*breath-.345*rear+.12*hit-.08*recoil+.06*bounce,twist*.23))
    bow=.052*breath+.076*gait-.23*wind+.91*hit+.35*drag+.68*rush+.94*slump-.24*recoil
    if hazard:
        bow=.39*wind-.54*hit-.21*drag
    put('neck',arc(.39*slump,bow,twist+.08*breath-.54*slump))
    put('poll',arc(.065*breath+twist*.31+.28*slump,bow*.64+hit*.27+slump*.14-.095*bounce,
                   twist*1.45+.19*breath-.86*slump))
    put('tail',world['rump'][1]@arc(.17*breath,.14*gait+.29*wind,.34*breath))
    for s,side in sides:
        put('ear'+side,world['poll'][1]@arc(s*.27*rest*pulse(58+s*5,61+s*5,67+s*5),0,s*(wind*.46+.18*breath)))
        for front in (True,False):
            tag=('F' if front else 'H')+side
            a,b,c,f=[g+tag for g in ('upper','lower','cannon','hoof')]
            if death:
                fold=smooth(i,4+s+(0 if front else 4),23+s)*death
                sign=1 if front else -1
                put(a,arc(s*.41*fold,sign*.56*fold))
                put(b,arc(s*.51*fold,-sign*.59*fold))
                put(c,arc(.44*fold,(1.54 if front else -1.58)*fold))
                put(f,arc(.54*fold,(1.14 if front else -1.03)*fold))
                continue
            # Diagonal trot with a constant-speed stance. Solve a two-link chain above the pastern.
            target=P[f].copy()
            step=(i/18+(.5 if (s>0)==front else 0))%1
            stance=.38
            v=max(0,(step-stance)/(1-stance))
            target.x+=run*159*(stance*.5-step+smooth(v,0,1))
            target.z+=run*19*sin(pi*v)**2
            target.x+=front*rear*12 + rush*22*sin(tau*i/11+s*.6+front*pi)
            target.z+=front*rear*(50+6*s)+rush*19*(.5+.5*cos(tau*i/11+s*.6+front*pi))
            parent=links[a]
            base,q=world[parent]
            hip=base+q@(P[a]-P[parent])
            # Share the reach with the cannon to avoid locking the carpus.
            rot=arc(y=-(target.x-P[f].x-drift.x)*.010+.46*rear*front)
            heel=target+rot@(P[c]-P[f])
            line=heel-hip
            d=line.length
            l=(P[b]-P[a]).length
            m=(P[c]-P[b]).length
            assert abs(l-m)<d<l+m,(name,i,tag,d,l+m)
            axis=line.normalized()
            pole=V((-1 if front else 1,s*.08,0))
            pole=(pole-axis*axis.dot(pole)).normalized()
            u=(d*d+l*l-m*m)/(2*d)
            knee=hip+axis*u+pole*sqrt(l*l-u*u)
            put(a,(P[b]-P[a]).rotation_difference(knee-hip))
            put(b,(P[c]-P[b]).rotation_difference(heel-knee))
            put(c,rot)
            put(f,arc(y=front*rear*.82+run*.43*sin(pi*v)**2))
            assert (world[f][0]-target).length<.001
    return world


def floor(mesh):
    data=mesh.evaluated_get(bpy.context.evaluated_depsgraph_get()).data
    return min(v.co.z for v in data.vertices)


def animate(mesh,rig,name,n):
    scene=bpy.context.scene
    scene.frame_start=1
    scene.frame_end=n+1
    action=bpy.data.actions.new('AN_Stag02_'+name)
    action.use_fake_user=True
    rig.animation_data_create().action=action
    for i in range(n+1):
        scene.frame_set(i+1)
        world=pose(name,i)
        for k,(loc,r) in world.items():
            b=rig.pose.bones[k]
            inv=b.bone.matrix_local.to_quaternion().inverted()
            local=world[links[k]][1].inverted()@r if links[k] else r
            q=inv@local@inv.inverted()
            if q.w<0:
                q.negate()
            b.rotation_quaternion=q
            b.keyframe_insert('rotation_quaternion',frame=i+1,group=k)
        rump=rig.pose.bones['rump']
        inv=rump.bone.matrix_local.to_quaternion().inverted()
        rump.location=inv@(world['rump'][0]-P['rump'])
        bpy.context.view_layer.update()
        for k,b in rig.pose.bones.items():
            assert (b.head-world[k][0]).length<.002,(name,i,k)
        if name=='Death':
            rump.location+=inv@V((0,0,-floor(mesh)))
        rump.keyframe_insert('location',frame=i+1,group='rump')
    scene.frame_set(1)
    return action


def export(name,animation):
    bpy.ops.export_scene.fbx(filepath=str(D/(name+'.fbx')),use_selection=True,
        object_types={'ARMATURE','MESH'},axis_forward='-Y',axis_up='Z',
        apply_unit_scale=True,apply_scale_options='FBX_SCALE_UNITS',add_leaf_bones=False,
        mesh_smooth_type='FACE',bake_anim=animation,bake_anim_use_all_actions=False,
        bake_anim_use_nla_strips=False,bake_anim_simplify_factor=0.,colors_type='SRGB')


def ordinary():
    # Reuse the source rig and bind exactly. Change the crypt material and vertex paint only.
    sys.dont_write_bytecode=True
    sys.path.insert(0,str(D.parent/'TarnBeastMotion'))
    from generate_motion import make_rig
    mesh,rig=make_rig()
    mesh.name=mesh.data.name='SK_Tarn02'
    mesh.select_set(True)
    data=mesh.data
    cols=[None]*len(data.vertices)
    mats=[]
    for p in data.polygons:
        kind=data.materials[p.material_index].name
        mats.append(int(kind=='GraveEyes'))
        for i in p.vertices:
            if cols[i] is not None:
                continue
            x,y,z=data.vertices[i].co
            d=sin(x*.14+z*.22)+.58*sin(y*.42+z*.26)
            if kind=='GraveBone':
                col=mix(umber,cream,.38+.29*d)
            elif kind=='GraveEyes':
                col=ember
            elif kind=='GraveShadow':
                col=mix(black,seal,.54+.27*d)
            else:
                band=cos(.51*z-.17*x+.11*abs(y))
                col=mix((.039,.037,.042),(.19,.128,.099),.35+.19*d+.15*band)
                if abs(y)>29 and z>109:
                    col=mix(col,ash,.26+.15*d)
                if abs(y)<17 and x>38 and z>139:
                    col=mix(col,ash,.7)
            cols[i]=tuple(max(.004,c*rand(.75,1.15)) for c in col)
    pigment(mesh,cols)
    for p,idx in zip(data.polygons,mats):
        p.material_index=idx
    export(mesh.name,False)
    bpy.ops.wm.save_as_mainfile(filepath=str(D/'Tarn02.blend'),compress=True)
    return mesh,rig


def preview(mesh,rig,views,filename):
    scene=bpy.context.scene
    scene.render.engine='CYCLES'
    scene.cycles.device='CPU'
    scene.cycles.samples=4
    scene.cycles.max_bounces=2
    scene.world=bpy.data.worlds.new('Slate')
    scene.world.color=(.28,.31,.38)
    scene.render.resolution_x=480*len(views)
    scene.render.resolution_y=480
    scene.render.resolution_percentage=100
    bpy.ops.object.light_add(type='SUN',rotation=(.68,.5,.55))
    bpy.context.object.data.energy=4.5
    bpy.ops.object.light_add(type='SUN',rotation=(-.85,-.82,.55))
    bpy.context.object.data.energy=3
    bpy.context.object.data.color=(1,.62,.35)
    bpy.ops.mesh.primitive_plane_add(size=5000)
    bpy.ops.object.camera_add(location=(0,-1700,744))
    scene.camera=cam=bpy.context.object
    cam.rotation_euler=(V((0,0,110))-cam.location).to_track_quat('-Z','Y').to_euler()
    cam.data.type='ORTHO'
    cam.data.ortho_scale=326*len(views)
    cam.data.clip_end=4000
    for i,(name,t,yaw) in enumerate(views):
        if name:
            rig.animation_data.action=bpy.data.actions['AN_Stag02_'+name]
            scene.frame_set(t+1)
        data=bpy.data.meshes.new_from_object(mesh.evaluated_get(bpy.context.evaluated_depsgraph_get()))
        obj=bpy.data.objects.new('Sample',data)
        scene.collection.objects.link(obj)
        obj.location.x=(i-.5*(len(views)-1))*326-25
        obj.rotation_euler.z=yaw
    mesh.hide_render=True
    scene.render.filepath=str(D/filename)
    bpy.ops.render.render(write_still=True)
    for obj in list(scene.objects):
        if obj!=mesh and obj!=rig:
            bpy.data.objects.remove(obj,do_unlink=True)


def render_proofs():
    # Render only the saved authoring files. Keep all preview objects out of the FBXs.
    for stem,name in [('Stag02','SK_Stag02'),('Tarn02','SK_Tarn02')]:
        bpy.ops.wm.open_mainfile(filepath=str(D/(stem+'.blend')))
        mesh=bpy.data.objects[name]
        rig=mesh.parent
        if stem=='Stag02':
            preview(mesh,rig,[('Idle',0,0),('Idle',0,-1.2),('Idle',0,-2.45)],'Crown.png')
            preview(mesh,rig,[('Attack',12,-.55),('Stomp',7,0),('Death',45,0)],'Strikes.png')
            preview(mesh,rig,[('Run',3,-.4),('Charge',9,-.7),('Hazard',12,-.6)],'Stride.png')
        else:
            preview(mesh,rig,[(None,0,-.55),(None,0,-1.6)],'Crypt.png')


def build():
    mesh,rig=author()
    print('Stag bind',mesh.dimensions[:],len(mesh.data.loop_triangles))
    export(mesh.name,False)
    for name,n in clips.items():
        action=animate(mesh,rig,name,n)
        export(action.name,True)
    rig.animation_data.action=bpy.data.actions['AN_Stag02_Idle']
    bpy.context.scene.frame_end=97
    bpy.context.scene.frame_set(1)
    bpy.ops.wm.save_as_mainfile(filepath=str(D/'Stag02.blend'),compress=True)
    ordinary()


if __name__=='__main__':
    if 'proofs-only' not in sys.argv:
        build()
    if 'preview' in sys.argv or 'proofs-only' in sys.argv:
        render_proofs()
