"""Original risen crypt, spectral tower and bone mill using the Workshop two-bone HD rig."""
from pathlib import Path
import math, json, shutil
import numpy as np
# Pillow 13+ provides a DXT5 writer. Select a newer installation explicitly
# in the local toolchain when the system has Pillow 10.
import os,sys
pillow_path=Path(os.environ.get("WORKSHOP_PIL_LIB", Path.home()/".cache/codex-runtimes/codex-primary-runtime/dependencies/python/Lib/site-packages"))
if pillow_path.is_dir():
    sys.path.insert(0,str(pillow_path))
    from PIL import Image
    sys.path.pop(0)
from hdkit.formats import d2r_texture as tx
from swarm_rig import emit

# Each 128 px patch carries relief, occlusion and enamel or weathering. The
# gallery and chains use a single draw call with the animated soul/embers.
MATERIALS = {
    'coal': (32,31,34), 'basalt': (60,59,61), 'granite': (81,80,78), 'steel': (100,96,88),
    'rust': (109,81,48), 'bone': (138,124,98), 'horn': (94,84,70), 'grille': (13,11,13),
    'flesh': (91,52,48), 'wood': (86,54,34), 'iron': (51,49,49), 'plum': (53,37,62),
    'spirit': (83,123,52), 'aether': (58,92,55), 'flame': (191,69,32), 'violet': (92,55,123),
}
TAU=math.tau


def atlas(root,out):
    base='hd/texture_desc_cache.json'
    records=json.loads((root/base).read_bytes())
    ref=next(r for r in records if 'solid_sigil_alb' in r['filename'])
    albedo=np.empty((512,512,4),np.uint8)
    normal=np.empty_like(albedo)
    orm=np.empty_like(albedo)
    y,x=np.mgrid[0:128,0:128]/127
    rand=np.random.default_rng(69248)

    # Smoothly interpolated value noise at independent scales. Coordinate
    # distortion keeps fissures, leaks and mortar away from a perfect grid.
    def noise(u,v):
        gu,gv=np.floor(u).astype(int),np.floor(v).astype(int)
        a,b=u-gu,v-gv
        a,b=a*a*(3-2*a),b*b*(3-2*b)
        table=rand.standard_normal((137,137))
        def cell(i,j):
            return table[(gv+j)%137,(gu+i)%137]
        return (1-b)*((1-a)*cell(0,0)+a*cell(1,0))+b*((1-a)*cell(0,1)+a*cell(1,1))

    for i,(name,col) in enumerate(MATERIALS.items()):
        r,c=divmod(i,4)
        section=np.s_[128*r:128*(r+1),128*c:128*(c+1)]
        metal=name in ('steel','rust','iron')
        grain=rand.normal(0,.069,x.shape)
        clouds=.61*noise(x*5,y*5)+.28*noise(x*13,y*13)+.18*noise(x*26,y*26)
        dust=noise(x*43,y*48)
        stripe=noise(37*x+clouds,4*y)
        u,v=x+.023*clouds+.004*dust,y+.015*clouds+.004*dust
        worn=np.clip(.54+.19*stripe+.36*clouds+.22*dust,0,1)
        shade=1+.22*clouds+grain+.087*dust
        height=.17*clouds+.052*dust+.5*grain
        tint=np.zeros((*x.shape,3))
        if name in ('basalt','granite','plum'):
            m,t=(5,7) if name=='plum' else (3,6)
            a,b=m*u+.5*np.floor(t*v),t*v
            bevel=np.minimum(.5-np.abs(a%1-.5),.5-np.abs(b%1-.5))
            joint=np.clip(bevel*12,0,1)
            shade*=.43+.57*joint
            shade+=.24*np.exp(-((b%1-.08)/.046)**2)+.15*noise(np.floor(a),np.floor(b))
            height+=joint*.55
            tint+=worn[:,:,None]*[3,1,-1]
        elif metal:
            shade+=.135*stripe
            height+=.13*stripe
            patina=np.clip((.47-worn)*2,0,1)
            tint+=patina[:,:,None]*[22,-2,-12]
            edge=np.minimum.reduce([x,y,1-x,1-y])
            shade+=.27*np.exp(-((edge-.055)/.025)**2)
            height+=.17*np.clip(edge*16,0,1)
        elif name in ('bone','horn'):
            shade+=.13*stripe+.13*np.sin(35*u+np.sin(9*v))
            shade*=.65+.43*np.sin(math.pi*y)**.72
            height+=.16*stripe
            tint+=worn[:,:,None]*[4,0,-6]
        elif name=='wood':
            grain_line=np.sin(110*u+1.6*clouds+1.1*stripe)
            shade+=.24*stripe+.118*grain_line
            height+=.16*stripe+.125*grain_line
        elif name=='flesh':
            seam=.48+.075*np.sin(y*6)+.02*clouds
            sutures=np.exp(-((abs(x-seam)/.15)**4))*np.exp(-(np.sin((v+x*.17)*math.pi*11)/.34)**2)
            fold=np.exp(-((u-seam)/.072)**2)
            cut=np.exp(-((u-seam)/.016)**2)
            shade+=.22*stripe+.23*fold-.82*cut
            tint+=sutures[:,:,None]*[65,53,35]
            height+=fold*.32-cut*.46+sutures*.38
        elif i>=12:
            shade=1.28+.17*clouds+.065*stripe-.54*np.abs(2*x-1)**1.5-.37*y
            height*=.32
        if i<12:
            # Soot and water collect below each lip and at the base.
            shade*=.8+.28*np.sin(y*math.pi)**.75
        pigment=shade[:,:,None]*col+tint
        albedo[section]=np.clip(np.dstack((pigment,x*0+255)),0,255)
        dy,dx=np.gradient(height)
        normal[section]=np.clip(np.dstack((x*0+255,128+dy*114,x*0,128-dx*114)),0,255)
        cavity=np.clip(.73+.24*shade+.13*height,.43,1)
        rough=(165 if metal else 209)-worn*(42 if metal else 23)
        metallic=(64+worn*91) if metal else x*0
        orm[section]=np.clip(np.dstack((255*cavity,rough,metallic,x*0+255)),0,255)

    maps={}
    for k,data,fmt in [('Albedo',albedo,62),('Normal',normal,61),('ORM',orm,61)]:
        rel='hd/env/model/workshop/council_'+k.lower()+'.texture'
        path='data/'+rel
        # 62/61 require real BC3, including every small mip. Earlier Pillow
        # builds can emit uncompressed bytes with a BC3 request; fail closed.
        tx.write_bc3(out/rel,data,6,linear=(fmt==61))
        f,w,h,mips=tx.read_texture(out/rel)
        assert (f,w,h,len(mips))==(fmt,512,512,6)
        assert all(len(payload)==(w>>i)*(h>>i) for i,payload in enumerate(mips))
        decoded=tx.decode(f,w,h,mips[0]).astype(float)
        assert np.mean(np.abs(decoded-data))<10
        records[:]=[r for r in records if r['filename']!=path]
        records.append(dict(ref,filename=path,format=fmt,width=w,height=h,levels=len(mips)))
        maps[k+'Texture']=path
    (out/base).write_text(json.dumps(records,separators=(',',':')))
    return maps


