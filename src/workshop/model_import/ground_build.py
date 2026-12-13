import os
from pathlib import Path
import sys,json,copy
REPO=Path(__file__).resolve().parents[3]
U=REPO/'build/ultralisk'
species=sys.argv[1]
config=json.loads(Path(os.environ.get('SC2_IMPORT_CONFIG',str(Path(__file__).parent/'ground-config.json'))).read_text())
assert species in config
burrowed='--burrowed' in sys.argv
asset=species+'_burrowed' if burrowed else species
sys.path.insert(0,str(U/'tools/python'))
import numpy as np
from PIL import Image
R=REPO/'build/sc2_ground'/species;sys.path.insert(0,str(U/'tools/d2rAI-toolkit'))
from hdkit.formats import d2r_model as dm,d2r_mesh as mesh,d2r_texture as tex,model_lod_desc as lod
from hdkit.monster3d.s5_death import mat_q
from hdkit.view.gr2 import Skeleton
D=U/'donor/hd/character/enemy/thornhulk1';O=R/f'overlay/data/hd/character/enemy/{asset}_test';O.mkdir(parents=True,exist_ok=True)
hive=os.environ.get('WORKSHOP_QUEEN_OUT') if species=='kerrigan' else None
if hive:
 O=Path(hive)/'hd/character/enemy/ws_blades'
 for sub in ['animation','skeleton']:(O/sub).mkdir(parents=True,exist_ok=True)
rig=json.loads((R/'rig.json').read_text());data=np.load(R/'mesh.npz');names=rig['names'];parents=rig['parents'];B=np.array(rig['bind']);factor=config[species]['scale']*(1.5 if hive else 1)
# D2R controls the top-level root transform for facing. SC2 Dummy09 has a
# -90-degree yaw: preserve it as a child of a neutral D2R root, not the top bone.
B=np.concatenate([np.eye(4)[None],B]);names=['root']+['sc2_'+n for n in names];parents=[-1]+[p+1 for p in parents]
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
meta=json.loads((R/'materials.json').read_text())
# Use a regular lit body material, with every texture map redirected.
g,t=mesh.load_model(D/'torso_lod0.model');set_skel(t)
keep='legs_loShape';mesh.replace_with_mesh(t,keep,P,data['nrm'],data['uv'],data['tris'],bone_idx=data['bone_idx']+1,weights=data['weights'],bones=names)
if any(m.get('cutout') for m in meta['materials']):
 for material in t['Materials']:
  ex=material['ExtendedData']
  if ex and 'PrimaryAlphaThresholdEnabled' in ex.obj.f:
   ex.obj['PrimaryAlphaThresholdEnabled']=1;ex.obj['PrimaryAlphaThreshold']=0.125;ex.obj['IsDoubleSided']=1
me=t['Meshes'][0];me['ExtendedData'].obj['meshRenderLayer']=1
maps={'AlbedoTexture':'alb','NormalTexture':'nrm','ORMTexture':'orm','MaskTexture':'mask','ThresholdTexture':'mask'}
mesh.set_maps(t,keep,{k:f'data/hd/character/enemy/{asset}_test/textures/'+v+'.texture' for k,v in maps.items()})
# The model retains its own embedded bind skeleton; no donor deformation is retained.
mesh.write_model(g,t,O/'torso_lod0.model')
g,t=mesh.load_model(D/'skeleton/thornhulk1.skeleton');set_skel(t);mesh.write_model(g,t,O/f'skeleton/{asset}_test.skeleton')
# Float curves are native Granny format 1 (DaK32fC32f), linear interpolation.
g,t=mesh.load_model(D/'animation/combined.animations');at=t['Animations'][0];tg=at['TrackGroups'][0];tr=tg['TransformTracks'][0]
v=tr['PositionCurve']['CurveData'];header=next(iter(v.obj.f.values())).td
real=dm.TypeDef([dm.Member(dm.M_REAL32,'Real32')])
ct=dm.TypeDef([dm.Member(dm.M_INLINE,'CurveDataHeader_DaK32fC32f',header),dm.Member(dm.M_INT16,'Padding'),dm.Member(dm.M_REFARRAY,'Knots',real),dm.Member(dm.M_REFARRAY,'Controls',real)])
def curve(ts,vals):
 h=dm.Obj(header,{'Format':1,'Degree':1})
 return dm.Variant(ct,dm.Obj(ct,{'CurveDataHeader_DaK32fC32f':h,'Padding':0,'Knots':[dm.Obj(real,{'Real32':float(x)}) for x in ts],'Controls':[dm.Obj(real,{'Real32':float(x)}) for x in np.array(vals).ravel()]}))
