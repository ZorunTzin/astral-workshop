"""Frozen Approach (173). Run after any asset/item overlays, with DATA and OUT separate.
    python -B council_map.py DATA OUT --walk council_walk.inc
Requires hdkit, NumPy, SciPy and Pillow >=11.2 for BC3. WORKSHOP_HDKIT and
WORKSHOP_PIL can be set to their respective package parent paths.
An existing OUT supplies merged shared descriptors and strings. All walls, route
checks and the runtime walk grid come from the same closed tile-centre loops.
"""
import argparse
from collections import Counter
import json
import math
import os
from pathlib import Path
import struct
import sys
import numpy as np
from scipy import ndimage as nd

HERE = Path(__file__).resolve().parent
KIT = Path(os.environ.get("WORKSHOP_HDKIT", str(HERE.parents[2]/"build/ultralisk/tools/d2rAI-toolkit")))
sys.path.insert(0,str(KIT))
from hdkit.formats import d2r_mesh as mesh, model_lod_desc as lod, d2r_texture as tx

def write(path, data):
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(data)

def dump(path, obj):
    write(path,json.dumps(obj,ensure_ascii=False,separators=(',',':')).encode())

def merged(root,out,path):
    return ((out/path) if (out/path).exists() else (root/path)).read_bytes()

def tables(root,out):
    for base in ["global/excel","global/excel/base"]:
        for table,key,records in [
          ('levels','Id',[
            ('173','172',dict(Name='The Frozen Approach',Layer=71,OffsetX=3250,
                              LevelName='WsApproach',LevelWarp='WsApproach',LevelEntry='WsApproach')),
            ('174','174',dict(Layer=72,OffsetX=3600)),
            ('175','174',dict(Layer=73,OffsetX=3675))]),
          ('lvlprest','Def',[
            ('1112','1111',dict(Name='The Frozen Approach',LevelId=173,File1='Workshop/council.ds1')),
            ('1114','1113',dict(LevelId=175))]),
          ('objects','*ID',[
            ('594','592',{'Name':'WsCouncil','*Description':'Frozen gate to the Council'}),
            ('595','593',{'Name':'WsApproach','*Description':'Council gate to the Approach'})])]:
            path=Path(base)/(table+'.txt')
            raw=merged(root,out,path)
            lines=raw.splitlines(keepends=True)
            keys=lines[0].decode('utf-8-sig').rstrip('\r\n').split('\t')
            def lookup(k):
                return [i for i,l in enumerate(lines) if l.split(b'\t')[keys.index(key):keys.index(key)+1]==[k.encode()]]
            for target,src,values in records:
                i,=lookup(src)
                parts=lines[i].decode('utf-8').rstrip('\r\n').split('\t')
                parts[keys.index(key)]=target
                for field,value in values.items():
                    parts[keys.index(field)]=str(value)
                row='\t'.join(parts).encode()+b'\r\n'
                if lookup(target):
                    i,=lookup(target)
                    old=lines[i].decode('utf-8').rstrip('\r\n').split('\t')
                    assert old[keys.index('Name')] in ('Workshop Sanctum Reserve',values.get('Name')),(target,old[:3])
                    lines[i]=row
                else:
                    assert int(lines[-1].split(b'\t')[keys.index(key)])+1==int(target)
                    if not lines[-1].endswith(b'\n'):
                        lines[-1]+=b'\r\n'
                    lines.append(row)
            write(out/path,b''.join(lines))
    path='local/lng/strings/item-names.json'
    values=json.loads(merged(root,out,path))
    for k,i,en,de in [('WsApproach',62085,'The Frozen Approach','Der gefrorene Pass'),
                      ('WsCouncil',62086,'The Frozen Council','Der gefrorene Rat')]:
        assert not any(a['id']==i and a['Key']!=k for a in values)
        record={lang:de if lang=='deDE' else en for lang in values[0]}
        record.update(id=i,Key=k)
        values=[a for a in values if a['Key']!=k]+[record]
    dump(out/path,values)

def mirrored(top):
    return top+[(x,60-y) for x,y in reversed(top)]