class Mason:
    def __init__(self):
        self.p=[];self.n=[];self.uv=[];self.tri=[];self.moving=[]

    def face(self,points,material,move=False):
        pts=np.asarray(points,dtype=float)
        normal=np.cross(pts[1]-pts[0],pts[2]-pts[0])
        assert np.linalg.norm(normal)>1e-8,pts
        normal/=np.linalg.norm(normal)
        r,c=divmod(list(MATERIALS).index(material),4)
        h=len(self.p)
        self.p.extend(pts);self.n.extend([normal]*len(pts));self.moving.extend([move]*len(pts))
        uv=[(.04,.96),(.04,.04),(.96,.04),(.96,.96)] if len(pts)==4 else [(.04,.96),(.5,.04),(.96,.96)]
        self.uv.extend([((c+u)*.25,(r+v)*.25) for u,v in uv])
        for i in range(2,len(pts)):self.tri.append((h,h+i-1,h+i))

    def stack(self,x,z,sides,levels,rot=0,move=False):
        # A horizontal profile is height, X radius, Z radius and material up to next profile.
        rings=[]
        for level in levels:
            y,w,d=level[:3]
            rings.append([np.array([x+w*math.cos(rot+TAU*j/sides),y,z+d*math.sin(rot+TAU*j/sides)]) for j in range(sides)])
        for k,(lo,hi) in enumerate(zip(rings,rings[1:])):
            for i in range(sides):
                self.face([lo[i-1],hi[i-1],hi[i],lo[i]],levels[k][3],move)
        for i in range(2,sides):
            self.face([rings[-1][0],rings[-1][i],rings[-1][i-1]],levels[-2][3],move)
            self.face([rings[0][0],rings[0][i-1],rings[0][i]],levels[0][3],move)

    def column(self,x,z,sides,levels,move=False,rot=0):
        self.stack(x,z,sides,[(y,r,r,m) for y,r,m in levels],rot,move)

    def box(self,x,y,z,w,h,d,m):
        self.stack(x,z,4,[(y,w*math.sqrt(.5),d*math.sqrt(.5),m),
                          (y+h,w*math.sqrt(.5),d*math.sqrt(.5),m)],TAU/8)

    def tube(self,points,radii,material,n=6,move=False,closed=False):
        """Sweep a tapered ring along a bent spine using a transported frame."""
        path=np.array(points,dtype=float)
        tangents=np.roll(path,-1,axis=0)-np.roll(path,1,axis=0)
        if not closed:
            tangents[0]=path[1]-path[0]
            tangents[-1]=path[-1]-path[-2]
        tangents/=np.linalg.norm(tangents,axis=1)[:,None]
        axis=np.eye(3)[np.argmin(np.abs(tangents[0]))]
        rings=[]
        for pos,dr,radius in zip(path,tangents,radii):
            axis-=np.dot(axis,dr)*dr
            axis/=np.linalg.norm(axis)
            v=np.cross(axis,dr)
            rings.append([pos+radius*(math.cos(k*TAU/n)*axis+math.sin(k*TAU/n)*v) for k in range(n)])
        if closed:
            rings.append(rings[0])
        for a,b in zip(rings,rings[1:]):
            for k in range(n):
                self.face([a[k-1],b[k-1],b[k],a[k]],material,move)
        if not closed:
            for i in range(2,n):
                self.face([rings[-1][0],rings[-1][i],rings[-1][i-1]],material,move)
                self.face([rings[0][0],rings[0][i-1],rings[0][i]],material,move)

    def bar(self,p,q,r,mat='iron',n=6):
        self.tube([p,q],[r,r],mat,n)

    def skull(self,x,y,z,s,side,light,move=False):
        # Prominent temples, undercut cheeks, sockets beneath the brows and a
        # triangular nasal cavity. The eye lights are recessed into dark rims.
        def p(a,b,c=0):
            return [x+s*a,y+s*b,z+s*c*side]
        def arch(path,radii,mat='bone',n=6):
            self.tube([p(*pt) for pt in path],np.array(radii)*s,mat,n,move)
        self.stack(x,z,12,[(y+h*s,w*s,d*s,m) for h,w,d,m in [
            (-.63,.43,.48,'horn'),(-.24,.49,.59,'bone'),(-.06,.79,.60,'bone'),
            (.32,.90,.63,'bone'),(.69,.85,.66,'bone'),(1.02,.58,.47,'bone'),
            (1.15,.22,.21,'bone')]],move=move)
        for j in (-1,1):
            arch([(.14*j,.08,.54),(.29*j,.15,.61),(.51*j,.23,.55),(.68*j,.25,.41)],
                 [.125,.215,.21,.115],'grille',8)
            arch([(.25*j,.116,.823),(.41*j,.177,.818),(.535*j,.21,.752)],
                 [.012,.062,.007],light)
            arch([(.05*j,.25,.7),(.32*j,.43,.717),(.61*j,.53,.57),(.89*j,.45,.27)],
                 [.064,.13,.115,.045])
            arch([(.25*j,-.13,.584),(.55*j,-.068,.546),(.69*j,.006,.44),(.82*j,.1,.235)],
                 [.092,.101,.136,.103])
            arch([(.41*j,-.49,.38),(.568*j,-.08,.42)], [.09,.14],'horn')
            arch([(.022*j,.123,.656),(.1*j,-.193,.598)], [.024,.089],'grille')
            for k in range(3):
                dx=j*(.067+.132*k)
                arch([(dx,-.398,.513-.043*k),(dx,-.58,.51-.037*k),(dx*1.03,-.743-.14*(k==2),.479-.04*k)],
                     [.084,.077,.026],'bone',5)

    def wisp(self,x,y,z,height,r,turn):
        # Cold smoke or glowing embers caught in a slow updraft.
        def p(t,offset):
            return [x+offset*r*math.cos(turn+3*t),y+t*height,z+offset*r*math.sin(turn+3*t)]
        self.tube([p(0,0),p(.26,.64),p(.49,1),p(.72,.72),p(1,1.34)],
                  [.08*r,.48*r,.36*r,.23*r,.012],'aether',5,True)
        self.tube([p(.03,0),p(.28,.334),p(.49,.69),p(.76,.58)],
                  [.05*r,.31*r,.23*r,.003],'spirit',5,True)

    def necropolis(self):
        # Raised inverted ossuary. A tall suspended iron reliquary is visible
        # through a crown of skeletal buttresses, above concentric dark cornices.
        self.column(0,0,8,[(-.24,4.35,'coal'),(.54,4.01,'granite'),(.76,3.8,'iron'),
                          (1.11,4.19,'basalt'),(3.07,5.32,'iron'),(3.81,5.18,'iron'),
                          (3.99,5.42,'granite'),(4.16,5.37,'plum'),(5.04,3.54,'plum'),
                          (6.31,2.52,'coal'),(6.39,2.81,'steel'),(6.54,2.84,'basalt'),
                          (6.77,2.32,'grille'),(6.88,1.97,'grille')],rot=TAU/16)
        for i in range(8):
            a=TAU*(i+.5)/8
            def pos(d,y,k=0):return d*math.cos(a+k),y,d*math.sin(a+k)
            self.tube([pos(5.4,4.14),pos(3.66,5.18),pos(2.62,6.49)],[.18,.175,.1],'iron')
            self.tube([pos(2,6.59),pos(2.55,7.36),pos(2.41,8.35),pos(1.93,8.91),pos(1.8,9.43)],
                      [.29,.229,.173,.086,.009],'horn')
            self.tube([pos(2.53,7.41),pos(2.99,7.97),pos(3.11,8.62)],[.18,.12,.015],'bone')
            self.tube([pos(3.69,.781),pos(5.42,2.343),pos(5.553,3.45),pos(5.72,4.32),pos(6.56,6.382)],
                      [.461,.384,.417,.311,.014],'horn')
            self.tube([pos(5.551,3.41),pos(5.874,2.382),pos(5.942,1.12)],[.334,.231,.009],'bone')
            self.tube([pos(5.56,3.98),pos(6.297,4.63),pos(6.687,5.526)],[.315,.17,.011],'bone')
            self.bar(pos(1.42,6.91),pos(1.33,7.14),.12,'spirit')
        for side in (-1,1):
            for j in range(5):
                self.box(0,-.035,(5.19+j*.39)*side,2.94+.17*j,1.08-.213*j,.416,'granite')
            self.box(0,.82,4.78*side,2.33,2.77,.16,'grille')
            for j in range(-3,4):
                self.box(j*.29,.83,4.89*side,.091,2.54,.15,'iron')
                self.box(j*.29,1.11,4.868*side,.036,.83-.16*abs(j),.13,'aether')
                self.tube([[j*.29,2.26,5*side],[j*.29,1.72+.1*abs(j),5*side]],[.118,.01],'steel',4)
            self.bar([-1.12,2.39,5*side],[1.12,2.39,5*side],.099,'rust')
            self.skull(0,3.86,5.11*side,1.12,side,'spirit')
            for j in (-1,1):
                self.tube([[1.25*j,.54,4.95*side],[1.25*j,2.5,4.95*side],[.94*j,3.14,4.95*side],[0.,3.84,4.95*side]],
                          [.245,.18,.17,.12],'horn')
                # Chipped spires and bent flying buttresses.
                x,z=3.65*j,3.65*side
                self.column(x,z,8,[(-.17,.23,'iron'),(1.1,.64,'horn'),(2.117,.99,'basalt'),
                                   (4.12,.88,'iron'),(4.29,1.11,'granite'),(4.52,1.16,'coal'),
                                   (5.33,.81,'iron'),(5.43,.97,'plum'),(6.48,.46,'plum'),
                                   (7.47,.24,'iron'),(8.15,.089,'horn'),(8.62+.54*j*side,.021,'bone')])
                for k in range(4):
                    f=TAU*k/4
                    def butt(d,h):return x+d*math.cos(f),h,z+d*math.sin(f)
                    self.tube([butt(1.21,.39),butt(1.379,2.4),butt(.91,4.25)],[.009,.276,.239],'iron',5)
                    self.tube([butt(.56,5.4),butt(1.05,6.06),butt(1.27,6.76)],[.201,.13,.012],'horn')
                    self.bar(butt(1.013,4.76),butt(.796,5.23),.083,'aether',5)
                for k in range(4):
                    # Deep side lancets lit from below.
                    u=(.34+.63*k)*j
                    self.box(4.92*side,.87,u,.193,2.54,.43,'grille')
                    self.box(5.044*side,1.15,u,.061,1.42-.27*k,.099,'aether')
                    self.tube([[5.04*side,2.55,u],[5.06*side,3.15,u]],[.153,.016],'iron')
            # Raised stone spine over the shoulders of the crypt.
            self.tube([[3.62*side,4.47,3.58],[3.56*side,5.09,2.2],[3.46*side,5.38,0],
                       [3.56*side,5.09,-2.2],[3.62*side,4.47,-3.58]],[.21,.17,.215,.17,.21],'iron')
        self.pivot=9.55
        self.column(0,0,8,[(7.49,.066,'iron'),(8.32,1.53,'wood'),(8.57,1.61,'rust'),
                           (8.68,1.49,'spirit'),(10.31,1.18,'rust'),(10.56,1.47,'wood'),
                           (11.26,.55,'steel'),(11.62,.31,'spirit'),(13.13,.013,'horn')],True)
        for i in range(8):
            a=TAU*(i/8)
            def loc(d,y):return d*math.cos(a),y,d*math.sin(a)
            self.tube([loc(1.49,8.63),loc(1.41,9.59),loc(1.17,10.48),loc(.54,11.27)],
                      [.238,.21,.195,.11],'wood',6,True)
            self.tube([loc(1.34,10.33),loc(1.54,11.26),loc(1.44,11.89+.44*math.sin(a*2))],
                      [.2,.075,.009],'horn',5,True)
            self.tube([loc(1.279,8.94),loc(1.234,9.6),loc(1.131,10.21)],[.028,.116,.012],'spirit',5,True)
            if i%2==0:
                x,_,z=loc(1.89,0)
                self.wisp(x,9.22,z,1.84,.32,a)

    def tower(self):
        # The flared, stepped reliquary carries a globe of amethyst bound
        # inside an open cage. Broken tusks and ribs support the weight.
        self.column(0,0,8,[(-.29,4.781,'granite'),(.43,4.69,'iron'),(.562,4.769,'rust'),
                           (.719,4.72,'basalt'),(1.387,4.171,'iron'),(1.586,4.27,'plum'),
                           (3.169,3.341,'coal'),(3.369,3.514,'steel'),(3.533,3.548,'basalt'),
                           (4.144,2.961,'wood'),(4.326,3.132,'iron'),(4.54,3.189,'plum'),
                           (6.212,1.643,'rust'),(6.391,1.81,'grille'),(6.584,1.77,'violet'),
                           (6.912,1.895,'iron'),(7.78,2.532,'steel'),(7.917,2.613,'coal'),
                           (8.53,1.91,'rust'),(8.67,1.98,'grille'),(8.93,1.41,'grille')],rot=TAU/16)
        for i in range(8):
            a=TAU*(i+.5)/8
            def pt(d,y,k=0):return [d*math.cos(a+k),y,d*math.sin(a+k)]
            self.tube([pt(4.68,.17),pt(4.588,1.679),pt(3.866,3.291),pt(3.36,4.61),pt(2.07,6.32),pt(1.98,7.53)],
                      [.59,.479,.41,.38,.31,.16],'iron')
            self.tube([pt(4.99,.11),pt(4.736,1.72),pt(4.561,3.17),pt(4.684,4.13),pt(5.217,4.69)],
                      [.36,.304,.23,.144,.012],'horn')
            self.tube([pt(3.86,1.64,.4),pt(3.512,2.262,.4),pt(3.08,3.14,.4)],
                      [.224,.193,.011],'violet')
            self.tube([pt(1.87,5.9),pt(2.31,6.52),pt(2.674,7.56),pt(2.53,8.35)],
                      [.21,.27,.198,.126],'horn')
            self.tube([pt(4.739,.42),pt(4.453,2.305),pt(3.734,3.717),pt(3.2,4.86),pt(2.13,6.386)],
                      [.179,.159,.18,.194,.08],'rust')
            self.tube([pt(4.717,2.01),pt(3.994,2.01,.26),pt(3.72,1.744,.439),pt(4.023,1.97,.567),pt(4.717,2.01,.7854)],
                      [.173,.126,.118,.123,.19],'steel',5)
            if i%4 in (0,3):
                self.tube([pt(2.19,7.68),pt(2.66,8.56),pt(3.02,9.52),pt(2.933,10.718),pt(2.521,11.776),
                           pt(1.94,12.41),pt(1.81,13.16+.45*math.sin(a*2))],
                          [.49,.412,.311,.273,.197,.119,.012],'bone',7)
                self.tube([pt(2.96,9.37),pt(3.51,10.06),pt(3.877,11.217)],
                          [.246,.123,.012],'horn')
                self.tube([pt(2.69,8.61),pt(2.94,9.17),pt(3.091,9.47)],[.508,.437,.412],'rust')
            else:
                self.tube([pt(1.8,8.3),pt(2.39,8.95),pt(2.54,9.66),pt(2.44,10.09)],
                          [.26,.235,.141,.009],'horn')
            self.bar(pt(1.19,8.78),pt(1.24,8.98),.115,'violet')
        for s in (-1,1):
            self.skull(0,4.307,3.192*s,1.193,s,'violet')
            for j in (-1,1):
                self.tube([[.762*j,4.556,s*3.46],[1.556*j,4.919,3.41*s],[2.046*j,5.641,s*3.34]],
                          [.244,.17,.009],'horn')
        self.pivot=11.39
        self.column(0,0,12,[(9.336,.026,'violet'),(9.78,.96,'plum'),(10.522,1.616,'plum'),
                            (11.419,1.839,'violet'),(11.614,1.849,'plum'),(12.394,1.582,'plum'),
                            (13.166,.89,'plum'),(13.553,.379,'plum'),(14.281,.009,'violet')],True)
        for k in range(6):
            def arc(d,y,t):
                a=k*TAU/6+t
                return [d*math.cos(a),y,d*math.sin(a)]
            self.tube([arc(.953,9.72,0),arc(1.627,10.51,.22),arc(1.863,11.419,.08),
                       arc(1.589,12.471,.37),arc(.789,13.219,.52)],
                      [.04,.061,.126,.053,.006],'violet',5,True)
            self.tube([arc(1.967,11.746,0),arc(2.067,12.463,.13),arc(1.941,12.861,.21)],
                      [.016,.124,.006],'plum',5,True)
    def hook(self,x,y,z,direction,links):
        # Interleaved forged oval links, ending in a sharply recurved hook.
        for i in range(links):
            a=.57+(i%2)*math.pi/2
            def point(t):
                return [x+.144*math.cos(a)*math.cos(t),y-.441*i+.287*math.sin(t),z+.144*math.sin(a)*math.cos(t)]
            self.tube([point(k*TAU/8) for k in range(8)],[.055]*8,'steel',4,closed=True)
        yy=y-.44*links
        def tooth(dx,dy):
            return [x+direction*dx,yy+dy,z-.34*dx]
        self.tube([tooth(0,.243),tooth(0,-.23),tooth(-.12,-.84),tooth(.09,-1.272),
                   tooth(.51,-1.366),tooth(.83,-1.078),tooth(.73,-.642),tooth(.54,-.411)],
                  [.12,.162,.126,.159,.138,.119,.086,.009],'steel')
        self.bar(tooth(0,.117),tooth(0,-.148),.207,'rust')
        self.tube([tooth(.78,-.89),tooth(.523,-1.003)],[.085,.009],'rust',4)

    def slaughterhouse(self):
        # Open bone pit and rusted kiln with partially sunken grate.
        self.column(0,0,16,[(-.29,5.259,'granite'),(.37,5.43,'iron'),(.646,5.243,'coal'),
                            (1.149,5.289,'flame'),(1.476,5.43,'iron'),(1.633,5.721,'rust'),
                            (1.763,5.756,'iron'),(2.27,5.819,'steel'),(2.38,5.753,'coal'),
                            (2.43,4.818,'iron'),(1.47,4.106,'flame'),(1.23,4.043,'flesh'),(.511,3.966,'flesh')])
        for i in range(-9,10):
            z=.438*i
            x=math.sqrt(4.404**2-z**2)
            self.bar([-x,.898,z],[x,.898,z],.085,'iron',5)
            if i%2==0:
                self.bar([-x,.663,z],[x,.663,z],.046,'flame',5)
        for k in range(24):
            a=TAU*(k+.5)/24
            def pt(d,y,da=0):return [d*math.cos(a+da),y,d*math.sin(a+da)]
            self.tube([pt(5.42,.299),pt(5.62,1.36),pt(5.957,2.573)],[.33,.291,.211],'iron')
            self.bar(pt(5.914,1.937),pt(6.047,1.937),.163,'rust')
            if k%3!=1:
                self.tube([pt(5.726,2.189),pt(6.107,3.159,.019),pt(5.96,3.99+.54*math.sin(k*2),.065)],
                          [.246,.148,.008],'horn' if k%2 else 'bone')
            if k%6 in (0,1,4,5):
                self.tube([pt(5.244,2.322),pt(4.942,2.902),pt(4.293,3.438),pt(3.9,3.173)],
                          [.196,.164,.124,.009],'bone')
        # Stationary gibbets and chain hooks are hung beneath the cutting ring.
        # The long pintle is braced by four struts bolted to a circular foot.
        self.pivot=7.235
        height=self.pivot
        self.column(0,0,12,[(.303,1.868,'rust'),(1.796,1.516,'iron'),(2.23,1.477,'wood'),
                             (3.16,1.013,'rust'),(3.34,1.107,'wood'),(4.281,.922,'iron'),
                             (4.693,.842,'wood'),(5.766,.7,'iron'),(6.414,.769,'wood'),
                             (8.464,.726,'rust'),(8.749,.911,'iron'),(8.937,.912,'wood'),
                             (9.714,.739,'rust'),(9.912,.764,'iron'),(10.27,.576,'bone'),
                             (11.735,.009,'horn')])
        for k in range(4):
            a=TAU*(.25+k)/4
            def brace(d,h):return [d*math.cos(a),h,d*math.sin(a)]
            self.tube([brace(4.186,1.011),brace(3.553,1.898),brace(.74,4.826)],[.473,.457,.252],'wood')
            self.tube([brace(3.452,2.139),brace(3.238,2.413)],[.479,.483],'steel')
            self.tube([brace(.826,8.85),brace(1.067,9.97),brace(.882,10.912)],[.254,.166,.008],'horn')
        for s in (-1,1):
            self.skull(0,2.626,s*5.538,.974,s,'flame')
            self.skull(.923,2.242,s*5.576,.528,s,'grille')
            self.skull(-1.049,2.329,s*5.434,.544,s,'grille')
            self.skull(0,9.487,.825*s,.768,s,'flame')
            self.bar([0,5.726,0],[0,5.72,4.81*s],.239,'wood')
            self.bar([0,5.729,4.659*s],[2.617*s,5.727,3.894*s],.185,'steel')
            self.hook(.124*s,5.417,4.765*s,s,3)
            self.hook(2.48*s,5.427,3.993*s,s,4)
            self.bar([0,5.695,0],[4.836*s,5.731,0],.202,'wood')
            self.hook(4.614*s,5.413,.103*s,-s,4)
            self.tube([[.743*s,4.063,0],[2.262*s,4.941,0],[4.313*s,5.626,0]],
                      [.263,.204,.143],'rust')
        # Broad horizontal ring with radial hooks and iron-banded spokes.
        def point(r,a,z):return [r*math.cos(a),height+z,-r*math.sin(a)]
        def hoop(r,z,gauge,mat):
            self.tube([point(r,k*TAU/32,z) for k in range(32)],[gauge]*32,mat,7,True,True)
        hoop(3.64,0,.692,'wood')
        for s in [-1,1]:
            hoop(3.322,.638*s,.264,'iron')
            hoop(4.001,.608*s,.231,'rust')
            hoop(3.951,.806*s,.109,'steel')
            self.tube([[0,height+.132*s,0],[0,height+1.052*s,0]],[1.281,1.009],'wood',12,True)
            self.tube([[0,height+1.029*s,0],[0,height+1.299*s,0]],[1.061,.912],'iron',10,True)
        for k in range(16):
            a=TAU*k/16
            def t(rad,dz=0,da=0):return point(rad,a+da,dz)
            self.tube([t(3.706,-.836),t(3.706,.836)],[.271,.271],'iron',6,True)
            self.tube([t(4.183),t(4.873,.23,.043),t(5.514,.52,.106),t(5.882,.94,.238)],
                      [.40,.33,.204,.009],'bone' if k%2 else 'horn',7,True)
            for s in (-1,1):
                self.tube([t(3.624,.83*s),t(3.624,1.121*s)],[.217,.124],'steel',6,True)
                if k%2==0:
                    self.tube([t(.66,.62*s),t(3.47,.62*s)],[.381,.289],'wood',6,True)
                    self.tube([t(2.613,.65*s),t(3.019,.65*s)],[.38,.37],'rust',6,True)
                else:
                    self.tube([t(3.886,.789*s),t(3.373,1.241*s,.069),t(2.873,1.41*s,.179)],
                              [.22,.164,.009],'horn',6,True)




