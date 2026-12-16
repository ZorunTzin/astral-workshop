"""Procedural inventory meshes, jewels and embossed dark metal for the Council.
All six silhouettes are drawn in a 100x100 design space and shaded at 4x.
"""
from math import sin, cos, pi, sqrt
import cv2
import numpy as np

N = 392
S = N / 100
Y, X = (np.indices((N, N), dtype=np.float32)+0.5)/S
rng = np.random.default_rng(832)
grain = rng.standard_normal((N,N), dtype=np.float32)
mottle = cv2.GaussianBlur(grain, (0,0), 2.8) * 7
steel = (123,162,210)
bronze = (215,155,75)
iron = (71,83,115)
bone = (217,204,165)
blue = (49,179,255)
red = (255,35,34)
green = (85,239,94)
purple = (169,98,255)
black = (21,22,32)
square = np.zeros((N,N), np.uint8)


def polygon(*pts):
    mask = square.copy()
    cv2.fillPoly(mask, [np.rint(np.array(pts)*S).astype('int32')], 1)
    return mask


def mirror(*pts):
    return polygon(*pts, *((100-x,y) for x,y in reversed(pts)))


def oval(x,y,r,b=None):
    if b is None:
        b = r
    return (((X-x)/r)**2+((Y-y)/b)**2<=1).astype(np.uint8)


def ring(x,y,r,w):
    return oval(x,y,r)-oval(x,y,r-w)


def ngon(x,y,r,sides,phase=0):
    return polygon(*[(x+r*cos(a), y+r*sin(a)) for a in
                     [phase+2*pi*i/sides for i in range(sides)]])


class Forge:
    def __init__(self):
        self.rgb = np.zeros((N,N,3), np.float32)
        self.alpha = np.zeros_like(grain)

    def put(self, mask, rgb):
        self.rgb[mask] = np.broadcast_to(rgb, self.rgb.shape)[mask]
        self.alpha[mask] = 1

    def emboss(self, mask, color=steel, bevel=1.6, pattern=False):
        if not mask.any():
            return
        d = cv2.distanceTransform(mask, cv2.DIST_L2, 5)/S
        h = np.minimum(d, bevel) + np.minimum(d*.25,1.1) + .05*mottle
        if pattern:
            h -= .24*np.exp(-((d-2.95)/.30)**2)
        h = cv2.GaussianBlur(h,(0,0),.9)
        v,u = np.gradient(h*S)
        norm = np.sqrt(1+u*u+v*v)
        diffuse = (.52*u+.73*v+.46)/norm
        specular = ((.32*u+.54*v+.78)/norm).clip(0,1)**17
        bounce = ((-.48*u-.75*v+.45)/norm).clip(0,1)**6
        occ = np.clip(d/.55,.14,1)
        power = (.24+.65*np.maximum(diffuse,0)+.07*mottle+.07*grain)*occ
        gloss = np.array([247,241,221],np.float32)*specular[...,None]
        gloss += np.array([68,113,179],np.float32)*bounce[...,None]
        self.put(mask>0, power[...,None]*np.array(color,np.float32)+gloss)

    def glow(self,x,y,size,color,amount=.65):
        distance=((X-x)**2+(Y-y)**2)**.5/size
        light=np.exp(-distance**2*1.9)*amount
        self.rgb += light[...,None]*np.array(color,np.float32)
        self.alpha=np.maximum(self.alpha,light.clip(0,1))

    def glint(self,x,y,r):
        dx,dy=abs(X-x),abs(Y-y)
        shafts=np.exp(-dx*3.1-dy/r*2)+np.exp(-dy*3-dx/r*2)
        self.rgb += shafts[...,None]*np.array([240,249,255],np.float32)
        self.alpha=np.maximum(self.alpha,shafts.clip(0,1))

    def gem(self,x,y,rx,ry,c,faceted=True):
        u,v=(X-x)/rx,(Y-y)/ry
        angle=np.arctan2(v,u)
        d=np.hypot(u,v)
        if faceted:
            sides=6 if ry>2*rx else 8
            offset=(pi/2)% (2*pi/sides)
            edge=(angle-offset)%(2*pi/sides)-pi/sides
            d=d*np.cos(edge)/cos(pi/sides)
            cut=np.sin(5.3*np.floor((angle+pi/8)/(pi/4)))
            cut=np.where(d<.58, .14*np.sin(9*angle+12*d),cut)
        else:
            cut=.23*np.sin(5*angle+8*d+.4*mottle)
        rim=np.exp(-((d-.93)*27)**2)
        lumen=np.exp(-6*((v-.49)**2+(u-.24)**2))
        lit=np.exp(-17*((u+.36)**2+(v+.48)**2))
        shine=np.exp(-130*((u+.36)**2+(v+.48)**2))
        power=.31+.40*d-.19*v+.27*cut+.31*rim+1.23*lumen+.06*mottle+.6*lit
        rgb=np.array(c,np.float32)*power[...,None]
        rgb+=(.52*lit+shine+.18*lumen+.17*rim)[...,None]*255
        self.put(d<1,rgb)
        self.glow(x,y,rx*1.45,c,.20)
        if rx>4:
            self.glint(x-.36*rx,y-.48*ry,rx*.41)

    def output(self,dim):
        alpha=cv2.resize(self.alpha,(dim,dim),interpolation=cv2.INTER_AREA)
        data=cv2.resize(self.rgb.clip(0,255)*self.alpha[...,None],(dim,dim),interpolation=cv2.INTER_AREA)
        return np.dstack((data/np.maximum(alpha[...,None],.001),alpha*255)).clip(0,255).astype(np.uint8)


