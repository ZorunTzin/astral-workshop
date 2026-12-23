"""Frozen Throne 174. Run BEFORE throne_loot in a fresh sparse output.
python -B throne_map.py DATA OUT
python -B throne_map.py DATA OUT --intro-only  # refresh an existing arena
python -B throne_map.py DATA OUT --verify
Requires Workshop's council_map, council_sculpt, hdkit, NumPy, SciPy and Pillow >=11.2.
Native 32x32 Act V preset, no transitions inside. Center (18082,10082).
"""
import argparse
import csv
import json
import math
import os
from pathlib import Path
import struct
import sys
import numpy as np
from scipy import ndimage as nd
from council_map import merged, dump, write, mesh, tx, lod, Model
from council_models import Table
import throne_intro
import throne_echo
import throne_rise

TC = 'Ws Throne Reward'
UNITS = (
    ('ws_frozen_king', 'The Lich King', 'Der Lichkönig', 'wc3_lichking_test'),
    ('ws_soul_prison', 'Soul Prison', 'Seelengefängnis', 'ws_obelisk'),
    ('ws_ice_pillar', 'Ice Pillar', 'Eissäule', 'ws_obelisk'),
    ('ws_vile_spirit', 'Vile Spirit', 'Verderbter Geist', 'ws_obelisk'),
    ('ws_echo_knight', 'Echo of the Death Knight', 'Echo des Todesritters', 'wc3_deathknight_test'),
    ('ws_echo_crypt', "Echo of Anub'Arak", "Echo von Anub'Arak", 'wc3_cryptlord_test'),
    ('ws_echo_lich', "Echo of Kel'Thuzad", "Echo von Kel'Thuzad", 'wc3_lich_test'),
    ('ws_army_ghoul', 'Risen Ghoul', 'Auferstandener Ghul', 'wc3_ghoul_test'),
    ('ws_army_fiend', 'Risen Crypt Fiend', 'Auferstandene Gruftbestie', 'wc3_cryptfiend_test'),
    ('ws_army_abom', 'Risen Abomination', 'Auferstandene Monstrosität', 'wc3_abomination_test'),
    ('ws_army_necro', 'Risen Necromancer', 'Auferstandener Totenbeschwörer', 'wc3_necromancer_test'),
)
EXCEL = ('global/excel', 'global/excel/base')
PRESET = 'hd/env/preset/workshop/throne.json'
DS1 = 'global/tiles/workshop/throne.ds1'
BIN = 'hd/model_lod_desc.bin'
LOD = 'hd/model_lod_desc.json'
CACHE = 'hd/texture_desc_cache.json'
MONSTERS = 'hd/character/monsters.json'
ART = 'hd/env/model/workshop/throne_'
ENEMY = 'hd/character/enemy/'
BLUE = (.03, .76, 1.)
RED = (1., .024, .012)

def level_tables(root,out):
    for base in EXCEL:
        for table,key,num,values in (
            ('levels','Id','174',dict(Portal='1',Position='1',LevelName='WsThrone',LevelEntry='WsThrone',LevelWarp='WsThrone')),
            ('lvlprest','Def','1113',dict(File1='Workshop/throne.ds1',Scan='1'))):
            # Two reserves have identical names, so key by numeric ID.
            path=Path(base)/(table+'.txt')
            raw=(root/path).read_bytes().splitlines(keepends=True)
            head=raw[0].decode('utf-8-sig').strip('\r\n').split('\t')
            field=head.index(key)
            i,=[i for i,line in enumerate(raw) if line.split(b'\t')[field:field+1]==[num.encode()]]
            row=raw[i].decode().rstrip('\r\n').split('\t')
            assert row[0] in ('Workshop Sanctum Reserve','The Frozen Throne')
            row[0]='The Frozen Throne'
            for k,v in values.items():
                row[head.index(k)]=v
            raw[i]='\t'.join(row).encode()+b'\r\n'
            write(out/path,b''.join(raw))

def tables(root,out):
    level_tables(root,out)
    for base in EXCEL:
        stats=Table(root/base/'monstats.txt')
        ex=Table(root/base/'monstats2.txt')
        for i,(name,_,_,donor) in enumerate(UNITS):
            unit=stats[donor]
            model=ex[unit['MonStatsEx']]
            unit.update(Id=name, BaseId=name, NextInClass='', NameStr='WsThrone'+str(i),
                        MonStatsEx=name, MinGrp=1, MaxGrp=1, CannotDesecrate=1, CannotHerald=1,
                        boss=1 if i==0 else '', DamageRegen=0, neverCount=1, MonType='',
                        lUndead=1 if i not in (1,2) else '', hUndead='', **{'*hcIdx':1867+i})
            model.update(Id=name, **{'*hcIdx':884+i})
            for k in unit:
                if k.startswith('TreasureClass'):
                    unit[k]=TC if i==0 else ''
                if k.startswith('Exp') and i:
                    unit[k]=0
                if k.startswith(('ResDm','ResFi','ResCo','ResPo','ResMa','ResLi')):
                    unit[k]=0
            for diff in ('','(N)','(H)'):
                unit['Level'+diff]=120
                for field in (('MinHP','MaxHP') if diff else ('minHP','maxHP')):
                    unit[field+diff]=stats['ws_blades'][field+diff]
            if i==0:
                # A plain slow melee brain. No native Frenzy speed-up or spell casts.
                unit.update(AI='Zombie', Velocity=2, Run=3, Skill1='',Sk1mode='',Sk1lvl='',switchai='')
                for key,val in stats['zombie1'].items():
                    if key.startswith('aip'):
                        unit[key]=val
                for diff in ('','(N)','(H)'):
                    unit['aidel'+diff]=26
                    unit['coldeffect'+diff]=0
                model.update(mKB=0,mGH=0)
            elif i<=6:
                unit.update(AI='Idle',Velocity=0,Run=0,Skill1='',Sk1mode='',Sk1lvl='',
                            switchai='',isMelee='',MonSound='zombie',UMonSound='zombieunique')
                model.update(mA1=0,mA2=0,mKB=0,mGH=0,corpseSel=0,revive=0)
                if i==1:
                    model.update(htWidth=110,htHeight=133,htTop=-122,htLeft=-55,pixHeight=150)
                else:
                    unit.update(killable=0,threat=0)
                    model.update(isSel=0,isAtt=0,alSel=0,shiftSel=0,noSel=1,soft=1,
                                 SizeX=0,SizeY=0,objCol=0,deadCol=0,Shadow=0,noMap=1)
            stats.put(unit,'*hcIdx')
            ex.put(model,'*hcIdx')
        stats.save(out/base/'monstats.txt')
        ex.save(out/base/'monstats2.txt')

    lang=root/'local/lng/strings'
    existing=[r for p in lang.glob('*.json') for r in json.loads(p.read_bytes()) if 'id' in r]
    for file,entries in [('item-names', [('WsThrone',62300,'The Frozen Throne','Der Frostthron')]),
                         ('monsters', [('WsThrone'+str(i),62301+i,en,de) for i,(_,en,de,_) in enumerate(UNITS)])]:
        rel='local/lng/strings/'+file+'.json'
        rows=json.loads((root/rel).read_bytes())
        for key,ident,en,de in entries:
            assert all(r.get('Key')==key for r in existing if r['id']==ident)
            old=[r for r in rows if r.get('Key')==key]
            row={lang:(de if lang=='deDE' else en) for lang in rows[0]}
            row.update(Key=key,id=ident)
            if old:
                assert len(old)==1 and old[0]['id']==ident
                rows[rows.index(old[0])]=row
            else:
                rows.append(row)
        dump(out/rel,rows)

