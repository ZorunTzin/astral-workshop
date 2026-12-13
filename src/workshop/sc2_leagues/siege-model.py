"""Original animated siege turret, using the existing building rig and material library."""
import json,sys,math
from pathlib import Path
import numpy as np
root,out,tools=map(Path,sys.argv[1:])
sys.path.insert(0,str(tools))
from hdkit.formats import d2r_mesh as mesh,model_lod_desc as lod
P=[];N=[];UV=[];T=[]
# Small material islands in the shared atlas, in 256px reference coordinates.
palette={'gold':(36,68,39,73),'edge':(39,53,43,54),'black':(2,119,5,121),
         'bronze':(3,108,5,110),'blue':(101,10,104,13),'deep':(99,30,101,32)}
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
# Broad armour ring and concentric focusing well.
turn([(0,2.95,'black'),(.22,3.33,'bronze'),(.94,3.31,'gold'),
 (1.25,3.23,'edge'),(1.34,3.14,'gold'),(1.41,2.96,'bronze'),
 (1.42,2.9,'edge'),(1.44,2.82,'gold'),(1.45,2.52,'edge'),
 (1.39,2.4,'black'),(1.08,2.26,'bronze'),(.98,2.22,'black'),
 (.95,1.98,'blue'),(.94,1.84,'deep'),(.93,1.62,'blue'),
 (.955,1.54,'deep'),(.94,1.05,'blue'),(1.02,.58,'blue'),(1.06,.02,'blue')],48)
for i in range(8):
 a=i*math.pi/4
 if i%2:
  shell([(.02,3.43,1.37,1.14,'bronze'),(.18,3.43,1.37,1.14,'gold'),
   (.85,3.26,1.08,1.02,'bronze'),(.94,3.22,1.06,1.01,'blue'),
   (1.07,3.17,1.02,.98,'black'),(1.14,3.14,1,.97,'gold'),
   (1.68,2.99,.65,.79,'edge'),(1.76,2.95,.58,.68,'gold'),(1.92,2.87,.01,.01,'gold')],8,a)
 else:
  shell([(.03,3.59,1.03,.86,'bronze'),(.21,3.59,1.03,.86,'edge'),
   (.28,3.59,.98,.79,'bronze'),(.34,3.57,.96,.75,'gold'),
   (1.15,3.34,.53,.49,'edge'),(1.31,3.25,.25,.27,'gold'),(1.39,3.24,.03,.03,'gold')],6,a)
  shell([(.93,3.78,.09,.08,'edge'),(1.11,3.69,.13,.115,'edge'),(1.26,3.52,.04,.04,'edge')],8,a)
# Inset curved baffles and floating head. Latitude/longitude surfaces share the same atlas.
def patch(fn,u0,u1,v0,v1,nu,nv,mat):
 u,v,r,b=np.array(palette[mat])/256
 for i in range(nu):
  for j in range(nv):
   verts=[fn(u0+(u1-u0)*(i+x)/nu,v0+(v1-v0)*(j+y)/nv) for x,y in [(0,0),(0,1),(1,1),(1,0)]]
   n=np.cross(verts[2]-verts[0],verts[3]-verts[1]);n/=np.linalg.norm(n)
   k=len(P);P.extend(verts)
   if getattr(fn,'spherical',False):
    N.extend([(p-[0,H,0])/np.linalg.norm(p-[0,H,0]) for p in verts])
   else:N.extend([n]*4)
   UV.extend([(u,b),(u,v),(r,v),(r,b)])
   T.extend([(k,k+1,k+2),(k,k+2,k+3)])
for a in [.55,.55+math.pi]:
 for lo,hi,mat in [(1,1.85,'bronze'),(1.85,1.96,'edge')]:
  for radius,sign in [(2.22,1),(2.04,-1)]:
   patch(lambda t,h:np.array([radius*math.cos(t),h,radius*math.sin(t)]),a-sign*.72,a+sign*.72,lo,hi,12,1,mat)
 patch(lambda t,r:np.array([r*math.cos(t),1.96,r*math.sin(t)]),a-.72,a+.72,2.22,2.04,12,1,'edge')
 for end in [-1,1]:
  t=a+end*.72
  patch(lambda r,h:np.array([r*math.cos(t),h,r*math.sin(t)]),2.13+end*.09,2.13-end*.09,1,1.96,1,1,'gold')
head_start=len(P)
H=5.28
def globe(r):
 def sphere(a,b):
  return np.array([r*math.cos(a)*math.cos(b),H+r*math.sin(b),r*math.sin(a)*math.cos(b)])
 sphere.spherical=True
 return sphere