def orb(f):
    f.emboss(oval(50,49,35),iron,3)
    f.emboss(ring(50,49,35,5),bronze,1.7)
    f.gem(50,49,30,30,blue,False)
    u,v=(X-50)/30,(Y-49)/30
    d=np.hypot(u,v)
    angle=np.arctan2(v,u)
    energy=np.sin(4*angle+11*d+.23*mottle)
    for n in (1,2,3):
        streams=np.exp(-((d-.12*n-.28-.055*energy)/.021)**2)
        f.rgb+=(streams*(d<.94))[...,None]*np.array([134,215,253])
    f.glow(50,49,17,blue,.96)
    f.glint(50,49,13)
    # Triple metal talons leave the luminous core unobstructed.
    for sign in (-1,1):
        for path in [
                ((5,29),(18,37),(24,57),(36,72),(30,80),(18,66),(12,44)),
                ((11,11),(30,26),(24,29),(17,42),(14,27)),
                ((8,84),(28,61),(27,70),(41,75),(56,74),(49,89),(31,80)),
                ((18,39),(36,18),(45,15),(35,25))]:
            f.emboss(polygon(*[(50+(x-50)*sign,y) for x,y in path]),steel,1.42,True)
        x=50-sign*33
        f.emboss(ngon(x,49,6,6),bronze,1)
        f.gem(x,49,3,3,blue)
    for y,sign in [(15,-1),(83,1)]:
        f.emboss(mirror((50,y+sign*13),(39,y),(47,y-sign*6),(50,y-sign*13)),bronze,2)
        f.gem(50,y,5,7,blue)


def blood(f):
    f.emboss(mirror((50,8),(19,34),(24,60),(50,96)),iron,4,True)
    f.emboss(mirror((50,10),(25,33),(28,62),(50,91)),bronze,3,True)
    f.gem(50,47,19,30,red)
    for sign in (-1,1):
        for i in range(3):
            off=16*i
            path=((8+4*i,9+off),(31,31+off),(37,46+off),(24+2*i,39+off),(16+3*i,29+off))
            f.emboss(polygon(*[(50+(x-50)*sign,y) for x,y in path]),steel,2.1,True)
        for i in range(3):
            f.emboss(oval(50-sign*22,34+i*15,2.8),bronze,1.6)
    f.emboss(mirror((50,95),(32,64),(44,69),(50,60)),bronze,2)
    f.gem(50,75,3,6,red)
    f.glow(50,43,17,red,.48)


def shell(f):
    for sign in (-1,1):
        def flank(*coords):
            return polygon(*[(50+(x-50)*sign,y) for x,y in coords])
        for i in range(3):
            off=i*17
            f.emboss(flank((5+4*i,18+off),(23,29+off),(40,28+off),(43,44+off),(19+3*i,41+off)),
                     (97,82,168),3,True)
        f.emboss(flank((26,4),(30,22),(49,28),(45,41),(21,33),(18,19)),bronze,2)
        f.emboss(flank((45,54),(27,65),(32,86),(46,94),(40,77),(47,71)),bone,2.6)
    f.emboss(mirror((50,19),(23,39),(30,65),(50,86)),(111,81,161),4,True)
    f.emboss(mirror((50,11),(38,32),(36,57),(50,79)),bronze,2)
    f.gem(50,44,10,20,green)
    for y in (41,52,63):
        f.emboss(mirror((31,y-3),(26,y),(28,y+4),(50,y+12)),iron,1.2)
    for sign in (-1,1):
        f.gem(50+13*sign,48,3,4,green)
    f.glow(50,44,18,green,.56)


