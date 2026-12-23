"""Forge the Orrery. Usage: python -B titan_map.py DATA OUT [--verify].
Use a separate sparse OUT. Apply generated descriptor files only to the same DATA
they were built against. Needs the local Workshop hdkit and Pillow >=11.2.
Native DS1 shares only the proven castle footprint and hidden exit geometry.
All visible geometry, rig, animation keys and surface maps are generated here.
"""
import argparse
import json
import math
import os
from pathlib import Path
import struct
import sys
import numpy as np
from scipy import ndimage as nd
from council_map import mesh, tx, lod, dump, write, merged, Model
from throne_map import light, transform
from titan_sculpt import Foundry, SHADES, MAT, titan, actor
from hdkit.view import gr2

TAU=math.tau
sin,cos=math.sin,math.cos
DIR='hd/env/model/workshop/titan_'
ENEMY='hd/character/enemy/'
PRESET='hd/env/preset/workshop/titan.json'
DS1='global/tiles/workshop/titan.ds1'
BIN='hd/model_lod_desc.bin'
LOD='hd/model_lod_desc.json'
CACHE='hd/texture_desc_cache.json'
BLUE=(.041,.46,.99)
NAMES=('ws_titan','ws_titan_echo')

def footprint(data):
    assert struct.unpack_from('<8I',data)==(18,32,32,2,0,0,1,1) and len(data)==32+4*33*33*4+8
    walls,orient,floor,shadow=np.frombuffer(data,'<u4',4*1089,32).reshape(4,33,33).copy()
    assert np.argwhere(orient==10).tolist()==[[21,21]]
    assert walls[21,21]==0x82100081 and floor[21,21] and not shadow.any()
    walls[21,21]=orient[21,21]=0
    open_area=(walls==0)&(floor!=0)
    y,x=np.mgrid[-82:83,-82:83]
    walk=open_area[(y+82)//5,(x+82)//5]
    assert walk[np.hypot(x,y)<=52].all()
    assert not walk[np.hypot(x,y)>58].any()
    assert nd.label(open_area)[1]==1 and walk[103:118,103:118].all()
    edges=[]
    for y,x in zip(*np.nonzero(walls)):
        y,x=int(y),int(x)
        if orient[y,x]&orient[y,x+1]&1: edges.append((x*10+10,y*10+5,0))
        if orient[y,x]&orient[y+1,x]&2: edges.append((x*10+5,y*10+10,1))
    assert len(edges)==96
    return edges

def materials(out,cache):
    from PIL import Image
    assert tuple(map(int,Image.__version__.split('.')[:2]))>=(11,2)
    rng=np.random.default_rng(128029)
    def noise(n,sigma):
        v=nd.gaussian_filter(rng.normal(size=(n,n)).astype('f'),sigma,mode='wrap')
        return v/v.std()
    def line(d,w=.88): return np.clip(w+.56-np.abs(d),0,1)
    def maps(key,rgb,h,rough,metal):
        dy,dx=np.gradient(h)
        nrm=np.sqrt(1+dx*dx+dy*dy)
        full=np.full_like(h,255.)
        data={'Albedo':np.dstack([rgb,full]),
              'Normal':np.dstack([full,128+127*dy/nrm,full*0,128-127*dx/nrm]),
              'ORM':np.dstack([235+h*5,rough,metal,full])}
        paths={}
        donor=next(row for row in cache if 'solid_sigil_alb' in row['filename'])
        for k,img in data.items():
            rel=DIR+key+'_'+k.lower()+'.texture'
            game='data/'+rel
            tx.write_bc3(out/rel,np.clip(img,0,255).astype('uint8'),7,linear=k!='Albedo')
            fmt,w,hh,mips=tx.read_texture(out/rel)
            assert all(len(m)==(w>>i)*(hh>>i) for i,m in enumerate(mips))
            cache[:]=[r for r in cache if r['filename']!=game]
            cache.append(dict(donor,filename=game,width=w,height=hh,levels=7,format=fmt))
            paths[k+'Texture']=game
        return paths
    def atlas(ghost=False,skin=False):
        n=1024
        y,x=np.mgrid[:n,:n]
        palette=np.array(SHADES,float)
        if skin:
            palette[14:]=[[115,84,132],[151,118,163]]
            palette[:7]=[[12,14,24],[25,32,49],[62,69,85],[176,184,199],[122,72,41],[216,167,99],[158,108,63]]
        if ghost:
            palette[:8]*=np.array([1.13,.46,.59])
            palette[14:]=[[131,42,66],[177,57,79]]
            palette[8:14]=[53,12,17]
        idx=4*(y//256)+x//256
        u,v=(x%256-10)/235,(y%256-10)/235
        edge=np.minimum.reduce([u,v,1-u,1-v])
        edge=np.clip(edge,0,1)
        wear=noise(n,2.1)*.52+noise(n,11)*.6+noise(n,37)*.55
        grit=noise(n,.64)
        glint=noise(n,1.48)
        marks=nd.gaussian_filter(rng.normal(size=(n,n)),[6,.64])
        marks/=marks.std()
        metal=(idx>0)&(idx<7)
        trim=(idx>=4)&(idx<7)
        iron=(idx==1)|(idx==2)
        facet=(idx>=8) & ((idx<14) if skin else True)
        dent=np.clip(1.7-wear,0,1)
        bevel=.57*np.exp(-np.abs(edge-.023)*62)-.52*np.exp(-edge*39)
        rim=line((edge-.094)*256,1.37)
        groove=line((edge-.115)*256,1.5)
        arch=line((np.abs(u-.5)*1.32+np.abs(v-.54)-.39)*168,1.48)
        filigree=iron*np.clip(rim+arch+line((np.hypot(u-.5,v-.54)-.118)*176,1.1),0,1)
        patina=np.clip(.07+.38*wear+.09*glint,0,1)*trim
        shade=1+.088*grit+.077*wear+.056*glint+bevel*.71+.048*marks
        shade+=trim*(.22*rim-.39*groove-.18*patina)
        shade+=facet*(.39-.3*np.abs(u-.5)-.16*v+.09*grit)
        rgb=palette[idx]*shade[...,None]
        rgb+=patina[...,None]*[-55,2,25]
        rgb+=(filigree*dent)[...,None]*[52,34,13]
        rgb+=np.maximum(0,(grit-1.6)*metal)[...,None]*[48,47,45]
        h=bevel*1.35+.07*grit+.12*wear+.46*filigree+.084*marks+.29*rim-.15*groove
        if skin:
            live=idx>=14
            rgb[live]=palette[idx[live]]*(.96+.041*grit[live]+.061*wear[live]+.23*bevel[live])[:,None]
            h[live]*=.21
        return maps('echo' if ghost else ('armor' if skin else 'atlas'),rgb,h,
                    188-74*metal-98*facet+13*grit+16*wear-18*filigree,metal*138+29*trim+8-55*patina)
    def deck():
        # A six-house astrolabe inset into an obsidian mosaic. Distressed
        # concentric blocks, bevelled gold inlay, star map and cabochons.
        n=2048
        y,x=np.mgrid[:n,:n].astype('f')+.5-n/2
        a=np.arctan2(y,x)+TAU*3/8
        r=np.hypot(x,y)
        sweep=(a+TAU/12)%(TAU/6)-TAU/12
        inset=np.floor(a/(TAU/6)+.5).astype(int)%6
        tint=np.array(SHADES[8:14],dtype='f')[inset]
        web=noise(n,17)
        grain=noise(n,.63)
        chips=noise(n,2)
        marble=noise(n,65)
        scars=noise(n,5)
        d=r+.57*chips+.42*scars+.17*grain
        f=a+.00083*chips+.00028*grain
        def circle(start,width=1.28): return line(d-start,width)
        def band(start,end): return np.minimum(np.clip(d-start,0,1),np.clip(end-d,0,1))
        def spoke(count,offset=0): return np.sin((f+offset)*count*.5)*d*2/count
        def loop(offset,s):
            return np.hypot(d*np.cos(sweep)-offset,d*np.sin(sweep))-s
        flags=np.floor((d-138)/92)
        col=np.maximum(6,flags*6+12)
        tiles=np.floor((f%TAU)*col/TAU+.5*(flags%2))
        edge=np.minimum(46-np.abs((d-138)%92-46),np.abs(spoke(col,(flags%2)*math.pi/col)))
        grout=line(edge,2.21)
        bevel=line(edge-3.1,1.65)
        variation=(1+.09*web+.064*grain+.056*chips+.062*marble+
                   .049*scars+.046*np.sin(tiles*133+flags*17))
        vein=line(11*(web*.29+.08*chips+.6*marble+scars*.17),.47)
        base=np.ones_like(d)*[1]
        base+=.14*vein-.64*grout+.17*bevel-.18*band(0,142)-.28*band(809,917)-.34*band(941,1033)
        rgb=(base*variation)[...,None]*[63,66,79]
        rgb+=((.096*web+.16*marble)*variation)[...,None]*[21,27,43]
        brass=0
        for radius,width in [(54,3),(66,1),(102,2),(135,5),(145,1),(271,1),(276,1),
                             (505,1.6),(516,1.2),(788,2),(799,5),(807,1),(902,4),(909,1),(944,6)]:
            brass=brass+circle(radius,width)
        rays=line(spoke(6),2)+line(np.abs(spoke(6))-11,1.42)
        brass+=rays*band(110,904)
        brass+=line(spoke(72),2.3)*band(818,847)+line(spoke(144),1.75)*band(816,830)
        brass+=line(spoke(24),2)*band(858,901)
        brass+=line(19*np.sin(sweep*24)+d-864,1.8)*band(827,895)
        # Interlaced epicycles and engraved six-pointed compass in the hub.
        for dist,rad,width in ((491,277,1.25),(491,268,1.08),(456,419,1.57),(456,412,1.35),
                               (715,53,2.2),(715,43,1.3),(715,31,1.2),(411,18,1.7)):
            brass+=line(loop(dist,rad),width)*band(42,899)
        dx,dy=d*np.cos(sweep),np.abs(d*np.sin(sweep))
        def segment(x0,y0,x1,y1,w):
            px,py=dx-x0,dy-y0
            k=np.clip((px*(x1-x0)+py*(y1-y0))/((x1-x0)**2+(y1-y0)**2),0,1)
            return line(np.hypot(px-k*(x1-x0),py-k*(y1-y0)),w)
        brass+=segment(103,56,344,0,3.8)+segment(39,31,269,0,1.87)+segment(106,58,162,94,1.6)
        brass+=segment(593,0,715,78,2.24)+segment(715,78,852,0,2.24)
        brass=np.clip(brass,0,1)
        fade=np.clip(1-.17*grain-.24*chips-.14*scars-.085*web,.17,1)
        brass*=fade
        rgb=rgb*(1-.79*brass[...,None])+(brass*variation)[...,None]*[146,104,57]
        stones=(np.clip(-loop(715,26),0,1)+np.clip(-loop(411,11),0,1))
        glow=np.exp(-np.abs(loop(715,11))*.029)
        stars=line(spoke(48),2.78)*circle(880,2.78)
        constellation=(line(spoke(6),1.54)*band(273,656)+circle(518,1.18)+stars)
        rgb+=(.84*stones*variation+.29*glow+.23*constellation)[...,None]*tint
        rgb+=(circle(41,2.41)+line(spoke(12),1.85)*band(52,99)+np.exp(-d/28))[...,None]*[58,144,184]
        h=.18*grain+.32*chips+.37*scars+.23*web-1.42*grout+.37*bevel+.68*brass+.52*stones
        return maps('deck',rgb,h,184+17*web+15*grain-84*brass-78*stones,23+91*brass)
    def cosmos():
        n=2048
        y,x=np.mgrid[:n,:n].astype('f')+.5-n/2
        v=noise(n,47)
        f=noise(n,17)
        w=noise(n,6)
        dust=noise(n,2)
        micro=noise(n,.6)
        cloud=v+.51*f+.32*w+.14*dust+.033*micro
        cloud2=noise(n,81)+.7*noise(n,26)+.25*noise(n,9)
        arc=np.exp(-np.abs((x+y*.52)-486+71*v+37*f)/170)
        glow=np.clip(.48+.19*cloud,0,1)
        rgb=[6,7,17]+((.72+.24*cloud2)*glow)[...,None]*[42,20,78]
        rgb+=(glow*arc)[...,None]*[46,117,187]
        rgb+=(np.clip(cloud2-.04,0,1)*glow)[...,None]*[57,16,29]
        seeds=rng.random((n,n))
        star=seeds>.9965
        size=np.maximum(0,(seeds-.9995)*2000)**2
        flare=nd.gaussian_filter(size,.94)*7+nd.gaussian_filter(size,3.7)*11+nd.gaussian_filter(size,9.3)*13
        rgb+=(star*glow+.73*flare)[...,None]*[221,227,245]
        def planet(cx,cy,r,glimmer,lit,shade,tilt):
            u,v=(x-cx)/r,(y-cy)/r
            radius=np.hypot(u,v)
            z=np.sqrt(np.clip(1-radius*radius,0,1))
            sun=np.clip((u*cos(tilt)+v*sin(tilt)-.093*z),0,1)
            band=np.sin(v*33+cloud*.84+np.sin(u*8+cloud2))
            marine=np.clip(cloud*.49+.21*cloud2+.22*band,0,1)
            rim=np.exp(-np.abs(radius-1)*60)
            horizon=np.exp(-np.abs(radius-1)*9)
            local=shade+(sun*(.39+.32*marine+.08*band))[...,None]*lit
            local+=(sun*np.clip(cloud-.65,0,1)*.54)[...,None]*[149,181,212]
            rgb[:]=np.where((radius<1)[...,None],local,rgb)
            rgb[:]+=((rim+.34*horizon)*(.15+sun))[...,None]*glimmer
        planet(156,-863,356,[75,203,255],[43,94,177],[8,12,23],1.29)
        planet(-576,534,103,[255,146,73],[184,106,82],[17,11,26],-.24)
        return maps('sky',rgb,micro*.007,micro*0+252,micro*0)
    return dict(atlas=atlas(),armor=atlas(False,True),echo=atlas(True,True),deck=deck(),sky=cosmos())


def jewel_house(hue):
    m=Foundry()
    m.column(0,0,10,[(-.19,6.42,'onyx'),(.72,6.39,'brass'),(1.02,6.55,'slate'),
                      (1.7,5.51,'gold'),(1.85,5.42,'onyx'),(2.12,4.59,'bronze'),
                      (3.15,3.52,'brass'),(3.38,4.17,'slate'),(3.82,4.02,'gold'),
                      (4.11,4.22,'onyx'),(4.44,3.82,'black'),(4.59,2.4,hue)])
    for k in range(8):
        a=k*TAU/8
        def f(y,r,b=0): return r*cos(a+b),y,r*sin(a+b)
        m.tube([f(1.1,5.57),f(2.24,4.85),f(3.12,3.79),f(4.48,3.94),
                f(5.96,4.32),f(7.86,3.29)],[.47,.65,.46,.39,.39,.022],'brass',5)
        m.tube([f(1.68,5.67),f(2.24,5.46),f(3.18,4.07)],[.085,.237,.04],hue,5)
    m.halo(0,10,-.06,5.47,.23,'gold',28)
    m.halo(0,10,0,4.83,.13,'brass',28)
    m.halo(0,10,0,4.55,.058,hue,28)
    for i in range(12):
        a=i*TAU/12
        def arc(r): return r*cos(a),10+r*sin(a),.02
        m.tube([arc(4.6),arc(5.21),arc(6.26+.73*(i%3==0))],[.035,.42,.02],'gold',5)
        m.tube([arc(4.84),arc(5.21),arc(6.09)],[.13,.53,.03],hue,4)
    for s in (-1,1):
        m.tube([(s*3.13,3.43,0),(s*5.91,6.57,-.27),(s*6.86,8.35,-.67),
                (s*7.42,11.44,-.91),(s*6.67,14.25,-1.92)],
               [.47,.82,.47,.54,.028],'slate',6)
        m.tube([(s*3.19,3.43,.49),(s*5.99,6.57,.54),(s*6.86,8.35,-.22),
                (s*7.42,11.44,-.45),(s*6.67,14.25,-1.85)],[.11,.26,.12,.19,.015],'gold',5)
    # Faceted, internally fractured floating prism with a bright heart.
    m.column(0,0,6,[(6.63,.02,hue),(9.61,1.93,hue),(10.12,2.09,hue),
                     (11.52,1.51,hue),(13.56,.058,hue)])
    for i in range(6):
        a=i*TAU/6
        m.tube([(0,6.58,0),(cos(a)*1.99,9.61,sin(a)*1.99),(cos(a)*2.12,10.12,sin(a)*2.12),
                (cos(a)*1.53,11.52,sin(a)*1.53),(0,13.63,0)],
               [.017,.116,.104,.085,.025],'heart' if i%3==1 else 'gold',4)
    return m

def rubble(seed):
    m=Foundry()
    rng=np.random.default_rng(seed)
    for i in range(10):
        x,z=rng.normal(size=2)*9 if i else (0,0)
        h=rng.uniform(3.9,8.2) if i else 8
        r=rng.uniform(.38,2.86) if i else 5.37
        n=8
        a=np.arange(n)*TAU/n
        lo=[];hi=[]
        for t in a:
            lo.append((x+r*cos(t),h-r*rng.uniform(.16,.54),z+r*sin(t)))
            hi.append((x+.86*r*cos(t),h+r*rng.uniform(.13,.74),z+.86*r*sin(t)))
        crown=(x+r*.33,h+r*.94,z-r*.18)
        keel=(x-r*.04,h-r*1.14,z-r*.18)
        for k in range(n):
            key=rng.choice(['onyx','slate','onyx','abyss','onyx'])
            m.face([lo[k-1],hi[k-1],hi[k]],key)
            m.face([lo[k-1],hi[k],lo[k]],'abyss')
            m.face([hi[k-1],crown,hi[k]],key)
            m.face([lo[k],keel,lo[k-1]],'abyss')
    return m

def rim():
    m=Foundry()
    m.box(0,.01,0,10,1.05,3.8,'onyx')
    m.box(0,1.06,0,10,.21,4.12,'brass')
    m.box(0,1.27,0,10,.48,3.75,'abyss')
    m.box(0,1.76,0,10,.12,3.82,'gold')
    for s in (-1,1):
        m.box(s*2.5,1.88,0,4.97,.37,4.06,'slate')
        m.box(s*2.5,2.25,0,4.91,.08,4.02,'onyx')
        m.box(s*2.5,2.34,0,.49,.06,3.97,'brass')
        m.box(s*2.5,2.41,0,.36,.04,2.04,'fire')
    return m

def environment(root,out,edges,mats,entries):
    scene=json.loads((root/'hd/env/preset/workshop/astral-frozen.json').read_bytes())
    scene['entities']=[]
    dep=scene['dependencies']
    for key in ('models','textures','physics'):
        dep[key]=[d for d in dep[key] if '/workshop/' not in d['path'] and 'siege_debris/' not in d['path']]
    for key in ('atlas','deck','sky'):
        dep['textures'].extend({'path':p} for p in mats[key].values())
    binary=(root/BIN).read_bytes()
    donor='hd/env/model/workshop/deck_cannon'
    def add(key,m,surface='atlas'):
        g,t=mesh.load_model(root/(donor+'_lod0.model'))
        name=t['Meshes'][0]['Name']
        p,n,uv,tr=map(np.asarray,(m.p,m.n,m.uv,m.tri))
        assert np.isfinite(p).all() and np.isfinite(n).all() and len(p)<65536 and len(tr)*3<65536
        a,b,c=p[tr.T]
        assert (np.sum(np.cross(b-a,c-a)*n[tr[:,0]],axis=1)>0).all(),key
        mesh.replace_with_mesh(t,name,p,n,uv,tr,bone=t['Skeletons'][0]['Bones'][0]['Name'])
        mesh.set_maps(t,name,mats[surface])
        mesh.write_model(g,t,out/(DIR+key+'_lod0.model'))
        dest='data/'+DIR+key+'.model'
        record=lod.records(binary,'data/'+donor+'.model')
        bounds=(np.floor(p.min(0)-.1).tolist(),np.ceil(p.max(0)+.1).tolist())
        record['bounds']=record['lods'][0]['meshes'][0]['bounds']=bounds
        entries[dest]=record
        dep['models'].append({'path':dest})
    def place(key,x,z,rotation=0,y=0,floor=False,scale=1):
        ident=973000+len(scene['entities'])
        tr=transform(float(x),float(y),float(z),rotation)
        tr['name']='orrery_transform'
        tr['scale']=dict(x=scale,y=scale,z=scale)
        model=dict(type='ModelDefinitionComponent',name='orrery_model',filename='data/'+DIR+key+'.model',
                   visibleLayers=1,lightMask=19,shadowMask=0,ghostShadows=False,floorModel=floor,
                   terrainBlendEnableYUpBlend=False,terrainBlendMode=1)
        scene['entities'].append(dict(type='Entity',name='orrery_'+str(ident),id=ident,components=[tr,model]))
    for key,radius,uvsize,y in [('sky',296,592,.07),('deck',121,256,.25)]:
        m=Foundry()
        for i in range(128):
            a,b=i*TAU/128,(i+1)*TAU/128
            m.face([(0,0,0),(radius*cos(a),0,-radius*sin(a)),
                    (radius*cos(b),0,-radius*sin(b))],'black')
        m.uv=[(.5+x/uvsize,.5+z/uvsize) for x,_,z in m.p]
        add(key,m,key)
        place(key,165,165,y=y,floor=True)
    add('rim',rim())
    for x,z,vertical in edges:
        place('rim',x,z,vertical*math.pi/2)
    for k,hue in enumerate(MAT[8:14]):
        add(hue,jewel_house(hue))
        a=-3*math.pi/4+k*TAU/6
        x,z=165+120*cos(a),165+120*sin(a)
        place(hue,x,z,-a-math.pi/2)
        rgb=(np.array(SHADES[8+k])/255.)**1.58
        light(scene,hue+'_crystal',(x,10.32,z),9350,14,color=tuple(rgb))
        light(scene,hue+'_inlay',(x-11*cos(a),3,z-11*sin(a)),4450,22,color=tuple(rgb))
    rng=np.random.default_rng(864)
    for i in range(3):
        add('rock'+str(i),rubble(32+i))
    for k in range(39):
        r=rng.uniform(139,197)
        a=k*TAU/39+rng.uniform(-.041,.041)
        place('rock'+str(k%3),165+r*cos(a),165+r*sin(a),a,y=rng.uniform(1,7),scale=rng.uniform(.27,1.28))
    dump(out/PRESET,scene)
    catalogue=json.loads((root/LOD).read_bytes())
    pending={}
    for path,entry in entries.items():
        old=lod.records(binary,path)
        catalogue[path]={'lods':2}
        if not old or not np.allclose(old['bounds'],entry['bounds']) or old['lods'][0]['meshes'][0]['bones']!=entry['lods'][0]['meshes'][0]['bones']:
            pending[path]=entry
    dump(out/LOD,catalogue)
    write(out/BIN,lod.add_own(binary,pending) if pending else binary)

def build(root,out):
    assert root.resolve()!=out.resolve()
    data=(root/'global/tiles/workshop/throne.ds1').read_bytes()
    edges=footprint(data)
    write(out/DS1,data)
    cache=json.loads((root/CACHE).read_bytes())
    mats=materials(out,cache)
    dump(out/CACHE,cache)
    sculpt=titan()
    entries=dict(actor(root,out,sculpt,mats[key],name) for name,key in zip(NAMES,['armor','echo']))
    environment(root,out,edges,mats,entries)



def verify(root,out,tables=None):
    """Read back sparse or installed files. Supply --tables DATA for game bindings."""
    import csv
    def path(key):
        return out/key if (out/key).is_file() else root/key
    def load(key):
        return json.loads(path(key).read_bytes())
    if tables:
        def record(folder,table,key,value):
            src=tables/folder/(table+'.txt')
            if not src.is_file():src=path(Path(folder)/(table+'.txt'))
            raw=src.read_text(encoding='utf-8-sig',errors='replace').splitlines()
            row,=[r for r in csv.DictReader(raw,delimiter='\t') if r[key]==str(value)]
            return row
        for tree in ('global/excel','global/excel/base'):
            level=record(tree,'levels','Id',175)
            preset=record(tree,'lvlprest','LevelId',175)
            assert [level[k] for k in ('Act','Portal','Position','Layer','OffsetX','OffsetY','NumMon')]==['4','1','1','73','3675','2000','0']
            assert preset['Def']=='1114' and preset['Scan']=='1'
            assert preset['File1'].lower()=='workshop/titan.ds1'
            for suffix in ('','(N)','(H)'):
                assert level['SizeX'+suffix]==level['SizeY'+suffix]==preset['SizeX']==preset['SizeY']=='32'
            for i,name in enumerate(NAMES):
                stats=record(tree,'monstats','Id',name)
                ex=record(tree,'monstats2','Id',name)
                assert stats['MonStatsEx']==ex['Id']==name and stats['Code']=='TH'
                assert int(stats['*hcIdx'])==1880+i
                assert all(ex[k]=='1' for k in ('mDT','mNU','mWL','mA1','mA2','mDD'))
        links=json.loads((tables/'hd/character/monsters.json').read_bytes())
        assert all(links[name]==name for name in NAMES)
    native=footprint(path(DS1).read_bytes())
    sc=load(PRESET)
    assert len({entity['id'] for entity in sc['entities']})==len(sc['entities'])
    rims=[]
    stones=set()
    floors=set()
    for e in sc['entities']:
        tr,model=e['components']
        if model['type']=='PointLightDefinitionComponent':continue
        pos=tr['position']
        x,z=pos['x'],pos['z']
        key=model['filename'].split('titan_')[-1].split('.')[0]
        if key=='rim':
            rims.append((x,z,int(tr['orientation']['y']!=0)))
        elif model['floorModel']:
            assert (x,z)==(165,165)
            floors.add(key)
        elif key in MAT[8:14]:
            a=-3*math.pi/4+(MAT.index(key)-8)*TAU/6
            assert np.allclose((x,z),(165+120*cos(a),165+120*sin(a)))
            stones.add(key)
        else:
            assert key.startswith('rock') and math.hypot(x-165,z-165)>138
    assert len(rims)==len(set(rims)) and set(native)==set(rims)
    assert floors=={'sky','deck'} and len(stones)==6
    cache=load(CACHE)
    catalog=load(LOD)
    raw=path(BIN).read_bytes()
    textures=set()
    for key in ('atlas','armor','echo','deck','sky'):
        for data in ('albedo','normal','orm'):
            rel=DIR+key+'_'+data+'.texture'
            row,=[v for v in cache if v['filename']=='data/'+rel]
            fmt,width,height,mips=tx.read_texture(path(rel))
            assert (fmt,width,height,len(mips))==(row['format'],row['width'],row['height'],7)
            assert fmt==(62 if data=='albedo' else 61)
            assert all(len(m)==(width>>i)*(height>>i) for i,m in enumerate(mips))
            textures.add('data/'+rel)
    assets=[link['path'] for link in sc['dependencies']['models'] if link['path'].startswith('data/'+DIR)]
    assert len(assets)==12
    assets.extend('data/'+ENEMY+k+'/torso.model' for k in NAMES)
    for k in assets:
        rec=lod.records(raw,k)
        assert rec and catalog[k]['lods']==2
        file=path(k[5:-6]+'_lod0.model')
        assert file.stat().st_size>1000
        if k.startswith('data/'+DIR):
            assert rec['lods'][0]['meshes'][0]['bones']==1
            if k.endswith('titan_deck.model'):
                assert rec['bounds'][1][0]>116 and rec['bounds'][1][2]>116
    for name in NAMES:
        rel=Path(ENEMY)/name
        unit=load(rel.with_suffix('.json'))
        assert unit['name']==name
        for link in unit['dependencies']['textures']:
            assert path(link['path'][5:]).exists()
        model=mesh.load_model(path(rel/'torso_lod0.model'))[1]
        sk=gr2.Skeleton(mesh.load_model(path(rel/'skeleton'/(name+'.skeleton')))[1]['Skeletons'][0])
        assert sk.name==model['Models'][0]['Name']=='root'
        assert sk.bind_error()<1e-5 and len(sk.names)==17
        assert sk.names==gr2.Skeleton(model['Skeletons'][0]).names
        ld=lod.records(raw,'data/'+rel.as_posix()+'/torso.model')
        assert ld['model_type']==256 and ld['lods'][0]['meshes'][0]['bones']==len(sk.names)
        for e in unit['entities']:
            if e['components'][-1]['type']=='PointLightDefinitionComponent':
                assert e['components'][1]['targetbone'] in sk.names
        me=model['Meshes'][0]
        assert [b['BoneName'] for b in me['BoneBindings']]==sk.names
        verts=me['PrimaryVertexData']['Vertices'].obj
        inds=me['PrimaryTopology']['Indices16']
        assert len(verts)<65536 and len(inds)<65536 and len(inds)%3==0
        assert all((v['Int16']&65535)<len(verts) for v in inds)
        assert all(sum(v['BoneWeights'])==255 and max(v['BoneIndices'])<len(sk.names) for v in verts)
        mats=me['MaterialBindings'][0]['Material']['Maps']
        images={m['Map']['Texture']['FromFileName'] for m in mats}
        assert images=={a['path'] for a in unit['dependencies']['textures']}
        assert len(images&textures)==3
        state=load(rel/(name+'_state_machine.json'))
        clips=gr2.load_clips(path(rel/'animation/combined.animations').read_bytes(),sk)
        assert len(clips)==16 and set(clips)=={k['name'] for k in state['animations']}
        for clip in clips.values():
            assert clip.decodable() and set(clip.tracks)==set(sk.names)
            for t in (0.,.31,.5,.75,1.):
                p=gr2.pose_at(sk,clip,t*clip.duration)
                assert np.isfinite(p.worlds).all()
        def travel(key,joint):
            clip=clips[key]
            return np.array([gr2.pose_at(sk,clip,clip.duration*t).worlds[sk.idx[joint],:3,3] for t in np.linspace(0,1,18)])
        assert np.ptp(travel('attack1','blade')[:,2])>3
        assert np.ptp(travel('attack2','rightHand')[:,2])>3
        for side in ('left','right'):
            arc=travel('walk',side+'Boot')
            assert np.ptp(arc[:,2])>1.5 and np.ptp(arc[:,1])>.7
    print('PASS 175: (18457,10082), portal (18483,10108), radius 52, 96 edges, 6 sockets, 14 native models, 15 maps, 32 clips.')


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('data',type=Path)
    parser.add_argument('out',type=Path)
    parser.add_argument('--verify',action='store_true')
    parser.add_argument('--tables',type=Path,help='Optional table overlay with level 175 and both monster registrations')
    args=parser.parse_args()
    if not args.verify:
        build(args.data,args.out)
    verify(args.data,args.out,args.tables)

