"""Seamless, procedurally grown tissue, shell ridges and chitin icons."""
import json,struct,math,sys,os,subprocess
from pathlib import Path
import numpy as np
from scipy.ndimage import gaussian_filter
from scipy.spatial import cKDTree
here=Path(__file__).resolve().parent
kit=Path(os.environ.get('WORKSHOP_HDKIT',str(here.parents[2]/'build/ultralisk/tools/d2rAI-toolkit')))
sys.path.insert(0,str(kit))
from hdkit.formats import d2r_mesh as mesh,model_lod_desc as lod,d2r_texture as tx
def icons(root,out):
 from PIL import Image,ImageOps
 def pixels(kind,w,h):
  im=Image.open(here/('swarm_'+kind+'.png')).convert('RGBA')
  return np.array(ImageOps.pad(im,(w,h),method=Image.Resampling.LANCZOS,color=(0,0,0,0)))
 for suffix in ['.sprite','.lowend.sprite']:
  path='hd/global/ui/spells/submenu/skillicon'+suffix
  raw=bytearray((root/path).read_bytes());v,fw,w,h,_,n=struct.unpack_from('<HH4I',raw,4)
  assert n==62 and len(raw)==40+w*h*4
  view=np.frombuffer(raw,np.uint8,offset=40).reshape(h,w,4)
  for f,t in [(54,1),(55,.57)]:
   slot=view[:,f*(w//n):f*(w//n)+fw]
   slot[:]=pixels('claw',fw,h);slot[:,:,:3]=slot[:,:,:3]*t
  p=out/path;p.parent.mkdir(parents=True,exist_ok=True);p.write_bytes(raw)
  for kind,src in [('heart','ws_void_jewel'),('orb','workshop_league_zerg0')]:
   folder='hd/global/ui/items/misc/uniquecharm/'
   raw=(root/(folder+src+suffix)).read_bytes()
   v,fw,w,h,_,n=struct.unpack_from('<HH4I',raw,4)
   assert n==1 and len(raw)==40+w*h*4,(w,h,len(raw))
   p=out/(folder+'ws_hive_'+kind+suffix);p.parent.mkdir(parents=True,exist_ok=True)
   data=pixels(kind,w,h)
   p.write_bytes(raw[:40]+data.tobytes())
def geography(root,out):
 # All coordinates are tile centres. Both meshes and the server guard use this mask.
 upper=[(148,18),(157,18),(157,8),(181,8),(181,20),(191,20),(191,5),(218,5),(218,18),(227,18),(227,9),(253,9),(253,22),(268,22)]
 arena=[(270,23),(273,23),(273,18),(278,18),(278,15),(292,15),(292,18),(297,18),(297,23),(300,23)]
 def loop(q):return q+[(x,60-y) for x,y in reversed(q)]
 paths=[loop(upper),loop(arena)]+[[(x,26),(x+8,26),(x+8,34),(x,34)] for x in (165,200,234)]
 field=np.zeros((61,305),np.uint32);segments=[]
 for path in paths:
  for (x,z),(a,b) in zip(path,path[1:]+path[:1]):
   for t in range(min(x,a),max(x,a)):
    field[z,t:t+2]|=1;segments.append((t*10+10,z*10+5,0))
   for t in range(min(z,b),max(z,b)):
    field[t:t+2,x]|=2;segments.append((x*10+5,t*10+10,1))
 assert np.count_nonzero(field)==len(segments)
 import scipy.ndimage as nd
 labels,n=nd.label(field==0);assert n==6,n
 free=np.isin(labels,[labels[30,151],labels[30,285]])
 assert labels[30,151]!=labels[30,285] and free[30,265]
 src=(root/'global/tiles/workshop/astral-arena.ds1').read_bytes()
 w,o,f=[np.frombuffer(src,'<u4',1089,32+i*4356) for i in range(3)]
 lookup=dict(zip(o,w))
 walls=np.choose(field.astype(int),[0,lookup[1],lookup[2],lookup[3]])
 dst=out/'global/tiles/workshop/swarm.ds1';dst.parent.mkdir(parents=True,exist_ok=True)
 dst.write_bytes(struct.pack('<8I',18,304,60,2,0,0,1,1)+b''.join(a.astype('<u4').tobytes() for a in [walls,field,(free|(field>0))*f[500],field*0])+bytes(8))
 # Free runs for the native collision clamp, independent of world offsets.
 header=out.parent/(out.name+'-walk.inc')
 rows=[]
 for x in range(148,301):
  bits=free[:,x]
  mask=sum(1<<int(i) for i in np.flatnonzero(bits))
  rows.append('0x%xULL,'%mask)
 header.write_text('\n'.join(rows)+'\n')
 return free,segments
def assets(root,out,reference):
 icons(root,out)
 free,segments=geography(root,out)
 def load(path):return json.loads((root/path).read_bytes())
 def dump(path,d):
  p=out/path;p.parent.mkdir(parents=True,exist_ok=True);p.write_text(json.dumps(d,separators=(',',':')))
 d=load('hd/env/preset/workshop/siege-base.json')
 d['entities']=[]
 cache=load('hd/texture_desc_cache.json')
 folder='hd/env/model/workshop/'
 (out/folder).mkdir(parents=True,exist_ok=True)
 def texture(key,rgb):
  rgb=np.clip(rgb,0,255).astype(np.uint8);h,w,_=rgb.shape
  file=folder+'swarm_'+key+'.texture';path='data/'+file
  tx.write_rgba(out/file,np.dstack([rgb,np.full((h,w),255,np.uint8)]),6)
  fmt,_,_,mips=tx.read_texture(out/file)
  record=next(t.copy() for t in cache if 'solid_sigil_alb' in t['filename'])
  record.update(filename=path,width=w,height=h,format=fmt,levels=len(mips))
  cache[:]=[t for t in cache if t['filename']!=path];cache.append(record)
  d['dependencies']['textures'].append({'path':path})
  return path
 # Periodic warped Voronoi ridges and branching secondary capillaries.
 size=512;rng=np.random.default_rng(8855)
 def noise(s):
  a=gaussian_filter(rng.normal(size=(size,size)),s,mode='wrap')
  return a/a.std()
 y,x=np.mgrid[:size,:size]
 q=np.stack([(x+noise(17)*11+noise(5)*1.6)%size,(y+noise(19)*11+noise(6)*2)%size],axis=-1)
 def veins(n,w):
  ds=cKDTree(rng.random((n,2))*size,boxsize=size).query(q,k=2)[0]
  return np.exp(-((ds[:,:,1]-ds[:,:,0])/w)**2)
 v=veins(48,6);fib=veins(300,2);detail=noise(1)
 bump=v*5+fib*1.45+detail*.32+noise(8)*1.75
 dy,dx=[(np.roll(bump,-1,i)-np.roll(bump,1,i))*.5 for i in [0,1]]
 light=np.clip(1+.26*noise(22)+.07*detail-.21*dy+.15*dx,.35,1.8)
 rgb=light[:,:,None]*([74,46,87]+v[:,:,None]*[55,9,25]+fib[:,:,None]*[18,12,25])
 maps={'AlbedoTexture':texture('tissue',rgb),'NormalTexture':texture('normal',np.stack([128-dx*52,128+dy*52,255-dx*dx*12-dy*dy*12],axis=-1)),
 'ORMTexture':texture('orm',np.stack([220+20*v,147-64*v-12*fib,v*0],axis=-1))}
 glands=texture('glands',np.repeat(np.repeat(np.array([[[83,36,96],[170,48,105],[227,176,129],[167,255,61],[35,14,48]]]),52,axis=1)[:,:256],256,axis=0))
 if reference!=root:
  ref=json.loads((reference/'hd/texture_desc_cache.json').read_bytes())
  known={t['filename'] for t in cache}
  cache.extend(t for t in ref if 'kerrigan_test/' in t['filename'] and t['filename'] not in known)
 dump('hd/texture_desc_cache.json',cache)
 binary=(root/'hd/model_lod_desc.bin').read_bytes();models=load('hd/model_lod_desc.json')
 actor='data/hd/character/enemy/kerrigan_test/torso.model'
 if actor not in models:
  rec=lod.records((reference/'hd/model_lod_desc.bin').read_bytes(),actor)
  binary=lod.add_own(binary,{actor:rec});models[actor]={'lods':2}
 assert lod.records(binary,actor)
 def build(key,pos,normals,uv,tri,mat,bounds):
  nonlocal binary
  src='hd/env/model/workshop/deck_cannon'
  g,t=mesh.load_model(root/(src+'_lod0.model'));m=t['Meshes'][0]['Name']
  mesh.replace_with_mesh(t,m,np.array(pos,float),np.array(normals,float),np.array(uv,float),np.array(tri),bone=t['Skeletons'][0]['Bones'][0]['Name'])
  mesh.set_maps(t,m,mat)
  path='data/'+folder+key+'.model'
  mesh.write_model(g,t,out/(folder+key+'_lod0.model'))
  if path not in models:
   rec=lod.records(binary,'data/'+src+'.model')
   rec['bounds']=rec['lods'][0]['meshes'][0]['bounds']=bounds
   binary=lod.add_own(binary,{path:rec});models[path]={'lods':2}
  assert lod.records(binary,path)
  d['dependencies']['models'].append({'path':path})
  return path
 floor=build('creep',[(-20,0,-20),(20,0,-20),(20,0,20),(-20,0,20)],[(0,1,0)]*4,[(0,0),(1,0),(1,1),(0,1)],[(0,2,1),(0,3,2)],maps,([-20,-1,-20],[20,1,20]))
 pos=[];normals=[];tri=[];uv=[]
 for offset in [-3.75,-1.25,1.25,3.75]:
  rings=[(-.45,2,2.1,0,.05),(1.6,1.86,1.86,0,.23),(2,1.68,1.8,0,.05),(3,1.55,1.33,.16,.46),(3.3,1.4,1.16,.22,.05),(4.5,1.08,.94,.44,.46),(5.5+.6*math.cos(offset),.045,.04,.94,.46)]
  def vertex(row,j):
   y,w,h,shift,u=row;a=j*math.tau/9
   return np.array([offset+w*math.cos(a)+shift,y,h*math.sin(a)])
  for lo,hi in zip(rings,rings[1:]):
   for j in range(9):
    a,b,c,e=vertex(lo,j),vertex(hi,j),vertex(hi,j+1),vertex(lo,j+1)
    n=np.cross(b-a,c-a);n/=np.linalg.norm(n)
    i=len(pos);pos.extend([a,b,c,e]);normals.extend([n]*4);tri.extend([(i,i+1,i+2),(i,i+2,i+3)])
    uv.extend([(lo[4]+k*.02,.5+v*.03) for k,v in [(0,0),(0,1),(1,1),(1,0)]])
 wall=build('chitin',pos,normals,uv,tri,{'AlbedoTexture':glands},([-6,-1,-3],[6,7,3]))
 def place(path,x,y,z,vertical):
  i=920000+len(d['entities'])
  d['entities'].append(dict(type='Entity',name='swarm'+str(i),id=i,components=[
   dict(type='TransformDefinitionComponent',name='swarm_transform',position=dict(x=x,y=y,z=z),orientation=dict(x=0,y=.70710678 if vertical else 0,z=0,w=.70710678 if vertical else 1),scale=dict(x=1,y=1,z=1),inheritOnlyPosition=False),
   dict(type='ModelDefinitionComponent',name='swarm_model',filename=path,visibleLayers=1,lightMask=19,shadowMask=0,ghostShadows=False,floorModel=path==floor,terrainBlendEnableYUpBlend=False,terrainBlendMode=1)]))
 for x in range(146,305,4):
  for z in range(2,61,4):
   if free[z-2:z+2,x-2:x+2].any():place(floor,x*10,.15,z*10,False)
 for x,z,vertical in segments:place(wall,x,0,z,vertical)
 dump('hd/env/preset/workshop/swarm.json',d)
 dump('hd/model_lod_desc.json',models);(out/'hd/model_lod_desc.bin').write_bytes(binary)
 print('Creep tiles',free.sum(),'wall segments',len(segments))
 subprocess.run([sys.executable,str(here/'swarm_tumor.py'),str(root),str(out),str(kit)],check=True)

 from swarm_cocoon import build_cocoon
 build_cocoon(root,out)
 importer=kit.parents[3]/'src/workshop/model_import'
 subprocess.run([sys.executable,str(importer/'ground_build.py'),'kerrigan'],env=dict(os.environ,SC2_IMPORT_CONFIG=str(importer/'wc3/heroes-config.json'),WORKSHOP_QUEEN_OUT=str(out.resolve())),check=True)