clips=[];groups=[]
for target,source in {'neutral':'neutral','walk':'walk','walk2':'walk','run':'walk','attack1':'attack1','attack2':'attack2','death':'death','dead':'death','gethit':'neutral','knockback':'neutral','block':'neutral','cast':'cast','skill1':'attack1','skill2':'attack2','skill3':'attack1','skill4':'attack2'}.items():
 if not burrowed and species in ('swarmhost','lurker') and target=='attack2':source='burrow'
 if burrowed and source!='death':source='burrow_attack' if source in ('attack1','attack2','cast') else 'burrow_idle'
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
if hive:
 for rel in ['.json','/kerrigan_test_state_machine.json']:
  src='hd/character/enemy/kerrigan_test'+rel
  dst=Path(hive)/src.replace('kerrigan_test','ws_blades')
  dst.write_text((REPO/'data'/src).read_text().replace('kerrigan_test','ws_blades').replace('ws_blades/textures/','kerrigan_test/textures/'))
 (O/'skeleton/kerrigan_test.skeleton').replace(O/'skeleton/ws_blades.skeleton')
 p=Path(hive)/'hd/model_lod_desc.bin'
 path='data/hd/character/enemy/ws_blades/torso.model'
 raw=p.read_bytes()
 rec=lod.records(raw,'data/hd/character/enemy/kerrigan_test/torso.model')
 rec['bounds']=rec['lods'][0]['meshes'][0]['bounds']=(P.min(0).tolist(),P.max(0).tolist())
 if not lod.records(raw,path):p.write_bytes(lod.add_own(raw,{path:rec}))
 f=p.with_suffix('.json')
 models=json.loads(f.read_bytes());models[path]={'lods':2};f.write_text(json.dumps(models,separators=(',',':')))
 print('Queen',factor,len(clips),rec['bounds'])
 sys.exit(0)
