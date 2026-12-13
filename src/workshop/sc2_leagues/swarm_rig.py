"""Two-bone HD rig shared by creep tumors and the incubating queen."""
import math,json
import numpy as np
from hdkit.formats import d2r_mesh as mesh,model_lod_desc as lod

def emit(root,out,name,P,N,UV,T,motion,pivot,maps,bounds):
 src='hd/character/enemy/pylon_test'
 dst='hd/character/enemy/'+name
 import copy
 from hdkit.formats import d2r_model as dm
 from hdkit.view.gr2 import Skeleton,sample_curve
 D=root/src
 O=out/dst
 for sub in ['animation','skeleton']:(O/sub).mkdir(parents=True,exist_ok=True)
 names=['root','sac']
 parents=[-1,0]
 B=np.stack([np.eye(4),np.eye(4)])
 B[1,1,3]=pivot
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
 ids=np.zeros((len(P),4),int)
 weights=np.zeros_like(ids,float)
 if motion.dtype==bool:
  ids[motion,0]=1;weights[:,0]=1
 else:
  ids[:,1]=1;weights[:,0]=1-motion;weights[:,1]=motion

 mesh.replace_with_mesh(t,'legs_loShape',P,N,np.array(UV),np.array(T),bone_idx=ids,weights=weights,bones=names)
 mesh.set_maps(t,'legs_loShape',maps)
 q=O/'torso_lod0.model'
 mesh.write_model(g,t,q)
 me=mesh.load_model(q)[1]['Meshes'][0]
 assert len(me['PrimaryTopology']['Indices16'])==3*len(T) and len(me['BoneBindings'])==2
 g,t=mesh.load_model(D/'skeleton/pylon_test.skeleton')
 set_skel(t)
 skfile=O/'skeleton'/(name+'.skeleton')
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
 state=json.loads((D/'pylon_test_state_machine.json').read_text().replace('pylon_test',name))
 (O/(name+'_state_machine.json')).write_text(json.dumps(state))
 for target in sorted(set(item['name'] for item in state['animations'])):
  if name=='ws_cocoon' and target not in ('death','dead'):
   ts=np.linspace(0,2.8,71)
   yaw=np.zeros(len(ts))
   phase=ts*math.tau/2.8
   rise=.094*np.sin(phase)+.031*np.sin(phase*2)
  elif target=='neutral':
   ts=np.linspace(0,2.4,49)
   yaw=np.zeros(len(ts))
   rise=.18*np.sin(ts*math.tau/2.4)
  elif target in ('death','dead'):
   ts=[0.,.26,.55,.95];yaw=rise=[0.]*4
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
   ss=[np.diag([1-bi*y*.35,1+bi*y*.55,1-bi*y*.35]).ravel() for y in rise]
   if target in ('death','dead'):
    collapse=[1.,.85,.44,.03] if target=='death' else [.03]*4
    ss=[np.diag([max(.08,k),k,max(.08,k)]).ravel() if not bi else np.eye(3).ravel() for k in collapse]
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
    if name=='ws_cocoon' and i==1 and clip['Name'] not in ('death','dead'):
     pos=sample_curve(track['PositionCurve'],sec,3)
     scale=sample_curve(track['ScaleShearCurve'],sec,9).reshape(3,3)
     assert np.isfinite(pos).all() and np.all(np.diag(scale)>.90)
     points=(P-np.array([0,pivot,0]))@scale+pos
     points=P+motion[:,None]*(points-P)
     assert np.all(points>=bounds[0]) and np.all(points<=bounds[1])
    angle=0
    quat=sample_curve(track['OrientationCurve'],sec,4)
    assert abs(np.dot(quat,[0,math.sin(angle/2),0,math.cos(angle/2)]))>.999
 path='data/'+dst+'/torso.model'
 scene=json.loads((root/(src+'.json')).read_text().replace('pylon_test',name).replace(dst+'/textures/',src+'/textures/'))
 if name=='ws_growth':
  scene["dependencies"]["textures"].append({"path":maps['AlbedoTexture']})
 else:
  scene["dependencies"]["textures"]=[{"path":p} for p in dict.fromkeys(m["Map"]["Texture"]["FromFileName"] for m in me["MaterialBindings"][0]["Material"]["Maps"])]
 scene['name']=name
 (out/(dst+'.json')).write_text(json.dumps(scene))

 rec={'bounds':bounds,'model_type':256,'lods':[{'meshes':[{'bounds':bounds,'layer':1,'bones':2,'format':4}]}]}
 file='hd/model_lod_desc.bin'
 raw=(out/file).read_bytes()
 old=lod.records(raw,path)
 if not old or old['lods'][0]['meshes'][0]['bones']!=2:
  raw=lod.add_own(raw,{path:rec})
 (out/file).write_bytes(raw)
 assert lod.records(raw,path)['lods'][0]['meshes'][0]['bones']==2
 for f,key,val in [('hd/model_lod_desc.json',path,{'lods':2}),('hd/character/monsters.json',name,name)]:
  d=json.loads((out/f).read_bytes());d[key]=val;(out/f).write_text(json.dumps(d,separators=(',',':')))
 print(len(T),'triangles',bounds)
