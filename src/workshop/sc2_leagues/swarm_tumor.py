"""Two-bone breathing creep tumor. Use the existing Workshop skeletal container."""
import json,sys,math
from pathlib import Path
import numpy as np
root,out,tools=map(Path,sys.argv[1:])
sys.path.insert(0,str(tools))
from swarm_rig import emit
P=[];N=[];UV=[];T=[]
# Small material islands in the shared atlas, in 256px reference coordinates.
palette={k:(u,130,u+4,134) for k,u in [('shell',12),('vein',60),('bone',112),('eye',162),('black',214)]}
def shell(rows,sides,angle=0):
 # Horizontal elliptical sections (height, radial centre, depth, width, finish to next section).
 def ring(row):
  y,c,r,w,_=row
  a=np.arange(sides)*math.tau/sides
  x,z=c+r*np.cos(a),w*np.sin(a)
  return np.stack((x*math.cos(angle)-z*math.sin(angle),np.full(sides,y),z*math.cos(angle)+x*math.sin(angle)),axis=1)
 for lo,hi in zip(rows,rows[1:]):
  l,h=ring(lo),ring(hi)
  u,v,r,b=np.array(palette[lo[-1]])/256
  for i in range(sides):
   j=(i+1)%sides
   a,d,e,f=l[i],h[i],h[j],l[j]
   n=np.cross(e-a,f-d);n/=np.linalg.norm(n)
   k=len(P);P.extend([a,d,e,f]);N.extend([n]*4)
   UV.extend([(u,b),(u,v),(r,v),(r,b)])
   T.extend([(k,k+1,k+2),(k,k+2,k+3)])
def turn(rows,sides=32):
 shell([(y,0,r,r,m) for y,r,m in rows],sides)
turn([(-.2,3.8,'black'),(.22,3.3,'shell'),(.64,2.5,'vein'),(1.2,1.8,'shell'),(1.4,.05,'shell')])
for i in range(13):
 a=i*math.tau/13
 w=3.1+.73*math.sin(5*a)
 shell([(0,w,.95,.41,'vein'),(.32,w-.5,.82,.39,'shell'),(.68,2.4,.73,.51,'shell'),(1.18,1.9,.45,.28,'bone'),(2.4+.5*math.sin(i),2.22,.04,.03,'bone')],9,a)
head_start=len(P);H=1.5
turn([(.6,1.4,'shell'),(1.2,2,'vein'),(2.1,1.91,'shell'),(2.55,1.67,'vein'),(2.9,1.22,'eye'),(3.2,.7,'eye'),(3.31,.03,'eye')])
for i in range(9):
 a=i*math.tau/9
 shell([(1,1.4,.65,.56,'vein'),(1.9,1.71,.56,.58,'shell'),(2.46,1.49,.62,.48,'vein'),(2.96,1.15,.42,.3,'bone'),(3.3,.89,.02,.02,'bone')],10,a)
 shell([(2,1.82,.33,.31,'eye'),(2.4,1.95,.31,.26,'eye'),(2.63,1.83,.03,.03,'eye')],10,a)
P=np.asarray(P)*.95
N=np.asarray(N)
assert np.isfinite(N).all() and len(P)<65536
emit(root,out,'ws_growth',P,N,UV,T,np.arange(len(P))>=head_start,H*.95,
     {'AlbedoTexture':'data/hd/env/model/workshop/swarm_glands.texture'},([-4.5,0.,-4.5],[4.5,7.,4.5]))
