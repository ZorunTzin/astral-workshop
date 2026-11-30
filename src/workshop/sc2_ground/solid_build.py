"""Visible model components for shapes that the runtime particle renderer did not show."""
from pathlib import Path
import sys,json,copy,math,numpy as np
R=Path(__file__).resolve().parents[3];W=R/'build/sc2_ground';O=R/'build/sc2_fx/overlay';sys.path.insert(0,str(R/'build/ultralisk/tools/d2rAI-toolkit'))
from hdkit.formats import d2r_mesh as mesh,d2r_texture as tex,model_lod_desc as lod
assets=set(json.loads((Path(__file__).parent/'fx-assets.json').read_text()));records=json.loads((O/'sc2-model-records.json').read_text());base=json.loads((R/'data/hd/missiles/workshop_big_shot.json').read_text())
def save(rel,raw):
 p=O/rel;p.parent.mkdir(parents=True,exist_ok=True);p.write_bytes(raw if isinstance(raw,bytes) else json.dumps(raw,indent=2).encode());assets.add(rel)
def model(key,p,uv,tri,color):
 n=np.zeros_like(p)
 for t in tri:
  v=np.cross(p[t[1]]-p[t[0]],p[t[2]]-p[t[0]])
  for i in t:n[i]+=v
 n/=np.maximum(np.linalg.norm(n,axis=1,keepdims=True),1e-9)
 g,t=mesh.load_model(W/'fx_sources/arrow.model')
 if key.startswith('beam_') or key=='sigil':
  # Arrow donor placement pitches the entire model 90 degrees: beams are already Y-up.
  for mo in t['Models']:
   tr=mo['InitialPlacement'];tr.flags=0;tr.position=(0.,0.,0.);tr.orientation=(0.,0.,0.,1.);tr.scale_shear=(1.,0.,0.,0.,1.,0.,0.,0.,1.)
  for b in t['Skeletons'][0]['Bones']:
   tr=b['Transform'];tr.flags=0;tr.position=(0.,0.,0.);tr.orientation=(0.,0.,0.,1.);tr.scale_shear=(1.,0.,0.,0.,1.,0.,0.,0.,1.);b['InverseWorldTransform']=np.eye(4).reshape(-1).tolist()
 name=t['Meshes'][0]['Name'];bone=t['Skeletons'][0]['Bones'][0]['Name'];mesh.replace_with_mesh(t,name,p,n,uv,tri,bone=bone)
 maps={}
 for usage,suffix,col in [('AlbedoTexture','alb',color),('NormalTexture','nrm',[255,128,0,128]),('ORMTexture','orm',[255,100,0,255])]:
  rel=f'data/hd/vfx/sc2/solid_{key}_{suffix}.texture';a=np.zeros((4,4,4),np.uint8);a[:]=col;q=O/rel;q.parent.mkdir(parents=True,exist_ok=True);tex.write_bc3(q,a,mips=1,linear=suffix!='alb');assets.add(rel);maps[usage]=rel
 mesh.set_maps(t,name,maps);logical=f'data/hd/vfx/sc2/solid_{key}.model';q=O/logical.replace('.model','_lod0.model');mesh.write_model(g,t,q);assets.add(q.relative_to(O).as_posix())
 donor=lod.records((R/'build/ultralisk/donor/hd/model_lod_desc.bin').read_bytes(),'data/hd/missiles/arrow/arrow.model');rec=copy.deepcopy(donor);bounds=[p.min(0).tolist(),p.max(0).tolist()];rec['bounds']=bounds
 for level in rec['lods']:
  for m in level['meshes']:m['bounds']=bounds;m['bones']=1
 records[logical]=rec
 j=copy.deepcopy(base);j['name']='sc2_'+key
 for k in j['dependencies']:j['dependencies'][k]=[]
 j['dependencies']['models']=[{'path':logical}];j['dependencies']['textures']=[{'path':v} for v in maps.values()]
 for c in j['entities'][1]['components']:
  if c['type']=='ModelDefinitionComponent':c['filename']=logical;c['shadowMask']=0
  if c['type']=='TransformDefinitionComponent':c['position']={'x':0,'y':0,'z':0};c['scale']={'x':1,'y':1,'z':1}
 save(f'data/hd/missiles/sc2_{key}.json',j)