patch(globe(1.54),0,math.tau,-1.569,1.569,40,20,'black')
for i in range(4):
 a=i*math.pi/2
 for lo,hi,mat in [(-1.55,-.8,'gold'),(-.75,.41,'blue'),(.47,1.56,'gold')]:
  patch(globe(1.6),a-.762,a+.762,lo,hi,10,7,mat)
 patch(globe(1.615),a-.19,a+.19,.92,1.39,5,4,'blue')
 for j in [-1,1]:
  patch(globe(1.63),a+j*.55-.155,a+j*.55+.155,-.66,.35,4,7,'gold')
 # Recessed eye with stepped bezel.
 for r,h,rr,hh,mat in [(.79,1.37,.7,1.52,'edge'),(.7,1.52,.43,1.64,'gold'),
  (.43,1.64,.375,1.65,'black'),(.375,1.65,.34,1.76,'edge'),
  (.34,1.76,.29,1.78,'deep'),(.29,1.78,.015,1.89,'blue')]:
  def lens(t,q):
   x=h+(hh-h)*q
   y=(r+(rr-r)*q)*math.sin(t)
   z=(r+(rr-r)*q)*math.cos(t)
   return np.array([x*math.cos(a)-z*math.sin(a),H-.2+y,z*math.cos(a)+x*math.sin(a)])
  patch(lens,0,math.tau,0,1,24,1,mat)
P=np.asarray(P)*.95
N=np.asarray(N)
assert np.isfinite(N).all() and len(P)<65536
src='hd/character/enemy/pylon_test'
dst='hd/character/enemy/ws_photon'
import copy
from hdkit.formats import d2r_model as dm
from hdkit.view.gr2 import Skeleton,sample_curve
D=root/src
O=out/dst
for sub in ['animation','skeleton']:(O/sub).mkdir(parents=True,exist_ok=True)
names=['root','rotor']
parents=[-1,0]
B=np.stack([np.eye(4),np.eye(4)])
B[1,1,3]=H*.95
def decomp(m):
 return list(m[:3,3]),[0.,0.,0.,1.],list(np.eye(3).ravel())
def set_skel(t):
 sk=t['Skeletons'][0];tmpl=sk['Bones'][0];bb=[]
 for i,n in enumerate(names):
  b=copy.deepcopy(tmpl);b['Name']=n;b['ParentIndex']=parents[i]
  local=np.linalg.inv(B[parents[i]])@B[i] if parents[i]>=0 else B[i]
  p,q,s=decomp(local);b['Transform']=dm.Transform(7,p,q,s);b['InverseWorldTransform']=np.linalg.inv(B[i]).T.ravel().tolist();b['LODError']=0.;b['ExtendedData']=None;bb.append(b)
 sk['Name']='root';sk['Bones']=bb
 for model in t['Models']:model['Name']='root';model['Skeleton']=sk
 print('bind error',Skeleton(sk).bind_error())
 return sk
g,t=mesh.load_model(D/'torso_lod0.model')
set_skel(t)
ids=np.zeros((len(P),4),int);ids[head_start:,0]=1
weights=np.zeros_like(ids,float);weights[:,0]=1
assert P[:head_start,1].max()<P[head_start:,1].min()
mesh.replace_with_mesh(t,'legs_loShape',P,N,np.array(UV),np.array(T),bone_idx=ids,weights=weights,bones=names)
q=O/'torso_lod0.model'
mesh.write_model(g,t,q)
me=mesh.load_model(q)[1]['Meshes'][0]
assert len(me['PrimaryTopology']['Indices16'])==3*len(T) and len(me['BoneBindings'])==2
g,t=mesh.load_model(D/'skeleton/pylon_test.skeleton')
set_skel(t)
skfile=O/'skeleton/ws_photon.skeleton'
mesh.write_model(g,t,skfile)
sk=Skeleton(mesh.load_model(skfile)[1]['Skeletons'][0])
assert sk.names==names and sk.bind_error()<1e-4
g,t=mesh.load_model(D/'animation/combined.animations');at=t['Animations'][0];tg=at['TrackGroups'][0];tr=tg['TransformTracks'][0]
v=tr['PositionCurve']['CurveData'];header=next(iter(v.obj.f.values())).td
real=dm.TypeDef([dm.Member(dm.M_REAL32,'Real32')])
ct=dm.TypeDef([dm.Member(dm.M_INLINE,'CurveDataHeader_DaK32fC32f',header),dm.Member(dm.M_INT16,'Padding'),dm.Member(dm.M_REFARRAY,'Knots',real),dm.Member(dm.M_REFARRAY,'Controls',real)])
def curve(ts,vals):
 h=dm.Obj(header,{'Format':1,'Degree':1})
 return dm.Variant(ct,dm.Obj(ct,{'CurveDataHeader_DaK32fC32f':h,'Padding':0,'Knots':[dm.Obj(real,{'Real32':float(x)}) for x in ts],'Controls':[dm.Obj(real,{'Real32':float(x)}) for x in np.array(vals).ravel()]}))
