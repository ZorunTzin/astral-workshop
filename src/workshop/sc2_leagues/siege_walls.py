"""Build the HD perimeter from the installed collision map, preserving unrelated scene edits."""
import json, struct, sys, os, copy
from pathlib import Path
import numpy as np
sys.path.insert(0,os.environ.get('WORKSHOP_HDKIT','B:/Github/reimagined-workshop/build/ultralisk/tools/d2rAI-toolkit'))
from hdkit.formats import d2r_mesh as mesh,model_lod_desc as lod

def build(root,out):
 def write(path,data):
  p=out/path
  p.parent.mkdir(parents=True,exist_ok=True)
  p.write_bytes(data)
 def dump(path,d):write(path,json.dumps(d,separators=(',',':')).encode())
 scene='hd/env/preset/workshop/siege-base.json'
 d=json.loads((root/scene).read_bytes())
 ds1=Path('global/tiles/workshop/siege-base.ds1')
 raw=((out/ds1) if (out/ds1).exists() else (root/ds1)).read_bytes()
 assert struct.unpack_from('<8I',raw)==(18,304,60,2,0,0,1,1)
 wall,orientation,floor=[struct.unpack_from('<18605I',raw,32+74420*i) for i in range(3)]
 free={(i%305,i//305) for i,v in enumerate(floor) if v and not wall[i]}
 # Connect actual DS1 wall centres. A corner is incident to two segments.
 sides=set()
 for i,cell in enumerate(wall):
  if not cell:continue
  x,z=i%305,i//305
  for stride,bit,dx,dz in [(1,1,1,0),(305,2,0,1)]:
   if x+dx>304 or z+dz>60:continue
   if orientation[i]&orientation[i+stride]&bit:
    sides.add((2*x+1+dx,2*z+1+dz,dz))
 degree={}
 for x,z,v in sides:
  for sign in (-1,1):
   pt=((x+sign*(1-v))//2,(z+sign*v)//2)
   degree[pt]=degree.get(pt,0)+1
 assert all(n==2 for n in degree.values()),[(p,n) for p,n in degree.items() if n!=2]
 assert len(degree)==sum(bool(c) for c in wall)
 assert sum(x>=540 for x,z,v in sides)==88
 desc='hd/model_lod_desc.bin'
 idx='hd/model_lod_desc.json'
 binary=(root/desc).read_bytes()
 models=json.loads((root/idx).read_bytes())
 d['entities']=[e for e in d['entities'] if not e['name'].startswith('ws_boundary_')]
 template=next(e for e in d['entities'] if e['name'].startswith('deck'))
 uid=max(e['id'] for e in d['entities'])+1
 for mat in ['cannon','beam_a']:
  src='hd/env/model/workshop/deck_'+mat
  rel='hd/env/model/workshop/boundary_'+mat
  path='data/'+rel+'.model'
  g,t=mesh.load_model(root/(src+'_lod0.model'))
  pos=[];normal=[];uv=[];tri=[]
  def face(a,b,c,e):
   i=len(pos)
   n=np.cross(np.subtract(b,a),np.subtract(c,a))
   normal.extend([n/np.linalg.norm(n)]*4)
   pos.extend([a,b,c,e]);uv.extend([(0,0),(1,0),(1,1),(0,1)])
   tri.extend([(i,i+1,i+2),(i,i+2,i+3)])
  def block(x,y,z,w,h,depth,taper):
   def corners(a,b,c):
    return [(x+u*a,b,z+v*c) for u,v in [(-1,-1),(-1,1),(1,1),(1,-1)]]
   lo=corners(w,y,depth);hi=corners(w*taper,y+h,depth*taper)
   face(*hi)
   for i in range(4):face(lo[i-1],lo[i],hi[i],hi[i-1])
  if mat=='cannon':
   block(0,-.4,0,5,4.7,1.42,.94)
   block(0,4.3,0,4.85,.7,1.45,.92)
   block(-4.3,0,0,.7,6,1.73,.65)
   block(0,0,0,.65,4.6,1.65,.8)
  else:
   block(0,5.02,0,4.95,.22,.33,1)
   block(-4.3,6.01,0,.42,.45,.97,.72)
   for j in [-1,1]:block(0,3.35,1.36*j,4.94,.37,.11,1)
  for i,j,k in tri:
   assert np.dot(np.cross(np.subtract(pos[j],pos[i]),np.subtract(pos[k],pos[i])),normal[i])>0
  mesh.replace_with_mesh(t,t['Meshes'][0]['Name'],np.array(pos,float),np.array(normal),np.array(uv,float),np.array(tri),bone=t['Skeletons'][0]['Bones'][0]['Name'])
  dest=out/(rel+'_lod0.model');dest.parent.mkdir(parents=True,exist_ok=True)
  mesh.write_model(g,t,dest)
  mesh.load_model(dest)
  if path not in models:
   rec=lod.records(binary,'data/'+src+'.model')
   rec['bounds']=rec['lods'][0]['meshes'][0]['bounds']=([-5,-1,-2],[5,7,2])
   binary=lod.add_own(binary,{path:rec})
   models[path]={'lods':2}
  assert lod.records(binary,path)
  if {'path':path} not in d['dependencies']['models']:d['dependencies']['models'].append({'path':path})
  for x,z,v in sorted(sides):
   e=copy.deepcopy(template);e.update(name='ws_boundary_'+str(uid),id=uid);uid+=1
   tr,model=e['components']
   tr.update(position=dict(x=x*5,y=0,z=z*5),orientation=dict(x=0,y=.70710678 if v else 0,z=0,w=.70710678 if v else 1))
   model.update(filename=path,floorModel=False)
   d['entities'].append(e)
 assert len({e['id'] for e in d['entities']})==len(d['entities'])
 dump(scene,d);write(desc,binary);dump(idx,models)
 print('HD boundary segments',len(sides),'arena 88',root)
if __name__=='__main__':build(Path(sys.argv[1]),Path(sys.argv[2]))
