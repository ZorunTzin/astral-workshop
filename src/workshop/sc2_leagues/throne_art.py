"""Original Throne loot and storm glyphs in the Council's metalwork palette."""
import cv2
import numpy as np
from council_art import (Forge, N, X, Y, S, black, steel, bronze, iron, oval,
                         polygon, mirror, ring, ngon, mottle, grain)

ice=(62,223,255)
silver=(175,204,217)
shade=(46,62,90)
gold=(222,162,70)


def twins(f,path,color,depth=1.5):
    for sign in (-1,1):
        f.emboss(polygon(*[(50+(x-50)*sign,y) for x,y in path]),color,depth,True)


def skull(f,y,scale):
    def draw(pts,c,b):
        f.emboss(mirror(*[(50+x*scale,y+v*scale) for x,v in pts]),c,scale*b,True)
    draw([(0,-17),(-10,-15),(-16,-9),(-16,-2),(-13,6),(-16,10),(-9,12),
          (-7,18),(0,19)],silver,2.1)
    draw([(0,-15),(-9,-12),(-12,-6),(-2,-2),(0,4)],steel,1)
    for s in (-1,1):
        dx=50+s*8*scale
        def eye(pts,c): f.emboss(polygon(*[(50+s*x*scale,y+v*scale) for x,v in pts]),c,.65)
        eye([(2,1),(14,-4),(13,3),(7,6),(4,5)],black)
        eye([(4,2),(12,-1),(10,3),(6,4)],ice)
        f.glow(dx,y+scale,4.7*scale,ice,1.3)
        f.glow(dx,y+scale,1.8*scale,(255,255,255),1)
    draw([(0,3),(-3,10),(0,9)],black,1)
    for k in range(-2,3):
        x=50+k*3*scale
        f.emboss(polygon((x-1.25*scale,y+11*scale),(x+1.25*scale,y+11*scale),
                         (x+.8*scale,y+(19-abs(k))*scale),(x-.8*scale,y+(19-abs(k))*scale)),silver,.55)


def soul():
    f=Forge()
    f.glow(50,53,35,(14,107,225),.72)
    # Thin, wavering wisps with white hot cores around a suspended mask.
    for i,phase in enumerate([0,2,4,5,7,9]):
        v=(Y-4-i*2)/82
        x=50+(i-2.5)*11*np.maximum(0,np.sin(np.pi*v.clip(0,1)))**.45+12*np.sin(v*10+phase)*np.clip(1-v,0,1)
        w=(np.maximum(0,np.sin(v*np.pi))**.6)*(2+1.6*np.cos(phase+v*9))
        q=np.exp(-((X-x)/(.5+2*w))**2)*((v>0)&(v<1))*np.minimum(1,w*3)
        f.rgb+=np.stack([q**5*91,q*163,q*225],axis=2)
        f.alpha=np.maximum(f.alpha,q)
    f.emboss(mirror((50,96),(32,76),(22,49),(39,64),(50,75)),steel,2.5,True)
    twins(f,[(26,43),(26,60),(32,77),(18,64),(11,45),(12,33),(15,49)],silver)
    twins(f,[(20,66),(32,70),(48,90),(27,81)],bronze)
    f.gem(50,79,6,9,ice)
    skull(f,49,1.21)
    f.glow(50,28,16,ice,.7)
    f.glint(47,22,10)
    return f


def crown():
    f=Forge()
    f.emboss(oval(50,50,37,18),bronze,2.1,True)
    f.emboss(oval(50,50,34,15),black,1)
    f.emboss(mirror((50,84),(30,80),(14,68),(9,37),(24,49),(50,54)),shade,3,True)
    twins(f,[(8,70),(5,47),(1,29),(12,38),(23,57),(21,73)],steel,2.4)
    twins(f,[(24,80),(13,53),(18,39),(19,13),(33,33),(35,53),(41,72)],silver,3)
    twins(f,[(25,68),(19,50),(23,30),(30,45),(29,60)],shade,1.3)
    twins(f,[(29,65),(32,36),(38,21),(43,41),(46,57)],gold)
    f.emboss(mirror((50,4),(40,32),(36,52),(50,64)),silver,2.8,True)
    f.emboss(mirror((50,11),(45,38),(50,49)),bronze,1.6)
    f.gem(50,35,3.8,12,ice)
    f.glow(50,36,13,ice,.61)
    for s in (-1,1):
        f.gem(50+s*25,48,3.2,9,ice)
        f.glow(50+s*25,48,7.5,ice,.72)
    f.emboss(mirror((50,90),(25,81),(10,69),(5,60),(32,70),(50,66)),gold,2.2,True)
    f.emboss(mirror((50,80),(21,73),(9,56),(26,65),(50,58)),steel,2)
    twins(f,[(14,49),(28,57),(37,57),(42,71),(22,61)],silver)
    for s in (-1,1):
        f.gem(50+s*23,69,4.4,5.6,(189,14,28))
        f.glow(50+s*23,69,8,(240,14,33),.68)
    skull(f,63,1.13)
    f.glint(50,28,7)
    f.glint(14,61,6)
    return f


def storm():
    f=Forge()
    f.alpha[:]=1
    radius=np.hypot(X-50,(Y-54)*1.12)/50
    a=np.arctan2(Y-54,X-50)
    # A perspective spiral with tapered turbulent streamers.
    ribs=5*a+11*radius+np.sin(2*a+radius*7)*1.8
    cloud=.08*mottle+.4*np.sin(ribs*.8)+np.cos(8*a-radius*19)*.13
    falloff=np.exp(-((radius-.61)/.41)**2)
    flare=np.exp(-((np.sin(ribs+.93+cloud*.5)*7)**2))*.67
    light=(.48+cloud*.45+flare+.36*np.cos(ribs*1.1))*falloff
    f.rgb[:]=np.stack([9+165*np.maximum(0,light)**3,20+182*light,48+242*light],axis=2)
    for i in range(6):
        theta=i*np.pi/3+.26
        for sign in (-1,1):
            q=np.array([[0,1],[4,21],[14,27],[14,30],[3,25],[0,41]],dtype=float)
            q[:,0]*=sign
            p=q@np.array([[np.cos(theta),np.sin(theta)],[-np.sin(theta),np.cos(theta)]])
            f.emboss(polygon(*(p+[50,53])),silver,.85)
        f.glow(50-24*np.sin(theta),53+24*np.cos(theta),6,ice,.78)
    f.glow(50,53,24,ice,.85)
    f.glow(50,53,9,(255,255,255),1.2)
    f.glint(50,53,26)
    for angle in (.35,1.7,2.95,4,5.6):
        f.glint(50+37*np.cos(angle),53+35*np.sin(angle),7.2)
    # Keep the gold bevel distinct against the cold centre.
    for t,col in [(1,black),(2,bronze),(2.8,shade)]:
        f.emboss((np.minimum.reduce([X,Y,100-X,100-Y])<t).astype('uint8'),col,.56)
    for x in (4,96):
        for y in (4,96):
            f.emboss(ngon(x,y,4.9,4),gold,1.2)
            f.gem(x,y,1.4,1.4,ice)
    return f


def create():
    return dict(soul=soul().output(N),crown=crown().output(N),storm=storm().output(N))