def layout(root,out):
    # Closed, axis-aligned contour on tile centres. Radius 52 and one subtile
    # clearance at the four cardinals. The same edges place every HD parapet.
    y,x=np.mgrid[-16:16,-16:16]
    cells=np.pad(np.hypot(x+.5,y+.5)<=11.65,1)
    field=np.zeros((33,33),dtype=np.uint32)
    edges=[]
    for y,x in zip(*np.nonzero(cells[:-1,1:-1] ^ cells[1:,1:-1])):
        field[y,x:x+2]|=1
        edges.append((int(x*10+10),int(y*10+5),0))
    for y,x in zip(*np.nonzero(cells[1:-1,:-1] ^ cells[1:-1,1:])):
        field[y:y+2,x]|=2
        edges.append((int(x*10+5),int(y*10+10),1))
    assert len(edges)==np.count_nonzero(field)
    raw=(root/'global/tiles/workshop/astral-arena.ds1').read_bytes()
    w,o,f=np.frombuffer(raw,'<u4',3*1089,32).reshape(3,-1)
    lut=dict(zip(o,w))
    walls=np.choose(field.astype(int),[0,lut[1],lut[2],lut[3]])
    floor=nd.binary_fill_holes(field>0)*f[500]
    # A scanned, hidden style-33 exit is destination index 11 for native
    # portal pairs. Place it after generating the real floor and parapets.
    # (21*5+3,21*5+3) is 26 subtiles south on each axis from arena center.
    assert walls[21,21]==field[21,21]==0 and floor[21,21]
    walls[21,21]=0x82100081
    field[21,21]=10
    data=struct.pack('<8I',18,32,32,2,0,0,1,1)
    write(out/DS1,data+b''.join(a.astype('<u4').tobytes() for a in (walls,field,floor,field*0))+bytes(8))
    return edges

def transform(x,y,z,angle=0):
    return dict(type='TransformDefinitionComponent',name='throne_transform',
                position=dict(x=x,y=y,z=z),orientation=dict(x=0,y=math.sin(angle/2),z=0,w=math.cos(angle/2)),
                scale=dict(x=1,y=1,z=1),inheritOnlyPosition=False)

def light(scene,name,pos,power,radius,bone=None,color=BLUE):
    ident=1974000000+len(scene['entities'])
    parts=[transform(*pos)]
    if bone:
        parts.append(dict(type='EntityAttachmentDefinitionComponent',name=name+'_anchor',targetbone=bone))
    parts.append(dict(type='PointLightDefinitionComponent',name=name+'_light',
                      color=dict(zip('xyz',color)),power=power,radius=radius,attenuation=16.,
                      lightMask=19,isLocalLight=True,diffuseContribution=1.,specularContribution=.38))
    scene['entities'].append(dict(type='Entity',name=name,id=ident,components=parts))