def turn_wheel(out,name,pivot):
    """Use the neutral clip's second bone as an axle. Keep death, dead and attack clips intact."""
    from hdkit.formats import d2r_mesh as mesh
    from hdkit.view.gr2 import sample_curve
    path=out/'hd/character/enemy'/name/'animation/combined.animations'
    g,tree=mesh.load_model(path)
    idle,=[a for a in tree['Animations'] if a['Name']=='neutral']
    duration=7.2
    idle['Duration']=duration
    for track in idle['TrackGroups'][0]['TransformTracks']:
        moving=track['Name']=='sac'
        for key in ('OrientationCurve','PositionCurve','ScaleShearCurve'):
            curve=track[key]['CurveData'].obj
            times=curve['Knots']
            values=[]
            for j,knot in enumerate(times):
                u=j/(len(times)-1)
                knot['Real32']=duration*u
                angle=math.pi*u if moving else 0
                if key=='OrientationCurve':
                    values.extend((0.,math.sin(angle),0.,math.cos(angle)))
                elif key=='PositionCurve':
                    values.extend((0.,pivot if moving else 0.,0.))
                else:
                    values.extend(np.eye(3).ravel())
            assert len(values)==len(curve['Controls'])
            for item,value in zip(curve['Controls'],values):
                item['Real32']=float(value)
    mesh.write_model(g,tree,path)
    idle,=[a for a in mesh.load_model(path)[1]['Animations'] if a['Name']=='neutral']
    track=idle['TrackGroups'][0]['TransformTracks'][1]
    for u in np.linspace(0,1,25):
        q=sample_curve(track['OrientationCurve'],duration*u,4)
        assert np.allclose(q,[0.,math.sin(math.pi*u),0.,math.cos(math.pi*u)],atol=1e-4)
        p=sample_curve(track['PositionCurve'],duration*u,3)
        assert np.allclose(p,[0.,pivot,0.])


