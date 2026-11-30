from pathlib import Path
import sys,json,copy
REPO=Path(__file__).resolve().parents[3]
U=REPO/'build/ultralisk'
species=sys.argv[1]
assert species in ('zergling','baneling','hydralisk','roach')
sys.path.insert(0,str(U/'tools/python'))
import numpy as np
from PIL import Image
R=REPO/'build/zerg'/species;sys.path.insert(0,str(U/'tools/d2rAI-toolkit'))
from hdkit.formats import d2r_model as dm,d2r_mesh as mesh,d2r_texture as tex,model_lod_desc as lod
from hdkit.monster3d.s5_death import mat_q
from hdkit.view.gr2 import Skeleton
D=U/'donor/hd/character/enemy/thornhulk1';O=R/f'overlay/data/hd/character/enemy/{species}_test';O.mkdir(parents=True,exist_ok=True)
rig=json.loads((R/'rig.json').read_text());data=np.load(R/'mesh.npz');names=rig['names'];parents=rig['parents'];B=np.array(rig['bind']);factor=5/12
# D2R controls the top-level root transform for facing. SC2 Dummy09 has a
# -90-degree yaw: preserve it as a child of a neutral D2R root, not the top bone.
B=np.concatenate([np.eye(4)[None],B]);names=['root']+names;parents=[-1]+[p+1 for p in parents]
B[:,:3,3]*=factor;P=data['pos']*factor

def decomp(m):
 u,s,v=np.linalg.svd(m[:3,:3]);rot=u@v
 if np.linalg.det(rot)<0:u[:,-1]*=-1;rot=u@v
 return list(m[:3,3]),list(mat_q(rot)),list((rot.T@m[:3,:3]).ravel())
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
# Use a regular lit body material, with every texture map redirected.
g,t=mesh.load_model(D/'torso_lod0.model');set_skel(t)
keep='legs_loShape';mesh.replace_with_mesh(t,keep,P,data['nrm'],data['uv'],data['tris'],bone_idx=data['bone_idx']+1,weights=data['weights'],bones=names)
me=t['Meshes'][0];me['ExtendedData'].obj['meshRenderLayer']=1
maps={'AlbedoTexture':'alb','NormalTexture':'nrm','ORMTexture':'orm','MaskTexture':'mask','ThresholdTexture':'mask'}
mesh.set_maps(t,keep,{k:f'data/hd/character/enemy/{species}_test/textures/'+v+'.texture' for k,v in maps.items()})
# The model retains its own embedded bind skeleton; no donor deformation is retained.
mesh.write_model(g,t,O/'torso_lod0.model')
g,t=mesh.load_model(D/'skeleton/thornhulk1.skeleton');set_skel(t);mesh.write_model(g,t,O/f'skeleton/{species}_test.skeleton')
# Float curves are native Granny format 1 (DaK32fC32f), linear interpolation.
g,t=mesh.load_model(D/'animation/combined.animations');at=t['Animations'][0];tg=at['TrackGroups'][0];tr=tg['TransformTracks'][0]
v=tr['PositionCurve']['CurveData'];header=next(iter(v.obj.f.values())).td
real=dm.TypeDef([dm.Member(dm.M_REAL32,'Real32')])
ct=dm.TypeDef([dm.Member(dm.M_INLINE,'CurveDataHeader_DaK32fC32f',header),dm.Member(dm.M_INT16,'Padding'),dm.Member(dm.M_REFARRAY,'Knots',real),dm.Member(dm.M_REFARRAY,'Controls',real)])
def curve(ts,vals):
 h=dm.Obj(header,{'Format':1,'Degree':1})
 return dm.Variant(ct,dm.Obj(ct,{'CurveDataHeader_DaK32fC32f':h,'Padding':0,'Knots':[dm.Obj(real,{'Real32':float(x)}) for x in ts],'Controls':[dm.Obj(real,{'Real32':float(x)}) for x in np.array(vals).ravel()]}))
clips=[];groups=[]
for target,source in {'neutral':'neutral','walk':'walk','walk2':'walk','run':'walk','attack1':'attack1','attack2':'attack2','death':'death','dead':'death','gethit':'neutral','knockback':'neutral','block':'neutral','cast':'attack1','skill1':'attack1','skill2':'attack2','skill3':'attack1','skill4':'attack2'}.items():
 clip=rig['clips'][source];ts=clip['times'];M=np.array(clip['matrices']);M[:,:,:3,3]*=factor;M=np.concatenate([np.broadcast_to(np.eye(4),(len(M),1,4,4)),M],axis=1)
 if target=='dead':M=M[-1:];M=np.concatenate([M,M]);ts=[0.,1.]
 if target in ('gethit','knockback','block'):M=M[:7];ts=ts[:7]
 tracks=[]
 for bi,n in enumerate(names):
  track=copy.deepcopy(tr);track['Name']=n;ps=[];qs=[];ss=[]
  for m in M[:,bi]:
   p,q,s=decomp(m)
   if qs and np.dot(q,qs[-1])<0:q=[-x for x in q]
   ps.append(p);qs.append(q);ss.append(s)
  for field,vals in [('PositionCurve',ps),('OrientationCurve',qs),('ScaleShearCurve',ss)]:track[field]['CurveData']=curve(ts,vals)
  tracks.append(track)
 group=copy.deepcopy(tg);group['Name']='root';group['TransformTracks']=sorted(tracks,key=lambda x:x['Name']);group['TransformLODErrors']=[];group['VectorTracks']=[];group['TextTracks']=[];group['LoopTranslation']=[0.,0.,0.];group['PeriodicLoop']=None
 a=copy.deepcopy(at);a['Name']=target;a['Duration']=float(ts[-1]);a['TimeStep']=1/30;a['TrackGroups']=[group];clips.append(a);groups.append(group)