def shard(f):
    for sign in (-1,1):
        for i in range(2):
            ox=sign*(i+1)*12
            path=polygon((50+ox*1.6,10+17*i),(39+ox,44+i*4),(44+ox*.42,82),(60+ox,52))
            f.emboss(path,steel,4,True)
    f.emboss(mirror((50,5),(30,43),(50,95)),steel,3)
    f.gem(50,48,16,40,blue)
    for i in [0,1]:
        f.emboss(mirror((50,81+i*11),(18,60+i*9),(26,74+i*6),(50,94)),bronze,1.8)
    f.emboss(ngon(50,78,12,4),steel,2.1)
    f.gem(50,78,5,6,blue)
    f.glow(50,48,14,blue,.43)
    f.glint(50,48,10)


def key(f):
    # Local shaft coordinates, diagonal for the one-slot inventory footprint.
    def k(x,y):
        return 73+.88*(x-y)/sqrt(2),27+.88*(x+y)/sqrt(2)
    def plate(path,c,b=1.9):
        f.emboss(polygon(*[k(x,y) for x,y in path]),c,b,True)
    plate([(-5,12),(5,12),(5,87),(-5,87)],bronze)
    plate([(-2,25),(2,25),(2,84),(-2,84)],iron,1)
    plate([(4,56),(22,56),(22,64),(14,64),(14,71),(22,71),(22,83),(4,83)],bronze)
    plate([(4,62),(9,62),(9,77),(4,77)],iron,1)
    for y in [23,29,53,84]:
        plate([(-8,y-2),(8,y-2),(8,y+2),(-8,y+2)],steel,1)
    f.emboss(ngon(73,27,24,8),bronze,2.25,True)
    f.emboss(ring(73,27,18,7),steel,1.7)
    for a,c in zip([0,2*pi/3,4*pi/3],[red,green,blue]):
        x=73+17*cos(a)
        y=27+17*sin(a)
        f.emboss(oval(x,y,6),bronze,1.2)
        f.gem(x,y,4.7,4.7,c)
    f.gem(73,27,9,9,blue)
    f.glint(73,27,7)
    for y in range(35,51,5):
        f.gem(*k(0,y),1.6,1.6,blue)


def scourge(f):
    f.emboss(ngon(50,52,43,8,pi/8),iron,3,True)
    f.emboss(ring(50,51,39,7),bronze,1.9,True)
    for i in range(18):
        x,y=50+35*cos(2*pi*i/18),51+35*sin(2*pi*i/18)
        f.emboss(oval(x,y,2.1),steel,1.65)
    f.emboss(mirror((50,24),(26,30),(25,54),(29,65),(38,66),(40,79),(50,83)),bone,5,True)
    f.emboss(mirror((50,55),(45,66),(50,64)),black,1.3)
    for sign in (-1,1):
        def flank(*coords):
            return polygon(*[(50+(x-50)*sign,y) for x,y in coords])
        f.emboss(flank((29,41),(47,50),(42,58),(31,57)),black,1.2)
        f.gem(50-sign*12,52,4.1,3,blue)
        f.glow(50-sign*12,52,10,blue,1.2)
        f.glint(50-sign*12,52,5)
        f.emboss(flank((12,10),(36,33),(46,37),(45,47),(24,39)),steel,2.5,True)
        f.emboss(flank((6,46),(26,63),(35,71),(32,80),(19,71)),bronze)
    for x in range(40,61,4):
        f.emboss(oval(x,74-abs(x-50)*.23,1.92,5.25),bone,1.4)
    f.emboss(mirror((50,3),(40,25),(29,13),(33,34),(50,44)),bronze,1.9)
    f.gem(50,27,6.6,11,blue)
    f.emboss(ngon(50,89,8,4),steel,1.25)
    f.gem(50,89,4,5,purple)


def sprites():
    for design in (orb,blood,shell,shard,key,scourge):
        f=Forge()
        design(f)
        yield tuple(f.output(size).tobytes() for size in (98,49))


if __name__ == '__main__':
    # Optional review contact sheet, separate from the .sprite exporter.
    import sys
    canvas=np.zeros((420,612,3),np.uint8)
    canvas[:]=(22,15,12)
    for i,design in enumerate((orb,blood,shell,shard,key,scourge)):
        f=Forge()
        design(f)
        h,x,y=196,6+(i%3)*202,10+i//3*204
        frame=f.output(h)
        a=frame[:,:,3:]/255
        section=canvas[y:y+h,x:x+h]
        section[:]=section*(1-a)+frame[:,:,2::-1]*a
    cv2.imwrite(sys.argv[1],canvas)
