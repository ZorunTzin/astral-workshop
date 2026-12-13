"""Modular octagonal decking with cyan circuit inlays and gold route marks."""
import math,json,sys,os
from pathlib import Path
import numpy as np
sys.path.insert(0,os.environ.get('WORKSHOP_HDKIT','B:/Github/reimagined-workshop/build/ultralisk/tools/d2rAI-toolkit'))
from hdkit.formats import d2r_mesh as mesh,model_lod_desc as lod
def decorate(scene,root,out,w,h,edge):
 base='hd/vfx/sc2/solid_sigil'
 desc='hd/model_lod_desc.bin'
 idx='hd/model_lod_desc.json'
 raw=(root/desc).read_bytes()
 index=json.loads((root/idx).read_bytes())
 paths=[]
 for material in ['cannon','sigil','beam_a']:
  pos=[];tri=[];uv=[]
  def quad(a,b,c,d,y):
   i=len(pos)
   pos.extend((x,y,z) for x,z in (a,b,c,d))
   tri.extend([(i,i+2,i+1),(i,i+3,i+2)])
   uv.extend([(0,0),(1,0),(1,1),(0,1)])
  def ring(r):
   return [(x*r,z*r) for x,z in [(-.72,-1),(.72,-1),(1,-.72),(1,.72),(.72,1),(-.72,1),(-1,.72),(-1,-.72)]]
  if material=='cannon':
   q=ring(19.8)
   for i in range(4):quad((0,0),q[2*i],q[2*i+1],q[(2*i+2)%8],.08)
  else:
   a,b=ring(18.9),ring(18.45)
   for i in range(8):
    if (i%2==0)==(material=='sigil'):quad(a[i-1],a[i],b[i],b[i-1],.13)
   if material=='sigil':
    for k in (-1,1):quad((-17,k*8),(-4,k*8),(-4,k*8+.28),(-17,k*8+.28),.14)
   else:
    quad((-3,-4),(4,0),(2,0),(-5,-4),.15)
    quad((2,0),(4,0),(-3,4),(-5,4),.15)
  g,t=mesh.load_model(root/(base+'_lod0.model'))
  name=t['Meshes'][0]['Name']
  mesh.replace_with_mesh(t,name,np.array(pos),np.tile([0.,1.,0.],(len(pos),1)),np.array(uv),np.array(tri),bone=t['Skeletons'][0]['Bones'][0]['Name'])
  maps={usage:'data/hd/vfx/sc2/solid_'+material+'_'+suffix+'.texture' for usage,suffix in [('AlbedoTexture','alb'),('NormalTexture','nrm'),('ORMTexture','orm')]}
  mesh.set_maps(t,name,maps)
  rel='hd/env/model/workshop/deck_'+material
  q=out/(rel+'_lod0.model');q.parent.mkdir(parents=True,exist_ok=True)
  mesh.write_model(g,t,q)
  path='data/'+rel+'.model';paths.append(path)
  if path not in index:
   rec=lod.records(raw,'data/'+base+'.model')
   rec['bounds']=rec['lods'][0]['meshes'][0]['bounds']=([-20,0,-20],[20,1,20])
   raw=lod.add_own(raw,{path:rec});index[path]={'lods':2}
  scene['dependencies']['models'].append({'path':path})
  scene['dependencies']['textures'].extend({'path':v} for v in maps.values())
 (out/desc).write_bytes(raw)
 (out/idx).write_text(json.dumps(index,separators=(',',':')))
 for x in range(2,w,4):
  for z in range(2,h,4):
   if min(z,h-z)<edge(x):continue
   for path in paths:
    if path==paths[2] and abs(z-h/2)>2 and not ((w==32 and 9<=math.hypot(x-16,z-16)<=12) or (w==304 and 9<=math.hypot(x-286,z-30)<=12)):continue
    i=900000+len(scene['entities'])
    scene['entities'].append(dict(type='Entity',name='deck'+str(i),id=i,components=[
     dict(type='TransformDefinitionComponent',name='deck_transform',position=dict(x=x*10,y=0,z=z*10),orientation=dict(x=0,y=0,z=0,w=1),scale=dict(x=1,y=1,z=1),inheritOnlyPosition=False),
     dict(type='ModelDefinitionComponent',name='deck_model',filename=path,visibleLayers=1,lightMask=19,shadowMask=0,ghostShadows=False,floorModel=True,terrainBlendEnableYUpBlend=False,terrainBlendMode=1)]))