def shades(out,cache):
    # Frost under pressure splits at several scales. The three broad courses of
    # stone meet at the same two radii as Glacial Rupture's bands.
    rng=np.random.default_rng(174)
    def noise(n,sigma):
        v=nd.gaussian_filter(rng.normal(size=(n,n)).astype('f'),sigma,mode='wrap')
        return v/v.std()
    def maps(key,rgb,h,rough,metal):
        dy,dx=np.gradient(h)
        nrm=np.sqrt(1+dx*dx+dy*dy)
        full=np.full_like(h,255.)
        data={'Albedo':np.dstack([rgb,full]),
              'Normal':np.dstack([full,128+127*dy/nrm,full*0,128-127*dx/nrm]),
              'ORM':np.dstack([241+h*5,rough,metal,full])}
        paths={}
        donor=next(row for row in cache if 'solid_sigil_alb' in row['filename'])
        for k,img in data.items():
            rel=ART+key+'_'+k.lower()+'.texture'
            game='data/'+rel
            tx.write_bc3(out/rel,np.clip(img,0,255).astype('uint8'),7,linear=k!='Albedo')
            fmt,w,hh,mips=tx.read_texture(out/rel)
            assert all(len(m)==(w>>i)*(hh>>i) for i,m in enumerate(mips))
            cache[:]=[r for r in cache if r['filename']!=game]
            cache.append(dict(donor,filename=game,width=w,height=hh,levels=7,format=fmt))
            paths[k+'Texture']=game
        return paths

    n=2048
    y,x=(np.mgrid[:n,:n].astype('f')+.5-n/2)*.5
    a=np.arctan2(y,x)+np.pi/4
    r=np.hypot(x,y)
    grain,cloud,vein= noise(n,.52),noise(n,42),noise(n,7)
    d=r+.27*vein+.13*grain
    v=a+.0014*vein
    inner=52*2/128*512
    def line(q,w):
        return np.clip(w+.45-np.abs(q),0,1)
    def circle(r0,width=1.2):
        return line(d-r0,width)
    def ray(n,offset=0):
        return np.sin((v+offset)*n/2)*r*2/n
    seam=sum(circle(s,1.8) for s in (65,inner/3,201,2*inner/3,339,inner,454))
    seam+=line(ray(18,.018),1.2)*(r>65)*(r<201)
    seam+=line(ray(30,.15),1.2)*(r>=201)*(r<339)
    seam+=line(ray(48),1.2)*(r>=339)
    # A border of chevrons, crossed runes and a frozen crown medallion.
    ring_marks=sum(circle(s,.9) for s in (61,71,131,145,263,278,400,410,457,465))
    ticks=line(np.abs(ray(48))-np.abs(d-432)*.53,1.15)*line(d-432,16)
    ticks+=line(ray(48),1)*line(d-435,15)
    ticks+=line(ray(24,.07),1.2)*line(d-270,12)
    sigil=line(np.abs(ray(8))-np.abs(d-76)*.18,1.45)*line(d-76,48)
    sigil+=line(ray(8,np.pi/8),1.1)*line(d-37,19)
    # Interlaced chains at the two inner rings. Thin knotwork stays below
    # the warning palette even at its brightest flake highlights.
    knot=sum(line(d-mid+side*4.3*np.sin(v*count),.59) for side in (-1,1)
             for mid,count in ((138,32),(270.5,60),(405,88)))
    border=line(np.abs(ray(48,.065))*1.4+np.abs(d-432)-13,.92)
    tracery=np.clip(knot+border+.7*line(np.abs(ray(8))-.14*np.abs(d-80)-4,.8)*line(d-80,38),0,1)
    carving=np.clip(.76*sigil+ticks+ring_marks,0,1)
    split=np.abs(noise(n,36)+.129*vein+.024*grain)
    broken_ice=np.exp(-np.square(split/.048))*np.clip(.24+.27*cloud+.13*grain,0,1)
    frost=np.clip(.14+.17*cloud+.035*grain+.033*vein+(r-390).clip(0,100)/167,0,1)
    speck=nd.gaussian_filter(np.maximum(0,grain-2.65),.37)
    veins=noise(n,2.1)*.067+grain*.064+cloud*.16+vein*.082
    shade=1+veins-.67*np.clip(seam,0,1)
    silver=np.clip(.57+veins+.3*broken_ice,.1,1)
    rgb=shade[...,None]*np.array([37,49,62])+frost[...,None]*[84,102,108]
    rgb+=broken_ice[...,None]*[47,85,101]+(carving*silver)[...,None]*[14,56,70]
    rgb+=(tracery*silver+speck)[...,None]*[97,111,118]
    h=.13*grain+.21*vein+.68*frost-1.6*seam-.56*carving-.67*broken_ice+.79*tracery
    deck=maps('disc',rgb,h,112+73*frost+16*cloud,36-32*frost)
    # Painted cloud bank outside the broken masonry, below ice-crusted cornices.
    n=512
    v=noise(n,22)
    mist=np.clip(.31+.19*v+.15*noise(n,11)+.06*noise(n,3)+.014*noise(n,.5),0,1)
    abyss=maps('mist',[7,17,29]+mist[...,None]*[39,66,87],v*.01,v*0+245,v*0)

    # Atlas slots are the existing 4x4 Mason layout. Each has 256 texels
    # and a distinct surface response and wear pattern.
    n=1024
    y,x=np.mgrid[:n,:n]
    ix=(y//256)*4+x//256
    u,v=(x%256-10)/235,(y%256-10)/235
    palette=np.array([[21,25,32],[50,56,63],[77,84,89],[157,175,182],
                      [119,92,58],[184,175,147],[81,76,71],[9,11,14],
                      [19,66,103],[42,142,180],[53,63,74],[31,42,52],
                      [219,252,255],[67,218,247],[255,72,26],[88,15,28]])
    ice=np.isin(ix,[8,9,12,13])
    metal=np.isin(ix,[3,4,10,11])
    pores=noise(n,.61)
    clouds=noise(n,13)
    fine=noise(n,2)
    plates=noise(n,34)
    streaks=noise(n,5)
    score=noise(n,1.1)
    grit=.135*pores+.127*fine+.085*clouds+.116*plates
    edge=np.minimum.reduce([u,v,1-u,1-v])
    bevel=np.exp(-np.abs(edge-.019)*67)
    pit=np.clip(.65-clouds*.39+grit,0,1)
    flakes=np.maximum(0,pores-1.35)
    strata=np.sin(u*48+v*9+clouds*.92+fine*.38)
    fractures=line((plates+.19*streaks+.023*pores)*12,.51)
    shine=(.57+.57*strata+.23*clouds+.14*score)*ice
    glass=(.19+v*.39)*ice
    oxides=metal*(1-pit)
    shade=1+grit+.18*shine+glass*.19-.14*oxides+.32*bevel
    rgb=palette[ix]*shade[...,None]
    rgb+=((.34+.16*pores)*shine+fractures*ice)[...,None]*[44,57,60]
    rgb+=oxides[...,None]*[23,10,1]+(flakes*metal)[...,None]*[30,32,28]
    # Etched channels, sunken arch and trefoil inset on black iron panels.
    w=np.abs(u-.5)
    arch=(.32+.54*(w/.41)**1.85)
    pointed=np.maximum(w-.425,arch-v-.24)
    diamond=line((1.57*w+np.abs(v-.54)-.34)*168,.98)
    tracery=line((pointed+.034)*158,.85)+line((pointed+.063)*158,.55)+diamond
    tracery+=line((np.hypot(w-.097,v-.573)-.101)*162,.74)
    tracery+=line((np.hypot(w,v-.374)-.091)*162,.74)
    tracery+=line(w*217,.55)*line((v-.52)*13,3.8)
    engraving=np.clip(tracery+line((edge-.053)*242,1.1),0,1)*(ix==11)
    rgb+=((.66+grit)*engraving)[...,None]*[129,133,126]
    light=np.where(ice,19.,6.)
    relief=.15*pores+.26*fine+.24*clouds+.62*bevel+.25*oxides-.43*engraving
    relief+=.26*strata*ice-.88*fractures+.13*score
    rough=182-113*ice-66*metal+12*pores+18*clouds+31*oxides-23*engraving
    atlas=maps('atlas',rgb,relief,rough,metal*165+light-44*oxides)
    return dict(disc=deck,mist=abyss,atlas=atlas)

def crystal(m,x,y,z,r,h,lean,dz,seed):
    """Cleft glacial prism. Offset tip and fractured crown avoid regular cones."""
    rng=np.random.default_rng(seed)
    n=7
    rot=rng.uniform(-.45,.45)
    foot=[]
    neck=[]
    head=[]
    for i in range(n):
        a=rot+i*math.tau/n+rng.uniform(-.13,.13)
        dx=r*math.cos(a)*rng.uniform(.87,1.1)
        dr=r*math.sin(a)*rng.uniform(.87,1.1)
        def point(t,k):
            return (x+lean*t+dx*k,y+h*t,z+dz*t+dr*k)
        foot.append(point(0,1.0))
        neck.append(point(rng.uniform(.25,.36),1.04))
        head.append(point(rng.uniform(.65,.87),rng.uniform(.55,.78)))
    tip=(x+lean+.17*r,y+h,z+dz-.16*r)
    for i in range(n):
        dark=('flesh','wood','flesh','flesh','wood','flesh','wood')[(i+seed)%7]
        lit=('wood','aether','flesh','wood','flesh','wood','wood')[(i+seed)%7]
        top=('spirit','aether','wood','aether','wood','wood','wood')[(i+seed)%7]
        m.face([foot[i-1],neck[i-1],neck[i]],'flesh')
        m.face([foot[i-1],neck[i],foot[i]],dark)
        m.face([neck[i-1],head[i-1],head[i]],lit)
        m.face([neck[i-1],head[i],neck[i]],dark)
        m.face([head[i-1],tip,head[i]],top)
        if (i+seed)%3==0:
            # Hairline highlights, kept narrow so the dark core reads clearly.
            m.tube([neck[i],head[i],tip],[.007*r,.04*r,.003*r],'spirit',4)
    for i in range(2,n):
        m.face([foot[0],foot[i-1],foot[i]],'flesh')

def inset(m,x,y,z,w,h,depth=.15):
    """Pierced lancet with a luminous cut down its centre."""
    for side in (-1,1):
        m.tube([(x,y,z),(x+side*w,y+h*.32,z),
                (x+side*w*.91,y+h*.59,z),(x,y+h,z)],
               [depth*.74,depth,depth*.79,.04],'steel',5)
        m.tube([(x,y+.12*h,z),(x+side*w*.59,y+h*.36,z),
                (x,y+.82*h,z)],[.016,depth*.66,.011],'aether',5)
    m.tube([(x,y+.28*h,z-.06),(x,y+.44*h,z),(x,y+.65*h,z-.06)],
           [.02,.24*w,.014],'wood',5)

def crest(m,x,y,z,s,colour='aether',move=False):
    """Fanged skull crowned by iron horns, ridges and a cut jewel."""
    m.skull(x,y,z,s,1,colour,move)
    for j in (-1,1):
        def p(a,b,c):
            return (x+j*s*a,y+s*b,z+s*c)
        m.tube([p(.65,.45,0),p(1.09,.75,.03),p(1.39,1.28,-.05),
                p(1.42,1.79,-.12),p(1.19,2.24,-.02)],
               np.array([.33,.27,.198,.094,.009])*s,'iron',8,move)
        m.tube([p(.68,.42,.27),p(1.08,.76,.272),p(1.38,1.27,.14),p(1.41,1.8,-.028)],
               np.array([.04,.066,.044,.008])*s,'steel',5,move)
        # Recessed brow, ridged crown and worn silver temple trim.
        m.tube([p(.07,.55,.72),p(.26,.86,.625),p(.38,1.18,.32),p(.47,1.58,.26)],
               np.array([.008,.111,.084,.007])*s,'iron',6,move)
        m.tube([p(.26,.86,.714),p(.38,1.18,.394),p(.47,1.56,.271)],
               np.array([.042,.039,.004])*s,'steel',5,move)
        m.tube([p(.51,-.14,.42),p(.56,-.63,.48),p(.39,-1.1,.64)],
               np.array([.14,.093,.007])*s,'bone',6,move)
        m.tube([p(0,.27,.79),p(.38,.57,.66),p(.77,.74,.36),p(1,1.05,.22)],
               np.array([.017,.09,.11,.015])*s,'iron',6,move)
    m.column(x,z+.69*s,5,[(y+.38*s,.006,'iron'),(y+.71*s,.143*s,colour),
                          (y+1.3*s,.007,colour)],move)

def prison(m):
    # Corroded prison with an open front, a hanging soul and radial iron talons.
    m.column(0,0,12,[(-.32,3.54,'coal'),(.35,3.41,'granite'),(.61,3.19,'iron'),
                     (.67,3.23,'steel'),(.8,2.9,'plum'),(1.29,2.79,'steel'),
                     (1.39,2.93,'iron'),(1.68,2.24,'violet'),(1.84,1.1,'flame'),
                     (1.89,.32,'flame')])
    for k in range(8):
        a=(k+.5)*math.pi/4
        def p(r,y,t=0):
            return (r*math.cos(a+t),y,r*math.sin(a+t))
        m.tube([p(2.42,1.2),p(3,2.75),p(3,5.63),p(2.77,6.73),
                p(2.03,7.53),p(.49,8.48)],
               [.33,.204,.163,.22,.21,.23],'iron',7)
        m.tube([p(3.28,5.68),p(3.08,6.89),p(2.32,7.66),p(.51,8.64)],
               [.02,.084,.085,.064],'steel',5)
        m.tube([p(2.9,6.28),p(3.48,7.33),p(3.47,8.25),p(3.15,8.91,.083)],
               [.32,.251,.116,.01],'horn',7)
        m.tube([p(2.99,1.34),p(3.43,2.09),p(3.64,3.74)],
               [.35,.245,.01],'steel',6)
        for y,r,mat in ((2.34,2.95,'steel'),(6.38,2.96,'steel'),(6.65,2.91,'iron')):
            m.bar(p(r,y),p(r,y,math.pi/4),.11,mat)
        for j in (-1,1):
            m.tube([p(3,5.27),p(2.92,5.97,.146*j),p(2.77,6.35,.39*j)],
                    [.08,.113,.067],'iron',5)
        m.tube([p(2.98,5.96),p(3.28,6.51),p(3.4,6.95)],
               [.01,.137,.005],'flame',5)
    m.column(0,0,8,[(7.94,.76,'iron'),(8.57,.94,'steel'),(8.72,.87,'iron'),
                    (9.02,.58,'plum'),(9.23,.66,'steel'),(9.4,.51,'horn'),(10.47,.01,'horn')])
    for i in range(4):
        y=7.95-i*.43
        m.tube([(.17*math.sin(math.tau*j/10)*(1-i%2),
                 y+.37*math.cos(math.tau*j/10),.17*math.sin(math.tau*j/10)*(i%2))
                for j in range(10)],[.07]*10,'steel',4,closed=True)
    crest(m,0,4.35,.3,1.41,'flame',True)
    for k in range(8):
        a=k*math.pi/4
        m.tube([(r*math.sin(a-d),y,r*math.cos(a-d)) for r,y,d in
                ((.36,1.85,.89),(1.4,2.44,.34),(1.86,3.41,0),
                 (2.1,4.71,-.25),(1.83,5.91+k%3*.43,-.66))],
               [.04,.331,.156,.11,.009],'flame' if k%3 else 'violet',6,True)

def pillar(m):
    # Leaning plates with splintered ice at their feet, large upright core.
    crystal(m,.06,-.29,-.16,2.5,14.55,-.79,.23,7)
    for k in range(11):
        a=k*math.tau/11
        x,z=math.cos(a),math.sin(a)
        h=4.2+(k*7)%6+1.88*(z<-.5)
        crystal(m,2.27*x,-.23,2.21*z,.97+.21*(k%2),h,1.5*x,1.14*z,k+97)
        crystal(m,2.99*x,-.21,2.88*z,.68,2.18+.48*(k%3),x+.32,z+.27,k+78)
        m.tube([(2.56*x,1.5,2.48*z),(2.81*x,h*.74,2.62*z),(3.1*x,h+1.25,3.02*z)],
               [.065,.22,.005],'aether',4,True)

def spirit(m):
    # A chained revenant surrounded by wind-torn strips of mantle.
    crest(m,0,5.56,.36,1.03,'flame',True)
    m.tube([(0,2.42,0),(0,3.11,.04),(0,4.38,.13),(0,5.91,.1)],
           [.07,.28,.45,.24],'violet',7,True)
    for j in (-1,1):
        for i in range(4):
            y=4.54-i*.32
            r=1.28-i*.154
            m.tube([(0,y,0),(.71*r*j,y+.13,.044),(.956*r*j,y+.17,.25),
                    (r*j,y+.07,.49),(.85*r*j,y-.08,.73),(.47*r*j,y-.23,.88),
                    (.23*j,y-.36,.92)],[.095,.108,.13,.117,.086,.061,.015],'horn',6,True)
        m.tube([(0,4.61,.12),(j*1.41,4.83,0),(j*2.23,3.48,.46),(j*1.95,2.88,1.28)],
               [.16,.44,.24,.13],'iron',7,True)
        for k in range(3):
            m.tube([(1.95*j,2.88,1.28),((1.68+k*.25)*j,2.61,1.7),
                    ((1.38+k*.3)*j,2.59,2.12)],
                   [.087,.088,.009],'bone',5,True)
            m.tube([(1.1*j,4.34,-.53),((1.57+k*.35)*j,5.04,-.73),
                    ((1.84+k*.43)*j,6.14-k*.25,-.91),
                    ((1.91+k*.57)*j,7.47-k*.671,-1.22)],
                   [.24,.27,.147,.005],'iron',6,True)
        for k in range(6):
            x=j*(.64+k*.27)
            m.tube([(x*.66,4.74,-.24),(x,4.31,-.64),(x*1.19,3.57,-1.15),
                    (x*.92,2.4,-1.4),(x*.71,.51+k*.21,-2.16)],
                   [.13,.38,.35,.19,.018],'violet' if k%2 else 'coal',6,True)
        # Six loose links, a jagged cuff and ragged black flame tips.
        for k in range(6):
            y=4.83-.48*k
            x=j*(1.68+.154*k)
            z=-.43+.094*k
            m.tube([(x+.14*math.sin(math.tau*e/9)*(1-k%2)-j*.097*math.cos(math.tau*e/9),
                     y+.314*math.cos(math.tau*e/9),z+.14*math.sin(math.tau*e/9)*(k%2))
                    for e in range(9)],[.059]*9,'steel',4,True,True)
        for k in range(4):
            x=j*(.96+k*.56)
            m.tube([(x*.92,4.76,-.8),(x,5.63-.15*k,-.64),
                    (x*1.14,6.35-.13*k,-.77),(x*1.08,7.88-.36*k,-1.23)],
                   [.087,.209,.159,.009],'violet',7,True)
            m.tube([(x,4.67,-.23),(x,5.59-.15*k,-.39),(x*1.14,6.36-.13*k,-.57),
                    (x*1.076,7.69-.36*k,-1.15)],
                   [.03,.135,.091,.007],'flame',6,True)
    for i in range(9):
        a=i*math.tau/9
        m.tube([(r*math.sin(a+d),y,r*math.cos(a+d)-.26) for r,y,d in
                ((1.29,5.1+i%3,.07),(1.48,4.01,.22),(1.64,3.39,.38),
                 (1.14,2.76,.86),(.72,1.73,1.59),(.19,.51,2.04))],
               [.015,.137,.144,.24,.13,.01],'flame' if i%2 else 'violet',6,True)
    for k in range(3):
        m.tube([(0,2.72+.38*k,.93),(.12,3.1+.38*k,1.1),(0,3.52+.38*k,1.01)],
               [.006,.146,.006],'flame',6,True)

def actors(root,out,mat):
    from council_sculpt import Mason

    names=json.loads((root/MONSTERS).read_bytes())
    for i,(name,_,_,donor) in enumerate(UNITS):
        if i in (1,2,3):
            continue
        actor=json.loads((root/(ENEMY+names[donor]+'.json')).read_bytes())
        actor['name']=name
        # Attach lights to the original animated chests. This tints only
        # these instances without modifying the shared WC3 skins.
        bone=('sc2_Chest' if i==0 else 'sc2_Bone_Head' if i==6 else 'sc2_Bone_Chest')
        power=5300 if i==0 else 3400 if i<7 else 1650
        light(actor,name+'_fire',(0,.5,1.65),power,7 if i<7 else 4.65,bone)
        if i==0:
            light(actor,name+'_crown',(0,1.17,.92),1950,3.55,'sc2_Head')
        dump(out/(ENEMY+name+'.json'),actor)
        names[name]=name
    dump(out/MONSTERS,names)
    write(out/BIN,(root/BIN).read_bytes())
    write(out/LOD,(root/LOD).read_bytes())
    for i,builder in enumerate((prison,pillar,spirit),1):
        name=UNITS[i][0]
        m=Mason()
        builder(m)
        points=np.array(m.p)
        assert np.isfinite(points).all() and len(m.tri)*3<65536
        faces=np.asarray(m.tri)
        a,b,c=points[faces.T]
        assert (np.sum(np.cross(b-a,c-a)*np.asarray(m.n)[faces[:,0]],axis=1)>0).all(),name
        bounds=((points.min(0)-1.4).tolist(),(points.max(0)+1.4).tolist())
        # Reuse the Workshop two-bone idle/death clips. Torch wisps and souls
        # are weighted to the floating joint, masonry stays on the root.
        donor='ws_growth'
        src=ENEMY+donor
        dst=ENEMY+name
        for file in ('animation/combined.animations','skeleton/'+donor+'.skeleton'):
            write(out/dst/file.replace(donor,name),(root/src/file).read_bytes())
        state=(root/src/(donor+'_state_machine.json')).read_bytes().replace(donor.encode(),name.encode())
        write(out/dst/(name+'_state_machine.json'),state)
        g,t=mesh.load_model(root/src/'torso_lod0.model')
        mesh_name=t['Meshes'][0]['Name']
        ids=np.zeros((len(points),4),dtype=int)
        weights=np.zeros_like(ids,float)
        weights[:,0]=1.
        ids[np.asarray(m.moving),0]=1
        mesh.replace_with_mesh(t,mesh_name,points,np.array(m.n),np.array(m.uv),np.array(m.tri),
                               bone_idx=ids,weights=weights,bones=['root','sac'])
        mesh.set_maps(t,mesh_name,mat)
        mesh.write_model(g,t,out/dst/'torso_lod0.model')
        rel=dst+'.json'
        actor=json.loads((root/(src+'.json')).read_bytes().replace(donor.encode(),name.encode()))
        actor['dependencies']['textures']=[{'path':p} for p in dict.fromkeys(
            link['Map']['Texture']['FromFileName'] for link in t['Meshes'][0]['MaterialBindings'][0]['Material']['Maps'])]
        actor['name']=name
        asset='data/'+dst+'/torso.model'
        raw=(out/BIN).read_bytes()
        record=lod.records(raw,'data/'+src+'/torso.model')
        record['bounds']=record['lods'][0]['meshes'][0]['bounds']=bounds
        old=lod.records(raw,asset)
        if not old or not np.allclose(old['bounds'],bounds):
            write(out/BIN,lod.add_own(raw,{asset:record}))
        table=json.loads((out/LOD).read_bytes())
        table[asset]={'lods':2}
        dump(out/LOD,table)
        names[name]=name
        light(actor,name+'_glow',(0,5.3,1.67),3400,6.2,'root',BLUE if i==2 else RED)
        dump(out/rel,actor)
    dump(out/MONSTERS,names)

def regalia():
    from council_sculpt import Mason
    m=Mason()
    rng=np.random.default_rng(763)
    # Courses of basalt with broken, silver-rimmed nosing. A central runner of
    # channelled iron connects the icy approach to the foot of the seat.
    for i in range(10):
        w=34-1.6*i
        z=19.5-1.7*i
        y=.72+.68*i
        m.box(0,-.7,3-.85*i,w,y+.56,33-1.7*i,'basalt')
        m.box(0,y-.28,z,w+.19,.114,.29,'iron')
        m.box(0,y-.179,z+.1,w+.21,.06,.12,'steel')
        for k in range(-4,5):
            m.box(k*w/9,y-.161,z-.714,w/9-.035,.167+rng.uniform(-.046,.046),1.706,
                  'granite' if (k+2*i)%5 else 'basalt')
        m.box(0,y-.04,z-.69,6.21,.09,1.76,'iron')
        m.box(0,y-.57,z+.17,6.22,.57,.07,'plum')
        # Narrow riveted diamond studs along the centre of each tread.
        for j in (-1,1):
            m.bar((j*.66,y+.063,z-.68),(0,y+.063,z-.18),.073,'steel',4)
            m.bar((j*.66,y+.063,z-.68),(0,y+.063,z-1.19),.073,'steel',4)
            m.bar((j*.25,y+.068,z-.68),(0,y+.068,z-.48),.06,'aether',4)
            m.bar((j*.25,y+.068,z-.68),(0,y+.068,z-.88),.06,'aether',4)
            m.box(j*2.83,y+.05,z-.69,.15,.035,1.78,'steel')
            m.box(j*2.83,y-.55,z+.21,.15,.61,.039,'steel')
            m.box(j*2.56,y+.05,z-.69,.045,.04,1.78,'aether')
            m.bar((j*2.33,y+.066,z-.13),(0,y+.066,z-1.46),.055,'steel',4)
    for k in range(-3,4):
        m.box(k*2.66,6.7,-5.17,2.63,.18,15.86,'granite')
    m.box(0,6.65,-4,11.3,1.19,7.6,'plum')
    m.box(0,7.64,-4,11.57,.14,7.86,'steel')
    m.box(0,7.78,-4,10.6,.68,6.66,'iron')
    m.box(0,8.35,-4,10.1,.94,6.1,'plum')
    # Nesting iron lancets frame a death mask. Dark spaces remain between the
    # crown's spears, rather than a single bright sawtooth along the skyline.
    m.box(0,8.72,-7.51,9.85,8.04,1.38,'plum')
    for k in range(-4,5):
        h=28.7-abs(k)*2.02
        x=1.07*k
        m.column(x,-7.47,6,[(15,.74,'iron'),(h-5.73,.67,'iron'),
                 (h-3.89,.44,'steel'),(h-3.61,.51,'iron'),(h,.006,'steel')])
        m.tube([(x,13,-6.8),(x,h-5.79,-6.8),(x,h-3.55,-6.94)],
               [.104,.12,.015],'steel',5)
    for j in (-1,1):
        for k in range(3):
            x=(5.57-k*.78)*j
            h=25-k*1.72
            m.tube([(x,8,-6.28),(x,16.9-k*.68,-6.28),(x*.83,h-4.82,-6.28),
                    (x*.47,h-2.27,-6.28),(0,h,-6.28)],
                   [.498,.46,.437,.39,.224],'iron',7)
            m.tube([(x,8,-5.8),(x,16.9-k*.68,-5.83),(x*.83,h-4.82,-5.86),
                    (x*.47,h-2.27,-5.91),(0,h,-6.04)],
                   [.085,.103,.08,.096,.037],'steel' if k!=1 else 'aether',5)
        for k in range(3):
            x=(5.76+k*1.56)*j
            h=24.6-k*2.31
            z=-6.66-k*1.29
            m.column(x,z,8,[(6.71,1.17,'plum'),(8.44,1.06,'steel'),(8.69,.92,'iron'),
                            (h-6,.789,'steel'),(h-5.73,1,'plum'),(h-5.15,.85,'steel'),
                            (h-4.93,1.13,'iron'),(h-3.65,.71,'steel'),(h,.018,'steel')])
            m.tube([(x,8.66,z+.91),(x,h-6,z+.8),(x,h-5.1,z+.86)],
                   [.14,.15,.035],'steel',5)
            m.tube([(x,h-4.86,z+.96),(x,h-3.56,z+.67),(x,h,z)],
                   [.094,.079,.006],'aether',5)
        x=5.18*j
        m.box(x,7.82,-4,1.84,4.11,7.2,'plum')
        m.box(x,11.82,-4,2.09,.21,7.39,'steel')
        m.box(x,12.02,-4,2.29,.49,7.65,'iron')
        m.box(x,12.47,-4,2.21,.11,7.54,'plum')
        for side in (-1,1):
            m.box(x+side*.97,12.562,-4,.119,.045,7.41,'steel')
            m.tube([(x,12.604,-.82),(x+side*.64,12.604,-2.62),
                    (x,12.604,-6.83)],[.034,.093,.027],'steel',5)
        m.column(x,-.29,8,[(6.84,1.37,'basalt'),(7.38,1.42,'steel'),(7.54,1.19,'plum'),
                            (10.02,1.11,'steel'),(10.21,1.31,'iron'),(11.04,1.17,'iron')])
        inset(m,x,7.57,.89,.53,2.33,.092)
        crest(m,x,11.21,.32,1.14)
        # Iron pointed-arch guards with deep reveals on both sides of the stairs.
        for k in range(4):
            x=j*(9.31+2.32*k)
            z=-2.43+6.01*k
            y=7.32-1.65*k
            m.column(x,z,8,[(-.29,2.13,'basalt'),(y-1.66,1.99,'iron'),
                             (y-1.4,2.18,'steel'),(y-1.17,1.91,'plum'),
                             (y+1.04,1.78,'steel'),(y+1.27,2.07,'iron'),
                             (y+1.61,1.72,'granite'),(y+1.79,1.62,'granite')])
            inset(m,x,y-1.05,z+1.79,.641,2,.106)
            crystal(m,x,y+1.62,z,1.39,7.93-1.51*k,j*1.96,-1.02,21+k+j)
            for i in range(4):
                t=i*math.pi/2
                crystal(m,x+1.15*math.cos(t),y+1.38,z+1.15*math.sin(t),
                        .56,2.09+rng.uniform(.39,2.51),math.cos(t),math.sin(t),68+4*k+i+j)
        for k in range(3):
            x=j*(9.31+2.32*k)
            z=-2.43+6.01*k
            y=7.32-1.65*k
            for b,d,mat in ((.73,.39,'iron'),(.52,.46,'steel'),(.11,.47,'iron'),(-.67,.47,'plum')):
                m.bar((x,y+b,z),(x+2.32*j,y-1.65+b,z+6.01),d,mat,6)
        for k in range(8):
            x=(7.1+k*.87)*j
            z=-10.31+.51*k
            h=rng.uniform(8.14,15.24)
            crystal(m,x,2.47,z,1.42,h,j*rng.uniform(2.4,5),rng.uniform(-1.6,1.61),321+k+j)
        for k in range(7):
            x=(11.91+k*.97)*j
            z=.51+2.31*k
            crystal(m,x,-.32,z,1.34,rng.uniform(1.7,6.47),j*1.58,-.54,185+k+j)
    inset(m,0,9.52,-6.62,1.84,4.53,.145)
    inset(m,0,20.53,-6.03,.96,4.11,.171)
    crest(m,0,16.55,-5.32,2.22)
    return m

def environment(root,out,edges,catalogue):
    scene=json.loads((root/'hd/env/preset/workshop/astral-frozen.json').read_bytes())
    scene['entities']=[]
    dep=scene['dependencies']
    for key in ('models','textures','physics'):
        dep[key]=[d for d in dep[key] if '/workshop/' not in d['path'] and 'siege_debris/' not in d['path']]
    binary=(out/BIN).read_bytes()
    models=json.loads((out/LOD).read_bytes())
    files={}
    records={}
    def add(key,p,n,uv,tr,mat='atlas'):
        donor='hd/env/model/workshop/deck_cannon'
        g,t=mesh.load_model(root/(donor+'_lod0.model'))
        name=t['Meshes'][0]['Name']
        p,n,uv,tr=map(np.asarray,(p,n,uv,tr))
        assert np.isfinite(p).all() and np.isfinite(n).all() and len(p)<65536 and len(tr)*3<65536
        a,b,c=p[tr.T]
        assert (np.sum(np.cross(b-a,c-a)*n[tr[:,0]],axis=1)>0).all(),key
        mesh.replace_with_mesh(t,name,p,n,uv,tr,bone=t['Skeletons'][0]['Bones'][0]['Name'])
        mesh.set_maps(t,name,catalogue[mat])
        rel=ART+key
        mesh.write_model(g,t,out/(rel+'_lod0.model'))
        dest='data/'+rel+'.model'
        record=lod.records(binary,'data/'+donor+'.model')
        bounds=(np.floor(p.min(0)-.1).tolist(),np.ceil(p.max(0)+.1).tolist())
        record['bounds']=record['lods'][0]['meshes'][0]['bounds']=bounds
        old=lod.records(binary,dest)
        if not old or not np.allclose(old['bounds'],bounds):
            records[dest]=record
        files[key]=dest
        models[dest]={'lods':2}
        dep['models'].append({'path':dest})

    # The disc and the painted abyss share the outdoor preset's original terrain
    # physics. Radial UVs keep the concentric bands centred on the native pad.
    for mat,radius in [('disc',125),('mist',260)]:
        m=Model()
        for i in range(96):
            a,b=i*math.tau/96,(i+1)*math.tau/96
            m.face([(0,0,0),(radius*math.cos(a),0,-radius*math.sin(a)),
                    (radius*math.cos(b),0,-radius*math.sin(b))],None)
        uv=[(.5+x/(256 if mat=='disc' else 520),.5+z/(256 if mat=='disc' else 520)) for x,y,z in m.pos]
        add(mat,m.pos,m.normal,uv,m.tri,mat)
    throne=regalia()
    add('seat',throne.p,throne.n,throne.uv,throne.tri)
    from council_sculpt import Mason
    wall=Mason()
    wall.box(0,-1.42,0,10,2.18,3.54,'basalt')
    wall.box(0,.64,0,10,.22,3.64,'granite')
    wall.box(0,.86,0,10,.44,3.38,'iron')
    wall.box(0,1.27,0,10,.08,3.49,'wood')
    for k in range(4):
        x=(k-1.5)*2.5
        wall.box(x,1.35,0,2.47,.36,3.64,'granite')
        wall.box(x,1.67,0,2.39,.11,3.51,'basalt')
        if k%2:
            wall.box(x,1.78,0,2.24,.39,3.44,'plum')
            wall.box(x,2.17,0,2.28,.16,3.57,'granite')
    add('rim',wall.p,wall.n,wall.uv,wall.tri)
    for k in range(3):
        m=Mason()
        m.stack(0,0,8,[(-1,4.15,3.17,'basalt'),(1.7,3.98,2.91,'iron'),
                        (1.84,4.04,2.95,'steel'),(2.1,3.72,2.78,'plum'),
                        (2.96,3.53,2.53,'steel'),(3.14,3.69,2.66,'granite')])
        for j in range(7):
            x=(j-3)*1.02
            crystal(m,x,2.74,-.85*(j%2),1.19+.44*(j==3),
                    (5.45-abs(x))*(.79+k*.86)+.63*(j%2),x*.7,
                    -1.15,53+k*8+j)
        for j in range(6):
            crystal(m,(j-2.5)*1.21,2.71,1.44,.78,1.27+(j*13%5)*.49,j*.29-.74,.67,89+j+k)
        add('crown'+str(k),m.p,m.n,m.uv,m.tri)
    if records:
        binary=lod.add_own(binary,records)
    write(out/BIN,binary)
    dump(out/LOD,models)
    for entry in catalogue.values():
        dep['textures'].extend({'path':v} for v in entry.values())
    def place(key,x,z,rotation=0,y=0,floor=False):
        ident=972000+len(scene['entities'])
        tr=transform(x,y,z,rotation)
        model=dict(type='ModelDefinitionComponent',name='throne_model',filename=files[key],visibleLayers=1,
                   lightMask=19,shadowMask=0,ghostShadows=False,floorModel=floor,
                   terrainBlendEnableYUpBlend=False,terrainBlendMode=1)
        scene['entities'].append(dict(type='Entity',name='throne_'+str(ident),id=ident,components=[tr,model]))
    place('mist',165,165,y=.08,floor=True)
    place('disc',165,165,y=.24,floor=True)
    place('seat',92,92,math.pi/4)
    for x,z,vertical in edges:
        place('rim',x,z,vertical*math.pi/2)
    for j in range(1,32):
        a=-3*math.pi/4+j*math.tau/32
        x,z=math.cos(a),math.sin(a)
        height=0 if x+z>0 else (1+j%2)
        place('crown'+str(height),165+124*x,165+124*z,-a-math.pi/2)
        if j%4==0:
            light(scene,'crown_light_'+str(j),(165+119*x,6,165+119*z),2600,10)
    stage_throne(scene)
    dump(out/PRESET,scene)

def stage_throne(scene):
    # HD centre (165,165), two units per subtile. The foot of the stairs
    # at (103,103) matches Throne::seat and the final key of the rise clip.
    origin = 92
    scale = throne_rise.SCALE
    entities = scene['entities']
    seats = [e for e in entities if any(c.get('filename','').endswith('throne_seat.model')
                                        for c in e['components'])]
    seat, = seats
    tr = transform(origin,0,origin,math.pi/4)
    tr['scale'] = dict(x=scale,y=scale,z=scale)
    seat['components'][0] = tr
    entities[:] = [e for e in entities if e['name'] not in ('throne_light','gate_1','gate_-1')]
    light(scene,'throne_light',(95,11,95),7600,15)
    for sign in (-1,1):
        light(scene,'gate_'+str(sign),(99+7.5*sign,5,99-7.5*sign),2700,8)

def build_intro(root,out):
    throne_intro.build(root,out)
    throne_rise.build(root,out)
    throne_echo.build(root,out)

def refresh_intro(root,out):
    assert root.resolve()!=out.resolve()
    level_tables(root,out)
    layout(root,out)
    scene=json.loads((root/PRESET).read_bytes())
    stage_throne(scene)
    dump(out/PRESET,scene)
    build_intro(root,out)

def build(root,out):
    assert root.resolve()!=out.resolve()
    # Import NumPy and SciPy before adding the optional newer DDS encoder.
    lib=os.environ.get('WORKSHOP_PIL',os.environ.get('WORKSHOP_PIL_LIB',
        str(Path.home()/'.cache/codex-runtimes/codex-primary-runtime/dependencies/python/Lib/site-packages')))
    sys.path.insert(0,lib)
    from PIL import Image
    sys.path.pop(0)
    assert tuple(map(int,Image.__version__.split('.')[:2]))>=(11,2)
    tables(root,out)
    edges=layout(root,out)
    cache=json.loads((root/CACHE).read_bytes())
    mats=shades(out,cache)
    dump(out/CACHE,cache)
    actors(root,out,mats['atlas'])
    environment(root,out,edges,mats)
    build_intro(root,out)

def verify(root,out):
    def load(path): return json.loads(merged(root,out,path))
    def path(name):
        p=out/name
        return p if p.exists() else root/name
    names=load('local/lng/strings/monsters.json')
    labels=load('local/lng/strings/item-names.json')
    for num,key in enumerate(['WsThrone']+['WsThrone'+str(i) for i in range(len(UNITS))],62300):
        row,=[r for r in names+labels if r.get('Key')==key or r.get('id')==num]
        assert row['Key']==key and row['id']==num and row['enUS'] and row['deDE']
    for base in EXCEL:
        def record(table,key,value):
            fields=merged(root,out,Path(base)/(table+'.txt')).decode('utf-8-sig',errors='replace').splitlines()
            row,=[r for r in csv.DictReader(fields,delimiter='\t') if r[key]==str(value)]
            return row
        level=record('levels','Id',174)
        assert [level[k] for k in ('Portal','Act','NumMon','OffsetX','OffsetY','Layer')]==['1','4','0','3600','2000','72']
        assert level['LevelName']==level['LevelWarp']==level['LevelEntry']=='WsThrone'
        orbit=record('levels','Id',175)
        assert (orbit['LevelName'],orbit['Portal']) in (('WsSiege172','0'),('WsOrbit','1'))
        preset=record('lvlprest','LevelId',174)
        assert level['Position']==preset['Scan']=='1'
        assert preset['Def']=='1113' and preset['File1']=='Workshop/throne.ds1'
        for suffix in ('','(N)','(H)'):
            assert level['MonLvlEx'+suffix]=='120'
            assert level['SizeX'+suffix]==level['SizeY'+suffix]==preset['SizeX']==preset['SizeY']=='32'
        units=Table(path(base+'/monstats.txt'))
        ex=Table(path(base+'/monstats2.txt'))
        for i,(name,_,_,_) in enumerate(UNITS):
            unit=units[name]
            model=ex[name]
            assert unit['Id']==unit['BaseId']==unit['MonStatsEx']==model['Id']==name
            assert unit['NameStr']=='WsThrone'+str(i) and int(unit['*hcIdx'])==1867+i
            assert int(model['*hcIdx'])==884+i
            assert all(v==(TC if not i else '') for k,v in unit.items() if k.startswith('TreasureClass'))
            if i:
                assert all(unit['Exp'+s]=='0' for s in ('','(N)','(H)'))
            else:
                assert unit['AI']=='Zombie' and not unit['Skill1'] and unit['Velocity']=='2'
            if 1<=i<=6:
                assert unit['AI']=='Idle' and unit['Velocity']==('10' if i>=4 else '0')
                if i==1:
                    assert model['isAtt']==model['isSel']==unit['killable']=='1'
                else:
                    assert model['isAtt']==model['isSel']==unit['killable']==model['SizeX']==model['SizeY']=='0'

    data=merged(root,out,DS1)
    assert len(data)==32+33*33*16+8 and struct.unpack_from('<8I',data)==(18,32,32,2,0,0,1,1)
    wall,orient,floor,shadow=np.frombuffer(data,'<u4',4*1089,32).reshape(4,33,33)
    marker=(orient==10)|(orient==11)
    assert np.argwhere(marker).tolist()==[[21,21]] and wall[21,21]==0x82100081 and floor[21,21]
    # The portal marker is not a physical wall or a source of HD edge models.
    wall,orient=wall.copy(),orient.copy()
    wall[marker]=orient[marker]=0
    walk=(wall==0)&(floor!=0)
    assert not shadow.any() and np.array_equal(wall!=0,orient!=0)
    assert nd.label(walk)[1]==1 and np.array_equal(walk,nd.binary_fill_holes(wall!=0)&(wall==0))
    y,x=np.mgrid[-82:83,-82:83]
    open_pixels=walk[(y+82)//5,(x+82)//5]
    assert open_pixels[np.hypot(x,y)<=52].all()
    # Portal tile center and arrival step (+5,+5) must both fit in phase I.
    for delta in (0,5):
        d=21*5+3-82+delta
        assert open_pixels[d+77:d+88,d+77:d+88].all() and math.hypot(d+5,d+5)<52
    assert not open_pixels[np.hypot(x,y)>58].any()
    assert walk[10,10] and walk[16,16] and walk[15,15]
    terrain=load(PRESET)
    assert terrain['biomeFilename'].endswith('expansion_ruins_snow.json')
    assert len({e['id'] for e in terrain['entities']})==len(terrain['entities'])
    edges=set()
    for y,x in zip(*np.nonzero(wall)):
        if orient[y,x]&orient[y,x+1]&1:
            edges.add((10*x+10,10*y+5,False))
        if orient[y,x]&orient[y+1,x]&2:
            edges.add((10*x+5,10*y+10,True))
    placed=set()
    seats=0
    for e in terrain['entities']:
        tr,model=e['components']
        if model['type']=='PointLightDefinitionComponent':
            continue
        x,z=tr['position']['x'],tr['position']['z']
        if model['filename'].endswith('throne_rim.model'):
            placed.add((x,z,tr['orientation']['y']!=0))
        elif model['floorModel']:
            assert (x,z)==(165,165)
        elif model['filename'].endswith('throne_seat.model'):
            seats+=1
            assert (x,z)==(92,92) and math.hypot(x-165,z-165)<104
            assert all(a==throne_rise.SCALE for a in tr['scale'].values())
            assert math.isclose(tr['orientation']['y'],math.sin(math.pi/8))
            assert math.isclose(math.hypot(103-x,103-z),throne_rise.FORWARD)
            assert open_pixels[51,51]
        else:
            assert math.hypot(x-165,z-165)>123
    assert placed==edges and len(edges)==96 and seats==1
    throne_intro.verify(root,out,bundles=True)
    throne_echo.verify(root,out)
    cache=load(CACHE)
    models=load(LOD)
    raw=merged(root,out,BIN)
    links=load(MONSTERS)
    for i,(name,_,_,donor) in enumerate(UNITS):
        assert links[name]==name
        scene=load(ENEMY+name+'.json')
        assert scene['name']==name
        deps=scene['dependencies']
        sk=mesh.load_model(path(deps['skeletons'][0]['path'][5:]))[1]['Skeletons'][0]
        bones=[b['Name'] for b in sk['Bones']]
        lights=[e for e in scene['entities'] if e['components'][-1]['type']=='PointLightDefinitionComponent']
        assert lights and all(e['components'][1]['targetbone'] in bones for e in lights)
        if i in (0,7,8,9,10):
            assert deps==load(ENEMY+links[donor]+'.json')['dependencies']
        elif i in (1,2,3):
            assert path(ENEMY+name+'/animation/combined.animations').stat().st_size>1000
            assert path(ENEMY+name+'/'+name+'_state_machine.json').is_file()
            assert bones==['root','sac']
    for asset in ('disc','mist','atlas'):
        for typ in ('albedo','normal','orm'):
            rel=ART+asset+'_'+typ+'.texture'
            desc,=[r for r in cache if r['filename']=='data/'+rel]
            fmt,w,h,levels=tx.read_texture(path(rel))
            assert (fmt,w,h,len(levels))==(desc['format'],desc['width'],desc['height'],7)
            assert all(len(b)==(w>>i)*(h>>i) for i,b in enumerate(levels))
    deps=[d['path'] for d in terrain['dependencies']['models'] if d['path'].startswith('data/'+ART)]
    assert len(deps)==7
    for model in deps+['data/'+ENEMY+name+'/torso.model' for name,_,_,_ in UNITS[1:4]]:
        assert lod.records(raw,model) and models[model]['lods']==2
        assert path(model[5:-6]+'_lod0.model').stat().st_size>1000
    print('PASS Frozen Throne: one native open arena, 52-subtile radius, 96 walls, 11 private units and 9 material maps')

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('data',type=Path)
    parser.add_argument('out',type=Path)
    mode=parser.add_mutually_exclusive_group()
    mode.add_argument('--verify',action='store_true')
    mode.add_argument('--intro-only',action='store_true')
    args=parser.parse_args()
    if args.intro_only:
        refresh_intro(args.data,args.out)
    elif not args.verify:
        build(args.data,args.out)
    verify(args.data,args.out)

if __name__=='__main__':
    main()