clips=[];groups=[]
state=json.loads((D/'pylon_test_state_machine.json').read_text().replace('pylon_test','ws_photon'))
(O/'ws_photon_state_machine.json').write_text(json.dumps(state))
for target in sorted(set(item['name'] for item in state['animations'])):
 # Symmetric lenses at 90 degree intervals. A shot locks the forward lens, then settles.
 if target=='neutral':
  ts=np.linspace(0,12,121)
  yaw=np.linspace(0,math.tau,len(ts))
  rise=np.zeros(len(ts))
 elif target in ('attack1','attack2'):
  ts=[0,.07,.17,.35,.55,.72]
  yaw=np.radians([0,0,0,0,0,0])
  rise=[0,.07,.12,.04,0,0]
 else:
  ts=[0.,1.];yaw=rise=[0.,0.]
 tracks=[]
 for bi,n in enumerate(names):
  track=copy.deepcopy(tr);track['Name']=n
  ps=[[0.,float(B[bi,1,3]+bi*y),0.] for y in rise]
  qs=[[0.,math.sin(bi*a/2),0.,math.cos(bi*a/2)] for a in yaw]
  ss=[np.eye(3).ravel()]*len(ts)
  for field,vals in [('PositionCurve',ps),('OrientationCurve',qs),('ScaleShearCurve',ss)]:track[field]['CurveData']=curve(ts,vals)
  tracks.append(track)
 group=copy.deepcopy(tg);group['Name']='root';group['TransformTracks']=sorted(tracks,key=lambda x:x['Name']);group['TransformLODErrors']=[];group['VectorTracks']=[];group['TextTracks']=[];group['LoopTranslation']=[0.,0.,0.];group['PeriodicLoop']=None
 a=copy.deepcopy(at);a['Name']=target;a['Duration']=float(ts[-1]);a['TimeStep']=1/30;a['TrackGroups']=[group];clips.append(a);groups.append(group)
t['Animations']=sorted(clips,key=lambda a:a['Name']);t['TrackGroups']=groups;mesh.write_model(g,t,O/'animation/combined.animations')
loaded=mesh.load_model(O/'animation/combined.animations')[1]['Animations']
assert len(loaded)==len(clips)
for clip in loaded:
 tracks=clip['TrackGroups'][0]['TransformTracks']
 assert [a['Name'] for a in tracks]==names
 for sec in np.linspace(0,clip['Duration'],25):
  for i,track in enumerate(tracks):
   angle=sec*math.pi/6 if i and clip['Name']=='neutral' else 0
   quat=sample_curve(track['OrientationCurve'],sec,4)
   assert abs(np.dot(quat,[0,math.sin(angle/2),0,math.cos(angle/2)]))>.999
path='data/'+dst+'/torso.model'
scene=json.loads((root/(src+'.json')).read_text().replace('pylon_test','ws_photon').replace(dst+'/textures/',src+'/textures/'))
scene['name']='ws_photon'
(out/(dst+'.json')).write_text(json.dumps(scene))
bounds=([-4.5,0.,-4.5],[4.5,7.,4.5])
rec={'bounds':bounds,'model_type':256,'lods':[{'meshes':[{'bounds':bounds,'layer':1,'bones':2,'format':4}]}]}
file='hd/model_lod_desc.bin'
raw=(root/file).read_bytes()
old=lod.records(raw,path)
if not old or old['lods'][0]['meshes'][0]['bones']!=2:
 raw=lod.add_own(raw,{path:rec})
(out/file).write_bytes(raw)
assert lod.records(raw,path)['lods'][0]['meshes'][0]['bones']==2
for f,key,val in [('hd/model_lod_desc.json',path,{'lods':2}),('hd/character/monsters.json','ws_photon','ws_photon')]:
 d=json.loads((root/f).read_bytes());d[key]=val;(out/f).write_text(json.dumps(d,separators=(',',':')))
print(len(T),'triangles',bounds)






