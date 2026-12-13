"""Native incubation disguise. A ribbed sac grows out of a skirt of rooted chitin."""
import json
import numpy as np
from scipy.interpolate import PchipInterpolator
from scipy.ndimage import gaussian_filter
from scipy.spatial import cKDTree

def atlas():
 # Four strips, each with a matching relief and surface finish.
 rng=np.random.default_rng(392)
 y,x=np.mgrid[:512,:512]/512
 def noise(s):
  z=gaussian_filter(rng.normal(size=x.shape),s,mode='wrap')
  return z/z.std()
 grain,whorls,cloud=noise(.85),noise(4),noise(15)
 warp=x+.014*cloud+.004*whorls
 dist=cKDTree(rng.random((165,2)),boxsize=1).query(np.stack((warp%1,(y+.01*whorls)%1),axis=-1),2)[0]
 web=np.exp(-210*(dist[:,:,1]-dist[:,:,0]))
 fiber=np.sin(350*warp+27*y+whorls)**6
 rib=(.5+.5*np.cos(145*y+9*x+cloud))**5
 mist=cloud*8+grain*3+whorls*4
 bright=(np.sin(np.pi*y)**.8)*(.74+.26*np.cos(12*np.pi*x))
 rgb=np.stack([82+106*bright-62*web,19+52*bright-39*web,60+71*bright-42*web],axis=-1)+mist[:,:,None]
 height=.6*web+.17*fiber+.1*whorls+.06*grain
 # Dark segmented plates, tips of horn and luminous green lymph.
 for lo,hi,base,shade in [
   (.5,.75,[69,31,86],mist+rib*26+fiber*9-26*(1-y)),
   (.75,.875,[237,190,154],mist+fiber*18-172*(1-y)**1.5),
   (.875,1,[143,223,56],mist+web*36+fiber*20)]:
  part=(x>=lo)&(x<hi)
  rgb[part]=base+shade[part,None]
  height[part]=(.38*rib+.14*fiber+.05*grain)[part]
 dy,dx=np.gradient(height)
 normal=np.stack([-dx,-dy,np.ones_like(dx)*.63],axis=-1)
 normal=127.5+127.5*normal/np.linalg.norm(normal,axis=-1,keepdims=True)
 orm=np.stack([226+whorls*9,85+grain*6+54*(x>.5)-60*(x>.875),x*0],axis=-1)
 return {k:np.clip(a,0,255).astype('uint8') for k,a in [('AlbedoTexture',rgb),('NormalTexture',normal),('ORMTexture',orm)]}