def sculpt(root,out,names):
    for file in ('hd/model_lod_desc.bin','hd/model_lod_desc.json'):
        (out/file).parent.mkdir(parents=True,exist_ok=True)
        shutil.copyfile(root/file,out/file)
    maps=atlas(root,out)
    for name,build in zip(names,(Mason.necropolis,Mason.tower,Mason.slaughterhouse)):
        m=Mason()
        build(m)
        pts=np.asarray(m.p)
        normals=np.asarray(m.n)
        moving=np.asarray(m.moving)
        assert np.isfinite(pts).all() and np.isfinite(normals).all()
        assert len(pts)<65536 and len(m.tri)*3<65536 and moving.any() and not moving.all()
        low,high=pts.min(axis=0),pts.max(axis=0)
        if name=='ws_slaughter':
            radius=np.linalg.norm(pts[moving][:,[0,2]],axis=1).max()
            low[[0,2]]=np.minimum(low[[0,2]],-radius)
            high[[0,2]]=np.maximum(high[[0,2]],radius)
        bounds=([float(v)-1 for v in low],[float(v)+1 for v in high])
        print(name,len(pts),'vertices')
        emit(root,out,name,pts,normals,m.uv,m.tri,moving,m.pivot,maps,bounds)
        if name=='ws_slaughter':
            turn_wheel(out,name,m.pivot)
        # Rebuild changed bounds on a repeated bake into a tree which already
        # contains an older version of the same two-bone actor.
        from hdkit.formats import model_lod_desc as lod
        bin_path=out/'hd/model_lod_desc.bin'
        raw=bin_path.read_bytes()
        asset='data/hd/character/enemy/'+name+'/torso.model'
        rec=lod.records(raw,asset)
        if not np.allclose(rec['bounds'],bounds):
            rec['bounds']=bounds
            rec['lods'][0]['meshes'][0]['bounds']=bounds
            bin_path.write_bytes(lod.add_own(raw,{asset:rec}))