# Bone spikes are real shaded geometry, not a light attached to a hidden effect.
a=np.load(W/'lurker_spines-fx.npz');model('spines',a['pos'],a['uv'],a['tris'],[210,180,115,255])
a=np.load(W/'disruptor_echo-fx.npz');model('echo',a['pos'],a['uv'],a['tris'],[255,125,25,255])
# Heavy luminous-looking cannon orb, distinct from thin needles.
a=np.load(W/'energy_bolt-fx.npz');p=a['pos'].copy();p[:,0]*=2.8;p[:,2]*=2.8;p[:,1]=(p[:,1]-2)*2.8+4;model('cannon',p,a['uv'],a['tris'],[160,225,255,255])
# One connected double beam per cast; lengths are quantized in world subtiles.
rig=json.loads((W/'colossus/rig.json').read_text());weapons=[np.array(rig['bind'][rig['names'].index(n)])[:3,3]*5/12 for n in ['Ref_Weapon Right','Ref_Weapon Left']]
for length in range(1,21):
 p=[];uv=[];tri=[]
 for start in weapons:
  side=-1 if start[0]<0 else 1
  end=np.array([side*.15,.8,-2.0*float(length)]);axis=end-start;axis/=np.linalg.norm(axis);right=np.array([1.,0.,0.]);up=np.cross(axis,right);up/=np.linalg.norm(up)
  k=len(p)
  for pos in [start,end]:
   for i in range(9):ang=math.tau*i/8;p.append(pos+.065*(right*math.cos(ang)+up*math.sin(ang)));uv.append([i/8,0 if len(p)-k<=9 else 1])
  for i in range(8):tri.extend([[k+i,k+i+1,k+i+9],[k+i+1,k+i+10,k+i+9]])
 model('beam_'+chr(96+length),np.array(p),np.array(uv),np.array(tri),[255,230,145,255])
# Protoss guardian seal: 20 yards = 30 subtiles = 60 HD world units.
p=[];uv=[];tri=[]
def strip(a,b,width=.10):
 a=np.array(a,float);b=np.array(b,float);v=b-a;side=np.cross(v,[0,1,0]);side/=max(np.linalg.norm(side),1e-9);k=len(p)
 for q in [a-side*width,a+side*width,b-side*width,b+side*width]:p.append(q);uv.append([0,0])
 tri.extend([[k,k+1,k+2],[k+1,k+3,k+2],[k+2,k+1,k],[k+2,k+3,k+1]])
def point(angle,radius=60,y=.4):return [radius*math.cos(angle),y,radius*math.sin(angle)]
for sector in range(48):
 a=math.tau*sector/48
 for j in range(4):strip(point(a+j*.022),point(a+(j+1)*.022))
 if sector%2==0:
  center=np.array(point(a+.045,58.7))
  for j in range(6):
   v=math.tau*j/6;w=math.tau*(j+1)/6
   strip(center+[math.cos(v)*.8,0,math.sin(v)*.8],center+[math.cos(w)*.8,0,math.sin(w)*.8],.07)
for sector in range(12):
 a=math.tau*sector/12;center=np.array(point(a));k=len(p)
 for q in [center+[0,3.4,0],center+[0,.1,0],center+[.65,1.3,0],center+[0,1.3,.65],center+[-.65,1.3,0],center+[0,1.3,-.65]]:p.append(q);uv.append([0,0])
 for j in range(4):tri.extend([[k,k+2+j,k+2+(j+1)%4],[k+1,k+2+(j+1)%4,k+2+j]])
model('sigil',np.array(p),np.array(uv),np.array(tri),[50,200,255,255])
j=json.loads((O/'data/hd/missiles/sc2_sigil.json').read_text());glow=json.loads((O/'data/hd/missiles/sc2_sentry_core.json').read_text())
for typ,ds in glow['dependencies'].items():
 for d in ds:
  if d not in j['dependencies'][typ]:j['dependencies'][typ].append(d)
for sector in range(12):
 e=copy.deepcopy(glow['entities'][1]);e['name']='sigil_glow_'+str(sector);e['id']=2900000000+sector
 for c in e['components']:
  if c['type']=='TransformDefinitionComponent':
   x,y,z=point(math.tau*sector/12,y=1.5);c['position']=dict(x=x,y=y,z=z);c['scale']=dict(x=.12,y=.12,z=.12)
 j['entities'].append(e)
save('data/hd/missiles/sc2_sigil.json',j)
save('sc2-model-records.json',records);(Path(__file__).parent/'fx-assets.json').write_text(json.dumps(sorted(x for x in assets if x.startswith('data/')),indent=2));print('Built direct spike, echo, cannon and 20 connected double-beam models')