T=O/'textures';T.mkdir(exist_ok=True);src=REPO/'build/sc2_ground/sc2/assets/textures'
meta=json.loads((R/'materials.json').read_text());grid=meta['grid'];tile=1024;size=tile*grid
albedo=Image.new('RGBA',(size,size),(0,0,0,255));normals=Image.new('RGBA',(size,size),(255,128,0,128))
for i,mat in enumerate(meta['materials']):
 a=Image.open(src/mat['diff']).convert('RGBA').resize((tile,tile))
 if mat.get('glow') and mat.get('emis1'):a=Image.open(src/mat['emis1']).convert('RGBA').resize((tile,tile))
 if not mat.get('cutout'):a.putalpha(255)
 albedo.paste(a,((i%grid)*tile,(i//grid)*tile))
 if mat.get('norm'):
  n=np.array(Image.open(src/mat['norm']).convert('RGBA').resize((tile,tile)));out=np.zeros_like(n);out[:,:,0]=255;out[:,:,1]=255-n[:,:,1];out[:,:,3]=n[:,:,3];normals.paste(Image.fromarray(out),((i%grid)*tile,(i//grid)*tile))
albedo.save(R/'albedo.png');tex.write_bc3(T/'alb.texture',np.array(albedo),mips=10);tex.write_bc3(T/'nrm.texture',np.array(normals),mips=10,linear=True)
orm=np.zeros((256,256,4),np.uint8);orm[:]=[255,170,0,255];tex.write_bc3(T/'orm.texture',orm,mips=8,linear=True)
mask=np.zeros((64,64,4),np.uint8);mask[:]=[0,0,0,255];tex.write_bc3(T/'mask.texture',mask,mips=6,linear=True)
# Definition: donor melee state machine, custom complete mesh and skeleton, no donor IK, head variants or death VFX.
unit=json.loads((U/'pretty_thornhulk1.json').read_text());unit['name']=f'{asset}_test';unit['entities']=unit['entities'][:2]
unit['entities'][0]['components']=[c for c in unit['entities'][0]['components'] if c['type'] in ['UnitRootComponent','SkeletonDefinitionComponent','MoveAnimationSelectComponent','DeadAnimationSpeedOverrideComponent']]
unit['entities'][1]['components']=[c for c in unit['entities'][1]['components'] if c['type'] in ['UnitPartComponent','ModelDefinitionComponent']]
for c in unit['entities'][1]['components']:
 if c['type']=='ModelDefinitionComponent':c['visibleLayers']=1
for k in unit['dependencies']:unit['dependencies'][k]=[]
unit['dependencies']['models']=[{'path':f'data/hd/character/enemy/{asset}_test/torso.model'}]
unit['dependencies']['skeletons']=[{'path':f'data/hd/character/enemy/{asset}_test/skeleton/{asset}_test.skeleton'}]
unit['dependencies']['json']=[{'path':f'data/hd/character/enemy/{asset}_test/{asset}_test_state_machine.json'}]
unit['dependencies']['textures']=[{'path':f'data/hd/character/enemy/{asset}_test/textures/'+x+'.texture'} for x in ['alb','nrm','orm','mask']]
text=json.dumps(unit).replace('thornhulk1',f'{asset}_test');(O.parent/f'{asset}_test.json').write_text(text)
state=json.loads((U/'pretty_thornhulk1_state_machine.json').read_text());state['dependencies']['json']=[]
for a in state['animations']:a.pop('timeline',None)
(O/f'{asset}_test_state_machine.json').write_text(json.dumps(state).replace('thornhulk1',f'{asset}_test'))
bounds=(P.min(0).tolist(),P.max(0).tolist());base=((R/'overlay/data/hd/model_lod_desc.bin') if (R/'overlay/data/hd/model_lod_desc.bin').exists() else (U/'donor/hd/model_lod_desc.bin')).read_bytes()
modelpath=f'data/hd/character/enemy/{asset}_test/torso.model'
# Use the donor model type, but exact new mesh bounds, bone count and format.
rec=lod.records(base,'data/hd/character/enemy/thornhulk1/torso.model');print('Donor model type',rec['model_type'])
model={'bounds':bounds,'model_type':rec['model_type'],'lods':[{'meshes':[{'bounds':bounds,'layer':1,'bones':len(names),'format':4}]}]}
(R/'overlay/data/hd/model_lod_desc.bin').write_bytes(lod.add_own(base,{modelpath:model}))
print('BUILT',species,bounds,len(clips),'clips')

cache_path=R/'overlay/data/hd/texture_desc_cache.json'
cache=json.loads((cache_path if cache_path.exists() else U/'donor/hd/texture_desc_cache.json').read_text())
cache=[x for x in cache if f'/{asset}_test/' not in x['filename']]
for f in sorted(T.glob('*.texture')):
 fmt,w,h,mips=tex.read_texture(f)
 entry={'filename':f'data/hd/character/enemy/{asset}_test/textures/'+f.name,'treatAsDecal':False,'type':2,'width':w,'height':h,'depth':1,'levels':len(mips),'format':fmt,'layoutType':0,'layoutData':0,'thumbnailMip':0,'thumbnailBase64':''}
 cache.append(entry)
(R/'overlay/data/hd/texture_desc_cache.json').write_text(json.dumps(cache,separators=(',',':')))