def cocoon():
 P=[];N=[];UV=[];T=[]
 strips={'skin':(.01,.49),'shell':(.516,.735),'horn':(.765,.86),'sap':(.89,.99)}
 def sweep(mat,profile,angle=0,twist=0,sides=12,steps=14):
  # Each section describes altitude, distance from axis and two half-widths.
  t=np.linspace(0,1,steps)[:,None]
  h,r,d,w=PchipInterpolator(np.linspace(0,1,len(profile)),profile)(t[:,0]).T[:,:,None]
  a=angle+twist*t
  theta=np.linspace(0,2*np.pi,sides+1)[None,:]
  along=r+d*np.cos(theta)
  across=w*np.sin(theta)
  verts=np.stack((along*np.cos(a)-across*np.sin(a),h+theta*0,along*np.sin(a)+across*np.cos(a)),axis=2)
  dt=np.gradient(verts,axis=0)
  ds=np.gradient(verts,axis=1)
  ds[:,0]=ds[:,-1]=(verts[:,1]-verts[:,-2])*.5
  normal=np.cross(dt,ds)
  normal/=np.linalg.norm(normal,axis=2,keepdims=True)
  k=len(P);P.extend(verts.reshape(-1,3));N.extend(normal.reshape(-1,3))
  u0,u1=strips[mat]
  UV.extend(np.stack((u0+(u1-u0)*theta/(2*np.pi)+0*t,.03+.94*t+theta*0),axis=2).reshape(-1,2))
  for i in range(steps-1):
   for j in range(sides):
    v=k+i*(sides+1)+j
    T.extend([(v,v+sides+1,v+sides+2),(v,v+sides+2,v+1)])
 sweep('skin',[(y,0,r,r) for y,r in [(-.2,1.8),(.55,2.4),(2,3.05),(4,3.32),(5.5,3.19),
       (7.4,2.63),(9.1,1.76),(10.1,.94),(10.45,.025)]],sides=48,steps=38)
 for i in range(6):
  a=i*np.pi/3
  # The ribs twist towards one another, closing over the soft part of the sac.
  sweep('shell',[(-.25,2.7,.98,1.31),(1.2,2.86,.8,1.28),(2.4,3.09,.52,.85),
    (4,3.25,.39,.45),(5.8,3.02,.37,.31),(7.7,2.41,.4,.45),
    (9.1,1.64,.52,.6),(10.15,.84,.44,.49),(10.63,.02,.22,.21)],a,.88,16,30)
  sweep('horn',[(8.35,2.02,.34,.3),(9.45,1.94,.39,.34),(10.38,1.91,.28,.21),
    (11.24,1.52,.14,.12),(11.77+.34*(i%2),.81,.016,.018)],a+.68,.21)
  sweep('shell',[(-.22,5.55,.6,.35),(.22,4.76,.99,.67),(.91,3.96,.79,.78),
    (1.72,3.42,.51,.73),(2.95,3.28,.21,.23),(3.75,3.34,.04,.06)],a+.42,.34)
  sweep('horn',[(.67,4.31,.45,.48),(1.23,4.48,.46,.41),(2.2,4.55,.3,.26),
    (3.15+.45*(i%2),4.12,.02,.02)],a+.53,.12)
  # Paired carapace vanes run up the flanks, framing a central lymph channel.
  for sign in (-1,1):
   sweep('shell',[(.55,2.61,.64,.76),(1.7,3.14,.55,.63),(3,3.39,.45,.46),
     (4.6,3.4,.28,.27),(5.9,3.12,.14,.13),(6.9,2.75,.035,.03)],a+.18+sign*.2,.36+sign*.21)
  # Fine violet filaments run obliquely over the red membrane.
  for j in range(3):
   y=3.0+j*1.25
   thread=[]
   for f in np.linspace(0,1,11):
    v=y+1.9*f+.12*np.sin(f*6+j)
    radius=np.interp(v,[3,4,5.5,7.4,8.4],[3.25,3.32,3.19,2.63,2.2])
    w=.047+.12*(2*f-1)**2
    thread.append((v,radius+.036,w,w*1.26))
   sweep('shell',thread,a+.25+j*.09,1.14,8,16)
  sweep('sap',[(2.15,3.4,.05,.05),(3.1,3.58,.19,.19),(4.13,3.6,.18,.16),
    (5.8,3.32,.085,.085),(6.44,3.19,.02,.02)],a+.22,.31,10)
  for j in range(3):
   y=6.9+.52*j
   size=.19-.034*j
   sweep('sap',[(y-size,3.00-.18*j,.025,.02),(y,3.00-.18*j,size,size),
     (y+size,3.00-.18*j,.02,.02)],a+.565+.04*j,0,8,7)
 P,N,UV,T=map(np.asarray,(P,N,UV,T))
 assert np.isfinite(N).all() and len(P)<65536
 return P,N,UV,T

def build_cocoon(root,out):
 from swarm_rig import emit
 from hdkit.formats import d2r_texture as tx
 P,N,UV,T=cocoon()
 cachefile=out/'hd/texture_desc_cache.json'
 cache=json.loads(cachefile.read_bytes())
 maps={}
 for usage,rgb in atlas().items():
  path='hd/character/enemy/ws_cocoon/textures/'+usage.lower()+'.texture'
  f=out/path;f.parent.mkdir(exist_ok=True,parents=True)
  tx.write_rgba(f,np.dstack([rgb,np.full(rgb.shape[:2],255,np.uint8)]),7)
  fmt,w,h,mips=tx.read_texture(f)
  record=next(t.copy() for t in cache if t['filename'].endswith('/swarm_glands.texture'))
  maps[usage]='data/'+path
  record.update(filename=maps[usage],width=w,height=h,format=fmt,levels=len(mips))
  cache[:]=[t for t in cache if t['filename']!=maps[usage]]
  cache.append(record)
 cachefile.write_text(json.dumps(cache,separators=(',',':')))
 # Smooth skin weights keep the base still, including during attacks and hit reactions.
 s=np.clip((P[:,1]-.7)/3.2,0,1)
 emit(root,out,'ws_cocoon',P,N,UV,T,s*s*(3-2*s),4.4,maps,([-6.5,-.4,-6.5],[6.5,13,6.5]))