def layout():
    # Village, two separate paths around a ruined cloister, then a short final court.
    route=mirrored([(148,21),(154,21),(154,18),(162,18),(162,16),(176,16),(176,19),
                    (182,19),(182,11),(186,11),(186,7),(197,7),(197,9),(205,9),
                    (205,6),(221,6),(221,9),(232,9),(232,7),(240,7),(240,10),
                    (244,10),(244,20),(254,20),(254,22),(268,22)])
    cloister=mirrored([(196,25),(200,25),(200,22),(214,22),(214,24),(224,24),
                       (224,22),(229,22),(229,25),(232,25)])
    arena=mirrored([(271,27),(273,27),(273,25),(275,25),(275,23),
                    (281,23),(281,25),(283,25),(283,27),(285,27)])
    field=np.zeros((61,305),np.uint32)
    segments=[]
    degrees=Counter()
    for loop in [route,cloister,arena]:
        for (x,y),(a,b) in zip(loop,loop[1:]+loop[:1]):
            assert (x==a)!=(y==b)
            for i in range(min(x,a),max(x,a)):
                field[y,i:i+2]|=1
                segments.append((i*10+10,y*10+5,0))
                degrees[i,y]+=1
                degrees[i+1,y]+=1
            for j in range(min(y,b),max(y,b)):
                field[j:j+2,x]|=2
                segments.append((x*10+5,j*10+10,1))
                degrees[x,j]+=1
                degrees[x,j+1]+=1
    assert np.count_nonzero(field)==len(segments)==len(degrees)
    assert set(degrees.values())=={2}
    labels,n=nd.label(field==0)
    assert n==4
    assert len({labels[0,0],labels[30,151],labels[30,215],labels[30,278]})==4
    free=np.isin(labels,[labels[30,151],labels[30,278]])
    return field,free,segments

def geography(root,out,walk):
    field,free,segments=layout()
    src=(root/'global/tiles/workshop/astral-arena.ds1').read_bytes()
    w,o,f=[np.frombuffer(src,'<u4',1089,32+i*4356) for i in range(3)]
    lookup=dict(zip(o,w))
    walls=np.choose(field.astype(int),[0,lookup[1],lookup[2],lookup[3]])
    ds1=struct.pack('<8I',18,304,60,2,0,0,1,1)
    ds1+=b''.join(a.astype('<u4').tobytes() for a in [walls,field,(free|(field>0))*f[500],field*0])+bytes(8)
    write(out/'global/tiles/workshop/council.ds1',ds1)
    bits=['0x%xULL,'%sum(1<<int(i) for i in np.flatnonzero(free[:,x])) for x in range(148,301)]
    write(walk,('\n'.join(bits)+'\n').encode())
    return free,segments