t['Animations']=sorted(clips,key=lambda a:a['Name']);t['TrackGroups']=groups;mesh.write_model(g,t,O/'animation/combined.animations')
# Convert extracted SC2 textures to D2R containers.
T=O/'textures';T.mkdir(exist_ok=True);src=REPO/'build/zerg/sc2/assets/textures'
a=np.array(Image.open(src/f'{species}_diffuse.dds').convert('RGBA'));a[:,:,3]=255;tex.write_bc3(T/'alb.texture',a,mips=10)
n=np.array(Image.open(src/f'{species}_normal.dds').convert('RGBA'));normal=np.zeros_like(n);normal[:]=[255,128,0,128];normal[:,:,1]=255-n[:,:,1];normal[:,:,3]=n[:,:,3];tex.write_bc3(T/'nrm.texture',normal,mips=10,linear=True)
orm=np.zeros((256,256,4),np.uint8);orm[:]=[255,170,0,255];tex.write_bc3(T/'orm.texture',orm,mips=8,linear=True)
mask=np.zeros((64,64,4),np.uint8);mask[:]=[0,0,0,255];tex.write_bc3(T/'mask.texture',mask,mips=6,linear=True)
# Definition: donor melee state machine, custom complete mesh and skeleton, no donor IK, head variants or death VFX.
unit=json.loads((U/'pretty_thornhulk1.json').read_text());unit['name']=f'{species}_test';unit['entities']=unit['entities'][:2]
unit['entities'][0]['components']=[c for c in unit['entities'][0]['components'] if c['type'] in ['UnitRootComponent','SkeletonDefinitionComponent','MoveAnimationSelectComponent','DeadAnimationSpeedOverrideComponent']]
unit['entities'][1]['components']=[c for c in unit['entities'][1]['components'] if c['type'] in ['UnitPartComponent','ModelDefinitionComponent']]
for c in unit['entities'][1]['components']:
 if c['type']=='ModelDefinitionComponent':c['visibleLayers']=1
for k in unit['dependencies']:unit['dependencies'][k]=[]
unit['dependencies']['models']=[{'path':f'data/hd/character/enemy/{species}_test/torso.model'}]
unit['dependencies']['skeletons']=[{'path':f'data/hd/character/enemy/{species}_test/skeleton/{species}_test.skeleton'}]
unit['dependencies']['json']=[{'path':f'data/hd/character/enemy/{species}_test/{species}_test_state_machine.json'}]
unit['dependencies']['textures']=[{'path':f'data/hd/character/enemy/{species}_test/textures/'+x+'.texture'} for x in ['alb','nrm','orm','mask']]
text=json.dumps(unit).replace('thornhulk1',f'{species}_test');(O.parent/f'{species}_test.json').write_text(text)
state=json.loads((U/'pretty_thornhulk1_state_machine.json').read_text());state['dependencies']['json']=[]
for a in state['animations']:a.pop('timeline',None)
(O/f'{species}_test_state_machine.json').write_text(json.dumps(state).replace('thornhulk1',f'{species}_test'))
bounds=(P.min(0).tolist(),P.max(0).tolist());base=(U/'donor/hd/model_lod_desc.bin').read_bytes()
modelpath=f'data/hd/character/enemy/{species}_test/torso.model'
# Use the donor model type, but exact new mesh bounds, bone count and format.
rec=lod.records(base,'data/hd/character/enemy/thornhulk1/torso.model');print('Donor model type',rec['model_type'])
model={'bounds':bounds,'model_type':rec['model_type'],'lods':[{'meshes':[{'bounds':bounds,'layer':1,'bones':len(names),'format':4}]}]}
(R/'overlay/data/hd/model_lod_desc.bin').write_bytes(lod.add_own(base,{modelpath:model}))
print('BUILT',species,bounds,len(clips),'clips')

cache=json.loads((U/'donor/hd/texture_desc_cache.json').read_text())
for f in sorted(T.glob('*.texture')):
 fmt,w,h,mips=tex.read_texture(f)
 entry={'filename':f'data/hd/character/enemy/{species}_test/textures/'+f.name,'treatAsDecal':False,'type':2,'width':w,'height':h,'depth':1,'levels':len(mips),'format':fmt,'layoutType':0,'layoutData':0,'thumbnailMip':0,'thumbnailBase64':''}
 cache.append(entry)
(R/'overlay/data/hd/texture_desc_cache.json').write_text(json.dumps(cache,separators=(',',':')))