def verify(root,out,walk):
    # The portal, native preset and runtime coordinates must refer to the same level.
    import csv
    for folder in ('global/excel','global/excel/base'):
        def row(table,key,want):
            lines=merged(root,out,Path(folder)/(table+'.txt')).decode('utf-8-sig',errors='replace').splitlines()
            result,=[r for r in csv.DictReader(lines,delimiter='\t') if r[key]==str(want)]
            return result
        lvl=row('levels','Id',173)
        assert lvl['Portal']=='1' and lvl['Act']=='4' and lvl['NumMon']=='0'
        assert (lvl['OffsetX'],lvl['OffsetY'],lvl['SizeX'],lvl['SizeY'])==('3250','2000','304','60')
        assert all(lvl['MonLvlEx'+s]=='120' for s in ('','(N)','(H)'))
        assert lvl['LevelName']==lvl['LevelWarp']==lvl['LevelEntry']=='WsApproach'
        assert row('lvlprest','LevelId',173)['File1']=='Workshop/council.ds1'
        assert row('objects','*ID',594)['Name']=='WsCouncil'
        assert row('objects','*ID',595)['Name']=='WsApproach'
    labels=json.loads(merged(root,out,'local/lng/strings/item-names.json'))
    for i,k in ((62085,'WsApproach'),(62086,'WsCouncil')):
        entry,=[r for r in labels if r.get('id')==i or r.get('Key')==k]
        assert entry['Key']==k and entry['id']==i and entry['deDE'] and entry['enUS']
    # Re-read native bytes independently, including 1-subtile clearance for landing/spawn points.
    raw=(out/'global/tiles/workshop/council.ds1').read_bytes()
    assert struct.unpack_from('<8I',raw)==(18,304,60,2,0,0,1,1)
    w,o,f,shadow=np.frombuffer(raw,'<u4',4*18605,32).reshape(4,61,305)
    assert not shadow.any() and np.array_equal(w!=0,o!=0)
    assert len(raw)==32+18605*16+8
    free=(w==0)&(f!=0)
    mask=[int(line.split('U')[0],16) for line in walk.read_text().splitlines()]
    assert len(mask)==153
    restored=np.zeros_like(free)
    for x,val in enumerate(mask,148):
        for y in range(61):
            restored[y,x]=bool(val&(1<<y))
    assert np.array_equal(free,restored)
    labels,n=nd.label(free)
    assert n==2
    for px,py in [(757,152),(1327,152),(1322,152),(1362,152),(1367,152),(1392,152),
                  (1380,140),(1409,147),(1387,169)]:
        for i in range(px-1,px+2):
            for j in range(py-1,py+2):
                assert labels[j//5,i//5] and labels[j//5,i//5]==labels[30,278 if px>=1350 else 151]
    for x0,x1,y0,y1 in [(150,187,22,38),(187,195,12,48),(233,242,12,48),
                        (196,232,12,21),(196,232,39,48),(243,267,23,37)]:
        assert free[y0:y1+1,x0:x1+1].all()
    # Both branches lead to the end gate when the opposite branch is closed.
    for a,b in [(0,30),(30,61)]:
        available=free.copy()
        available[a:b,212]=False
        groups,_=nd.label(available)
        assert groups[30,151]==groups[30,265]!=groups[30,278]
    scene=json.loads((out/'hd/env/preset/workshop/council.json').read_bytes())
    assert scene['biomeFilename'].endswith('expansion_ruins_snow.json')
    edges=set()
    for y,x in zip(*np.nonzero(w)):
        if o[y,x]&o[y,x+1]&1: edges.add((10*x+10,10*y+5,False))
        if o[y,x]&o[y+1,x]&2: edges.add((10*x+5,10*y+10,True))
    entities=scene['entities']
    assert len({e['id'] for e in entities})==len(entities)
    placed=[]
    cover=np.zeros_like(free)
    binary=(out/'hd/model_lod_desc.bin').read_bytes()
    for e in entities:
        tr,model=e['components']
        x,z=tr['position']['x'],tr['position']['z']
        if model['floorModel']:
            r=80 if model['filename'].endswith('council_sigil.model') else 20
            cover[(z-r)//10:(z+r)//10,(x-r)//10:(x+r)//10]=True
        elif model['filename'].endswith('council_wall.model'):
            placed.append((tr['position']['x'],tr['position']['z'],tr['orientation']['y']!=0))
        elif not model['filename'].endswith('council_bones.model'):
            # Fallen bones lie flat. All other scenery must stay entirely off the free grid.
            lo,hi=lod.records(binary,model['filename'])['bounds']
            assert not free[int((z+lo[2])//10):int((z+hi[2])//10)+1,
                            int((x+lo[0])//10):int((x+hi[0])//10)+1].any(), (x,z,model['filename'])
    assert cover[free].all()
    assert set(placed)==edges and len(placed)==len(edges)
    print(f'PASS Frozen Approach: {free[:,:270].sum()} approach + {free[:,270:].sum()} arena, {len(edges)} wall segments, {len(entities)} HD entities, two routes, two isolated components')

def shades(out,scene,cache):
    """Generate periodic weathered surfaces. Normal XY uses DXT5nm alpha/green."""
    rng=np.random.default_rng(173)
    def noise(n,sigma):
        v=nd.gaussian_filter(rng.normal(size=(n,n)),sigma,mode='wrap')
        return v/v.std()
    def maps(key,rgb,height,rough,metal):
        dy,dx=[.5*(np.roll(height,-1,i)-np.roll(height,1,i)) for i in [0,1]]
        norm=np.sqrt(1+dx**2+dy**2)
        rgb=rgb*np.clip(1+.25*(dx-dy),.68,1.3)[...,None]
        h,w=height.shape
        full=np.full_like(height,255)
        data=[('alb','AlbedoTexture',np.dstack([rgb,full])),
              ('nrm','NormalTexture',np.stack([full,128+127*dy/norm,full*0,128-127*dx/norm],axis=-1)),
              ('orm','ORMTexture',np.stack([235+height*4,rough,metal,full],axis=-1))]
        result={}
        for suffix,usage,pixels in data:
            dst=f'hd/env/model/workshop/council_{key}_{suffix}.texture'
            game='data/'+dst
            tx.write_bc3(out/dst,np.clip(pixels,0,255).astype(np.uint8),7,linear=suffix!='alb')
            fmt,w0,h0,levels=tx.read_texture(out/dst)
            assert (w,h,7)==(w0,h0,len(levels))
            entry=next(t.copy() for t in cache if 'solid_cannon_'+suffix in t['filename'])
            assert entry['format']==fmt
            assert all(len(b)==max(16,(h>>i)*(w>>i)) for i,b in enumerate(levels)),dst
            entry.update(filename=game,width=w,height=h,levels=len(levels))
            cache[:]=[t for t in cache if t['filename']!=game]
            cache.append(entry)
            scene['dependencies']['textures'].append({'path':game})
            result[usage]=game
        return result

    # Wall and prop atlas. Insets keep mips away from adjacent materials.
    n=512
    y,x=np.mgrid[:n,:n]
    colors=np.array([[68,76,100],[89,97,125],[45,49,66],[205,225,247],
                     [55,53,64],[89,73,71],[44,56,89],[157,126,76],
                     [65,175,241],[137,227,255],[229,248,255],[105,153,196],
                     [169,161,143],[121,196,86],[194,72,48],[76,37,77]])
    material=(x//128)+4*(y//128)
    patina=noise(n,9)*.055+noise(n,2)*.08+noise(n,.5)*.064
    joints=np.minimum.reduce([x%128,y%128,127-x%128,127-y%128])
    weathered=1+patina-.13*np.exp(-np.maximum(0,joints-5)*.09)
    quilt=colors[material]*weathered[...,None]
    catalogue={'atlas':maps('atlas',quilt,patina*.66,180-112*(material==7)-42*(material==11),
                             (material==7)*205+(material==2)*130)}
    def line(distance,half):
        return np.clip(half+.55-np.abs(distance),0,1)
    for key in ['snow','plague','web','sigil']:
        n=1024 if key=='sigil' else 512
        y,x=np.mgrid[:n,:n]
        grain=noise(n,.55)
        ridges=noise(n,3)
        marble=noise(n,17)
        p=x+ridgeripple(ridges,marble)
        q=y+noise(n,2)*.43+noise(n,19)*1.21
        # Fitted slabs with half-brick offsets, chipped mortar and thin windblown ice.
        s=64
        ex=np.abs((p+s+np.floor(q/s)*s)%(s*2)-s)
        ey=np.abs((q+s*.5)%s-s*.5)
        edge=np.minimum(ex,ey)
        seam=np.exp(-(edge/2.5)**2)
        snow=np.clip(.43+.38*noise(n,35)+.12*marble+.046*ridges+.039*grain,0,1)
        if key=='sigil':
            snow*=.32
        slab=([94,114,144]+np.stack([marble*6,marble*7,marble*9],axis=-1))*(1-.45*seam[...,None])
        rgb=slab*(1-snow[...,None])+snow[...,None]*np.array([198,220,239])
        rgb*=np.clip(1+grain*.052+ridges*.033,.65,1.25)[...,None]
        height=.31*ridges+.105*grain+1.93*snow-seam*(1-snow)*1.85
        rough=122+snow*106+marble*5
        if key=='plague':
            # Sulphur-stained grout around the former village's graves.
            stain=np.clip((noise(n,31)-.27)*.73-.11*ridges,0,1)*(1-snow*.7)
            rgb=rgb*(1-.66*stain[...,None])+stain[...,None]*([41,89,13]+seam[...,None]*[47,85,11])
        elif key=='web':
            # Fragmentary silk webs frozen into the Nerubian pass.
            for cx,cy,radius in [(175,138,118),(328,346,146),(86,415,56)]:
                dist=np.hypot(p-cx,q-cy)
                az=np.arctan2(q-cy,p-cx)
                rings=(dist*(1+.043*np.cos(11*az))+10)%20-10
                silk=np.maximum(line(rings,.65),line(dist*np.sin(az*11*.5)*.18,.87))
                silk*=np.clip((radius-dist)/20,0,1)*np.clip(.65+.2*marble+.19*ridges,0,1)
                height+=silk*.51
                rgb=rgb*(1-.6*silk[...,None])+silk[...,None]*[121,134,148]
        elif key=='sigil':
            # Worn blue ceremonial engravings, three spokes and a central compass.
            dx,dy=x-n/2,y-n/2
            radius=np.hypot(dx,dy)
            angle=np.arctan2(dy,dx)
            rim=sum(line(radius-r,w) for r,w in [(64,2),(75,1),(225,2),(233,1),(305,2),(334,1),(349,2)])
            ray=lambda ticks:radius*np.sin(angle*ticks/2)/(ticks/2)
            glyphs=line(ray(48),1.2)*line(radius-320,10)
            glyphs+=line((np.abs(ray(24))-7)+.42*(radius-320),1.1)*line(radius-320,9)
            spokes=line(ray(12),1.3)*line(radius-153,77)
            spokes+=line(np.abs(ray(6))-15+np.abs(radius-175)*.23,1)*line(radius-175,63)
            marks=np.clip(rim+glyphs+spokes,0,1)
            rgb=rgb*(1-.74*marks[...,None])+marks[...,None]*[53,138,194]
            height-=marks*.9
        catalogue[key]=maps(key,rgb,height,rough,np.zeros_like(height))
    return catalogue

def ridgeripple(ridges,marble):
    return ridges*.46+marble*1.35

# Positive Y is up. Primitives share one material atlas per model.
STONE,PALE,IRON,SNOW,WOOD,BEAM,ROOF,GOLD,BLUE,ICE,WHITE,SLATE,BONE,BLIGHT,EMBER,BANNER=range(16)
class Model:
    def __init__(self):
        self.pos=[];self.normal=[];self.uv=[];self.tri=[]

    def face(self,points,key):
        n=np.cross(np.subtract(points[1],points[0]),np.subtract(points[2],points[0]))
        assert np.linalg.norm(n)>1e-8
        n=n/np.linalg.norm(n)
        first=len(self.pos)
        self.pos.extend(points)
        self.normal.extend([n]*len(points))
        corners=[(0,0),(1,0),(.5,1)] if len(points)==3 else [(0,0),(1,0),(1,1),(0,1)]
        if key is not None:
            corners=[((key%4+.075+.85*x)/4,(key//4+.075+.85*z)/4) for x,z in corners]
        self.uv.extend(corners)
        for k in range(2,len(points)):
            self.tri.append((first,first+k-1,first+k))

    def block(self,x,y,z,w,h,d,key,taper=1):
        def row(level,s):
            return [(x+dx*w*s,level,z+dz*d*s) for dx,dz in [(-1,-1),(-1,1),(1,1),(1,-1)]]
        a,b=row(y,1),row(y+h,taper)
        self.face(b,key)
        for i in range(4):
            self.face([a[i-1],a[i],b[i],b[i-1]],key)

    def peak(self,x,y,z,r,h,key,lean=0):
        pts=[(x+r*math.cos(-i*math.pi/3),y,z+r*math.sin(-i*math.pi/3)) for i in range(6)]
        for i in range(6):
            self.face([pts[i-1],pts[i],(x+lean,y+h,z)],key[i%len(key)] if isinstance(key,tuple) else key)

    def rod(self,a,b,width,key):
        # Four-sided beam oriented between two arbitrary joints.
        direction=np.subtract(b,a)
        direction=direction/np.linalg.norm(direction)
        cross=np.cross(direction,(0,1,0) if abs(direction[1])<.9 else (0,0,1))
        cross=width*cross/np.linalg.norm(cross)
        other=np.cross(direction,cross)
        sides=[cross+other,other-cross,-cross-other,cross-other]
        for i in range(4):
            self.face([a+sides[i-1],a+sides[i],b+sides[i],b+sides[i-1]],key)

def wall():
    m=Model()
    m.block(0,-.8,0,5,1.5,1.52,IRON,.94)
    for layer in range(3):
        for i in range(3):
            m.block(3.333*(i-1),.7+layer*1.02,0,1.64,.98,1.34,PALE if i==layer else STONE,.976)
    m.block(0,3.76,0,5,.42,1.55,IRON)
    for x in [-3.34,0,3.34]:
        m.block(x,4.18,0,1.64,.25,1.49,SNOW,.96)
    for x in [-4,4]:
        m.block(x,.1,0,.8,4.7,1.8,IRON,.77)
        m.block(x,4.8,0,.82,.22,1.58,SNOW)
    return m

def brazier():
    m=Model()
    m.block(0,0,0,1.6,4.9,1.6,STONE,.78)
    for y,key in [(1.2,IRON),(4.5,IRON),(4.9,GOLD)]:
        m.block(0,y,0,1.53,.32,1.53,key)
    m.block(0,5.25,0,.8,2.1,.8,IRON,1.72)
    m.block(0,7.35,0,1.42,.22,1.42,GOLD)
    m.peak(0,7.57,0,1.34,3.86,(BLUE,ICE,WHITE,ICE),.38)
    for x in (-1,1):
        m.peak(x*.87,7.54,.6,.54,1.65,(ICE,BLUE),-.43*x)
    return m

def tower():
    m=Model()
    m.block(0,-.7,0,3.57,2.4,3.57,IRON,.85)
    for i in range(6):
        m.block(0,1.7+i*1.73,0,3.12-.13*i,1.67,3.12-.13*i,PALE if i%2 else STONE,.94)
    for x in [-2.7,2.7]:
        for z in [-2.7,2.7]:
            m.block(x,1.7,z,.43,11,.43,IRON)
            m.peak(x,12.7,z,.55,2.61,(SLATE,ICE))
    for z in [-1,1]:
        m.block(0,4.6,z*2.99,1.54,5.8,.21,IRON,.91)
        m.block(0,5.1,z*3.23,1.22,5.48,.06,BANNER,.93)
        for sign in (-1,1):
            m.rod((sign*.72,9.3,z*3.34),(0,6.32,z*3.34),.091,ICE)
            m.rod((sign*.79,7.9,z*3.34),(0,9.2,z*3.34),.091,SLATE)
    m.block(0,12,0,3.45,.52,3.45,IRON)
    m.block(0,12.52,0,3.4,.33,3.4,SNOW)
    m.peak(0,12.85,0,2.48,6.85,(BLUE,ICE,SLATE))
    return m

def tomb():
    m=Model()
    m.block(0,.15,0,1.97,.45,1.17,IRON)
    m.block(0,.6,0,1.54,.56,.84,STONE,.86)
    m.block(0,1.16,0,1.18,2.77,.57,PALE,.9)
    m.block(0,3.93,0,1.06,1.06,.54,STONE,.39)
    m.block(0,4.99,0,.47,.22,.33,SNOW)
    for sign in (-1,1):
        m.block(0,1.64,.58*sign,.14,2,.09,IRON)
        m.block(0,2.92,.58*sign,.59,.22,.09,IRON)
    return m

def carcass():
    m=Model()
    m.block(0,.19,-2.62,.75,.73,.75,BONE,.8)
    m.block(0,.23,0,.19,.37,2.07,BONE)
    for i in range(6):
        w=.96-i*.084
        for sign in (-1,1):
            m.rod((0,.54,-1.62+i*.43),(w*sign,.47,-1.74+i*.43),.091,BONE)
    for x in (-1,1):
        m.rod((x*.18,.41,1.8),(x*.87,.3,3.53),.14,BONE)
        m.rod((x*.87,.3,3.53),(x*1.1,.3,4.63),.11,BONE)
        m.rod((x*1.01,.41,-1.56),(x*1.36,.3,.2),.12,BONE)
    return m

def ruin():
    # A sagging timber house on the village's unwalkable verge.
    m=Model()
    m.block(0,-.8,0,12,2.36,8,STONE,.96)
    m.block(0,1.56,0,10.72,7.58,7.68,WOOD)
    for sign in (-1,1):
        for x in [-10.65,-4.55,4.55,10.65]:
            m.block(x,1.56,sign*7.7,.43,7.6,.41,BEAM)
        for x in [-7.3,7.3]:
            m.block(x,4.1,sign*7.74,1.52,3,.18,IRON)
            for shift in (-.58,.58):
                m.block(x+shift,4.38,sign*7.99,.37,2.41,.03,BLIGHT)
        m.block(0,1.56,sign*7.79,2.35,5.49,.33,IRON)
        m.block(0,1.56,sign*8.15,1.9,5.08,.14,BEAM)
        m.rod((-2,2.5,sign*8.48),(2,5.5,sign*8.48),.17,WOOD)
        m.rod((2,2.5,sign*8.48),(-2,5.5,sign*8.48),.17,WOOD)
        m.face([(sign*10.65,8.88,-sign*7.68),(sign*10.65,15.8,0),(sign*10.65,8.88,sign*7.68)],WOOD)
        for i in range(9):
            def roof(k,x):
                return (x*12.3,16-.82*k,sign*k)
            z=sign
            m.face([roof(i,-z),roof(i+1,-z),roof(i+1,z),roof(i,z)],ROOF if i%4==0 else SNOW)
            m.rod(roof(i+1,-z),roof(i+1,z),.13,SLATE)
    m.block(-6,13,-1,1.6,4.7,1.51,STONE)
    m.block(-6,17.7,-1,1.7,.39,1.63,SNOW)
    return m

def ice_shards():
    m=Model()
    for x,z,h in [(0,0,9),(-2,0,5),(1,2,7),(2.5,-1,4.1)]:
        m.peak(x,-.45,z,1.9,h,(SLATE,BLUE,ICE,WHITE,ICE,SLATE),x*.99)
    return m

def plane(side):
    m=Model()
    m.face([(-side,0,-side),(-side,0,side),(side,0,side),(side,0,-side)],None)
    return m

def art(root,out,free,segments):
    if os.environ.get('WORKSHOP_PIL'):
        sys.path.insert(0,os.environ['WORKSHOP_PIL'])
    from PIL import Image
    if tuple(map(int,Image.__version__.split('.')[:2]))<(11,2):
        raise RuntimeError('Pillow >=11.2 required. Older versions can silently write uncompressed DDS for BC3.')
    scene=json.loads((root/'hd/env/preset/workshop/siege-base.json').read_bytes())
    scene['entities']=[]
    dep=scene['dependencies']
    # Preserve the outdoor biome and the snowpatch terrain's own dependencies.
    for key in ['models','textures','physics']:
        dep[key]=[p for p in dep[key] if '/workshop/' not in p['path'] and '/sc2/' not in p['path'] and 'siege_debris/' not in p['path']]
    cache=json.loads(merged(root,out,'hd/texture_desc_cache.json'))
    catalogue=shades(out,scene,cache)
    dump(out/'hd/texture_desc_cache.json',cache)
    binary=merged(root,out,'hd/model_lod_desc.bin')
    models=json.loads(merged(root,out,'hd/model_lod_desc.json'))
    files={}
    records={}
    def build(key,m,mat='atlas'):
        donor='hd/env/model/workshop/deck_cannon'
        g,t=mesh.load_model(root/(donor+'_lod0.model'))
        name=t['Meshes'][0]['Name']
        p,n,uv,tr=[np.array(a) for a in [m.pos,m.normal,m.uv,m.tri]]
        assert (np.linalg.norm(n,axis=1)>.999).all() and np.isfinite(uv).all()
        a,b,c=p[tr.T]
        assert (np.sum(np.cross(b-a,c-a)*n[tr[:,0]],axis=1)>0).all()
        mesh.replace_with_mesh(t,name,p,n,uv,tr,bone=t['Skeletons'][0]['Bones'][0]['Name'])
        mesh.set_maps(t,name,catalogue[mat])
        rel='hd/env/model/workshop/council_'+key
        mesh.write_model(g,t,out/(rel+'_lod0.model'))
        dest='data/'+rel+'.model'
        entry=lod.records(binary,'data/'+donor+'.model')
        bounds=(np.floor(p.min(axis=0)-.1).tolist(),np.ceil(p.max(axis=0)+.1).tolist())
        entry['bounds']=entry['lods'][0]['meshes'][0]['bounds']=bounds
        if not lod.records(binary,dest) or not np.allclose(lod.records(binary,dest)['bounds'],bounds):
            records[dest]=entry
        files[key]=dest
        models[dest]={'lods':2}
        dep['models'].append({'path':dest})

    for name in ['snow','plague','web','sigil']:
        build(name,plane(80 if name=='sigil' else 20),name)
    for name,model in [('wall',wall),('tomb',tomb),('torch',brazier),('spire',tower),
                       ('house',ruin),('ice',ice_shards),('bones',carcass)]:
        build(name,model())
    if records:
        binary=lod.add_own(binary,records)
    assert all(lod.records(binary,path) for path in files.values())
    dump(out/'hd/model_lod_desc.json',models)
    write(out/'hd/model_lod_desc.bin',binary)

    def place(key,x,z,rotation=0,y=0,floor=False):
        i=950000+len(scene['entities'])
        a=rotation*math.pi/4
        tr=dict(type='TransformDefinitionComponent',name='council_transform',position=dict(x=x,y=y,z=z),
                orientation=dict(x=0,y=math.sin(a),z=0,w=math.cos(a)),scale=dict(x=1,y=1,z=1),inheritOnlyPosition=False)
        model=dict(type='ModelDefinitionComponent',name='council_model',filename=files[key],visibleLayers=1,
                   lightMask=19,shadowMask=0,ghostShadows=False,floorModel=floor,
                   terrainBlendEnableYUpBlend=False,terrainBlendMode=1)
        scene['entities'].append(dict(type='Entity',name='council_'+str(i),id=i,components=[tr,model]))

    for x in range(146,270,4):
        for z in range(2,61,4):
            if not free[z-2:z+2,x-2:x+2].any():
                continue
            material='snow'
            if 192<=x<=236:
                material='plague' if z<30 else 'web'
            place(material,x*10,z*10,((x*77+z*13)//4)%4,.15,True)
    place('sigil',2785,305,0,.15,True)
    for x,z,vertical in segments:
        place('wall',x,z,vertical)
    # Tall props remain behind wall lines. No invisible colliders inside either route.
    for x,z in [(1555,185),(1775,195),(1635,445),(1715,445),(1885,75),(1885,535),
                (2415,105),(2415,505),(2685,265),(2685,345),
                (2715,285),(2715,325),(2855,285),(2855,325)]:
        place('spire',x,z)
    for x,z in [(1565,166),(1593,166),(1644,145),(1673,145),(1702,145),(1732,145),(1794,176),
                (1567,444),(1599,444),(1654,465),(1685,465),(1747,465)]:
        place('house',x,z)
    for x in range(2015,2295,14):
        for z in (44,242):
            zz=z if not (2140<=x<2245 and z==242) else z+22
            place('tomb',x,zz+((x*13)%7))
    for x in range(1995,2295,17):
        for z in (334,568):
            place('ice',x,z+((x*13)%11))
    for x,z in [(1507,213),(1589,187),(1687,164),(1692,446),(1800,411),
                (2050,99),(2110,224),(2265,224),(2107,543),(2357,534),(2544,220)]:
        place('bones',x,z,(x%6)/3)
    for x,z in [(1485,235),(1485,375),(1645,165),(1675,445),(1755,165),
                (1825,125),(1825,485),(1965,265),(1965,345),(2055,225),
                (2175,245),(2055,385),(2175,365),(2325,265),(2325,345),
                (2445,145),(2445,465),(2485,205),(2485,405),(2565,225),
                (2565,385),(2685,285),(2685,325),(2785,235),(2785,375),
                (2735,255),(2735,355),(2835,255),(2835,355)]:
        place('torch',x,z)
    dump(out/'hd/env/preset/workshop/council.json',scene)

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('data',type=Path)
    parser.add_argument('out',type=Path)
    parser.add_argument('--walk',type=Path,default=HERE/'council_walk.inc')
    parser.add_argument('--verify',action='store_true')
    args=parser.parse_args()
    root,out=args.data,args.out
    if not args.verify:
        assert root.resolve()!=out.resolve()
        tables(root,out)
        free,segments=geography(root,out,args.walk)
        art(root,out,free,segments)
    verify(root,out,args.walk)

if __name__=='__main__':
    main()
