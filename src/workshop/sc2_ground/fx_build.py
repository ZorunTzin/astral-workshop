"""Private SC2 HD attacks: native meshes and independently timed PopcornFX effects."""
from pathlib import Path
import sys,json,copy,math,struct,zlib,csv,io,datetime,shutil
import numpy as np
R=Path(__file__).resolve().parents[3];W=R/'build/sc2_ground';OUT=R/'build/sc2_fx/overlay';TOOL=R/'build/ultralisk/tools';sys.path.insert(0,str(TOOL/'d2rAI-toolkit'))
from hdkit.formats import d2r_mesh as mesh,model_lod_desc as lod
from hdkit.formats.hd_particles import ParticleFile
from hdkit.fx import graph,cbvm
from hdkit.fx.lang import decompile,compile
assets=set();model_records={}
def save(rel,data):
 p=OUT/rel;p.parent.mkdir(parents=True,exist_ok=True);p.write_bytes(data if isinstance(data,bytes) else json.dumps(data,indent=2).encode());assets.add(rel)
def sphere(radius,height=0,n=24,m=12,stretch=1):
 p=[];uv=[];tri=[]
 for j in range(m+1):
  a=math.pi*j/m
  for i in range(n+1):
   b=2*math.pi*i/n;p.append([radius*math.sin(a)*math.cos(b),height+radius*stretch*math.cos(a),radius*math.sin(a)*math.sin(b)]);uv.append([i/n,j/m])
 for j in range(m):
  for i in range(n):
   k=j*(n+1)+i;tri.extend([[k,k+1,k+n+1],[k+1,k+n+2,k+n+1]])
 return np.array(p),np.array(uv),np.array(tri)
def hole():
 p=[[0,.04,0]];uv=[[.5,.5]];tri=[];n=48
 for rad,y in [(2.1,.05),(2.8,.5),(3.4,.08)]:
  for i in range(n):
   a=2*math.pi*i/n;rr=rad*(1+.06*math.sin(i*2.7));x,z=rr*math.cos(a),rr*math.sin(a);p.append([x,y+.07*math.sin(i*1.9),z]);uv.append([.5+x/7,.5+z/7])
 for i in range(n):tri.append([0,1+i,1+(i+1)%n])
 for j in range(2):
  for i in range(n):a=1+j*n+i;b=1+j*n+(i+1)%n;c=a+n;d=b+n;tri.extend([[a,c,b],[b,c,d]])
 return np.array(p),np.array(uv),np.array(tri)
def spikes():
 p=[];uv=[];tri=[]
 for x,z,h in [(-.8,0,3.8),(.6,.3,5),(0,-.8,3)]:
  k=len(p);p.append([x+.25,h,z]);uv.append([.5,0])
  for i in range(9):a=i*math.tau/8;p.append([x+.5*math.cos(a),.03,z+.5*math.sin(a)]);uv.append([i/8,1])
  for i in range(8):tri.append([k,k+i+1,k+i+2])
 return np.array(p),np.array(uv),np.array(tri)
def beam():
 p=[];uv=[];tri=[]
 for z in [-2.6,2.6]:
  for i in range(9):a=i*math.tau/8;p.append([.16*math.cos(a),1.5+.16*math.sin(a),z]);uv.append([i/8,(z+2.6)/5.2])
 for i in range(8):tri.extend([[i,i+1,i+9],[i+1,i+10,i+9]])
 return np.array(p),np.array(uv),np.array(tri)
def build_model(name,geo):
 p,uv,tri=geo;n=np.zeros_like(p)
 for t in tri:
  normal=np.cross(p[t[1]]-p[t[0]],p[t[2]]-p[t[0]])
  for i in t:n[i]+=normal
 n/=np.maximum(np.linalg.norm(n,axis=1,keepdims=True),1e-10)
 g,t=mesh.load_model(W/'fx_sources/disk.model');keep=t['Meshes'][0]['Name'];bone=t['Skeletons'][0]['Bones'][0]['Name'];mesh.replace_with_mesh(t,keep,p,n,uv,tri,bone=bone)
 path=f'data/hd/vfx/sc2/{name}.model';q=OUT/path.replace('.model','_lod0.model');q.parent.mkdir(parents=True,exist_ok=True);mesh.write_model(g,t,q);assets.add(q.relative_to(OUT).as_posix())
 source='data/hd/vfx/meshes/FX_Mesh_Diskmesh_wide_subdiv_Fanaticism.model';rec=lod.records((R/'build/ultralisk/donor/hd/model_lod_desc.bin').read_bytes(),source);sub=copy.deepcopy(rec['lods'][0]['meshes'][0]);sub['bounds']=[p.min(0).tolist(),p.max(0).tolist()];sub['bones']=1
 model_records[path]={'bounds':sub['bounds'],'model_type':rec['model_type'],'lods':[{'meshes':[sub]}]};np.savez_compressed(W/(name+'-fx.npz'),pos=p,uv=uv,tris=tri);return path
# Full neutral Disruptor silhouette, baked out of the already verified skin.
d=np.load(W/'disruptor/neutral-preview.npz');ghost=build_model('disruptor_echo',(d['pos']*.8,d['uv'],d['tris']))
models={'hole':build_model('burrow_hole',hole()),'spikes':build_model('lurker_spines',spikes()),'core':build_model('sentry_core',sphere(1.5,4)),'bubble':build_model('guardian_bubble',sphere(11,2,32,16,.8)),'archon':build_model('archon_halo',sphere(4.5,5,28,14,1.2)),'bolt':build_model('energy_bolt',sphere(.5,2,12,8)),'beam':build_model('thermal_beam',beam()),'echo':ghost}
# Small engine textures are authored directly; RGBA8 with a standard D2R header.
def texture(name,arr):
 h,w,_=arr.shape;data=struct.pack('<IHH7I',0x2845443c,31,258,w,h,1,0,0,1,4)+struct.pack('<II',w*h*4,4)+arr.astype(np.uint8).tobytes();path=f'data/hd/vfx/sc2/{name}.texture';save(path,data);return path
white=texture('white',np.full((4,4,4),255,dtype=np.uint8));yy,xx=np.mgrid[:64,:64];dist=np.sqrt((xx-31.5)**2+(yy-31.5)**2)/32;noise=(np.sin(xx*7+yy*13)*np.cos(xx*11-yy*3)+1)*.5;rgb=np.clip((dist-.45)*3,0,1)*(70+noise*40)+3;dirt=np.stack([rgb,rgb*.66,rgb*.35,np.full_like(rgb,255)],axis=-1);dirtpath=texture('burrow_dirt',dirt)
source=(R/'src/workshop/goblins/glow_source/aura_fanatic.particles').read_bytes()
def particle(name,model,color,alpha=1,tex=white,blend=0,pulse=False):
 pf=ParticleFile(source)
 for i,rr in enumerate(pf.renderers()):
  pf.set_enabled(rr,i==0)
  if i==0:
   pf.set_texture(rr,'General.Mesh',model)
   for key in ['Blend.TextureBase','Blend.TextureBlend','BlendMask.Mask','AlphaMask.Mask','AlphaRemap.AlphaMap']:pf.set_texture(rr,key,tex if key=='Blend.TextureBase' else white)
 ops=[{'op':'prop','renderer':0,'name':n,'value':v} for n,v in [('Transparency',True),('Transparency.Type',blend),('Blend',True),('BlendMask',False),('AlphaMask',False),('AlphaRemap',False),('EnableAuraStencil',False),('BackfaceCulling',False),('SoftParticles',False),('ModelInstanceTracking',False),('MonsterFade',False)]]
 raw=graph.apply_edits(pf.data(),ops);pf=ParticleFile(raw);scripts={s.obj+1:s for s in cbvm.scripts(pf)};updated=[]
 for ident in [131,132,133]:
  old=scripts[ident];text=decompile(old);head=text[:text.index('\n\n',text.index('extern int EffectID'))]
  if ident==131:head=head.replace('extern none;', 'extern ctx ParticleContextS = "ParticleContextS" [4 2 1];\nextern none;')
  if ident==131:body='self._1 = scene.orientation_fu_norm(xform_l2w_f_masked(float3(0.0,0.0,1.0),2),float3(0.0,1.0,0.0));\nself._0 = float3(1.0,1.0,1.0);\nself._2=1.0; self._3=1.0; self._5=1.0; self._6=1.0; self._A=1.0; self._9=int4(-1,-1,-1,-1); self._B=0.0; self._C=0.0; self._D=0.0;'
  else:
   a=str(float(alpha))+(' * (0.85 + 0.15 * sin(scene.time * 6.0))' if pulse else '')
   body=f'self._11=float4({float(color[0])},{float(color[1])},{float(color[2])},{a});\nself._F=float4(1.0,1.0,0.0,0.0); self._10=float4(1.0,1.0,0.0,0.0);\nself._E=xform_l2w_f_masked(float3(0.0,0.0,0.0),19);\nself._12=effect.isRenderingEnabled();'
  new=compile(head+'\n\n'+body,base=old);new.obj=old.obj;updated.append(new)
 raw=cbvm.write_scripts(pf,updated);path=f'data/hd/vfx/sc2/{name}.particles';save(path,raw);return path
spec={'burrow':('hole',(1,1,1),1,dirtpath,2),'spines':('spikes',(.55,.4,.22),1,white,2),'sentry_core':('core',(.15,.7,1),.85,white,0),'shield':('bubble',(.2,.6,1),.16,white,2),'archon':('archon',(.12,.4,1),.22,white,0),'echo':('echo',(1,.32,.035),.38,white,2),'thermal':('beam',(1,.4,.07),.9,white,0),'plasma':('bolt',(.2,.65,1),1,white,0),'phase':('bolt',(.7,.2,1),1,white,0),'acid':('bolt',(.3,1,.06),1,white,0)}
particles={k:particle(k,models[m],col,a,tex,bl,k in ['archon','sentry_core']) for k,(m,col,a,tex,bl) in spec.items()}
base=json.loads((R/'data/hd/missiles/workshop_big_shot.json').read_text());root=copy.deepcopy(base['entities'][0]);root['components'][0]['rotationOverride']={'x':0,'y':0,'z':0,'w':1}
def effect_unit(name,p,model=None):
 deps={k:[] for k in base['dependencies']};deps['particles']=[{'path':p}];deps['textures']=[{'path':white},{'path':dirtpath}];deps['models']=[{'path':model}] if model else []
 e={'type':'Entity','name':'sc2_fx','id':zlib.crc32(name.encode()),'components':[{'type':'VfxDefinitionComponent','name':'sc2_fx','filename':p,'hardKillOnDestroy':True},{'type':'TransformDefinitionComponent','name':'sc_fx_transform','position':{'x':0,'y':0,'z':0},'orientation':{'x':0,'y':0,'z':0,'w':1},'scale':{'x':1,'y':1,'z':1},'inheritOnlyPosition':False}]}
 return {'dependencies':deps,'type':'UnitDefinition','name':name,'entities':[copy.deepcopy(root),e]}
for k,p in particles.items():save(f'data/hd/missiles/sc2_{k}.json',effect_unit('sc2_'+k,p,models[spec[k][0]]))
# Genuine smoke cloud and lightning strike prefabs retain their native animation.
for key,donor,scale in [('fungal','poison_smoke_puff',2.8),('storm_cloud','miasma_chains_cloud',1.5),('storm_bolt','lightning_strike',.65)]:
 j=json.loads((W/'fx_sources'/(donor+'.json')).read_text());j['name']='sc2_'+key
 for e in j['entities']:
  for c in e['components']:
   if c['type']=='VfxDefinitionComponent':c['hardKillOnDestroy']=True
   if c['type']=='TransformDefinitionComponent':c['scale']={v:scale for v in ['x','y','z']}
 save(f'data/hd/missiles/sc2_{key}.json',j)
# A visibly larger native Hydralisk needle; no tracking-dependent launch effect.
j=json.loads((W/'fx_sources/spike_fiend_missle.json').read_text());j['name']='workshop_sc_hydra'
for e in j['entities']:
 if any(c['type']=='ModelDefinitionComponent' for c in e['components']):
  c=next((c for c in e['components'] if c['type']=='TransformDefinitionComponent'),None)
  if c is None:c={'type':'TransformDefinitionComponent','name':'hydra_scale','position':{'x':0,'y':0,'z':0},'orientation':{'x':0,'y':0,'z':0,'w':1},'inheritOnlyPosition':False};e['components'].append(c)
  c['scale']={'x':2.5,'y':2.5,'z':2.5}
save('data/hd/missiles/workshop_sc_hydra.json',j)
# Native compiled glow programs: preserve the game's emitter lifecycle and tracking setup.
wisp=json.loads((W/'fx_sources/willowisp1.json').read_text());energy=json.loads((W/'fx_sources/energyshield.json').read_text())
for key,template,scale,height in [('sentry_core',wisp,.35,3),('archon',wisp,1.5,3),('shield',energy,1.8,-6)]:
 entity=copy.deepcopy(next(e for e in template['entities'] if any(c['type']=='VfxDefinitionComponent' for c in e['components'])))
 entity['components']=[c for c in entity['components'] if c['type']=='VfxDefinitionComponent']
 for c in entity['components']:c['hardKillOnDestroy']=True
 entity['components'].append({'type':'TransformDefinitionComponent','name':'native_energy_transform','position':{'x':0,'y':height,'z':0},'orientation':{'x':0,'y':0,'z':0,'w':1},'scale':{'x':scale,'y':scale,'z':scale},'inheritOnlyPosition':True})
 j={'type':'UnitDefinition','name':'sc2_'+key,'dependencies':copy.deepcopy(template['dependencies']),'entities':[copy.deepcopy(root),entity]}
 save('data/hd/missiles/sc2_'+key+'.json',j)
# Guardian dome: preserve native Energy Shield emitter/event bytecode. Only fixed
# scale, center and tint constants change. The opaque inner orb is disabled.
raw=(W/'fx_sources/energyshield.particles').read_bytes()
for old,new in [(.752,6.),(.75,0.)]:
 before=struct.pack('<8f',*([old]*8));assert before in raw;raw=raw.replace(before,struct.pack('<8f',*([new]*8)))
before=struct.pack('<8f',0,8,0,0,8,0,0,8);assert before in raw;raw=raw.replace(before,bytes(32))
# Tint both compiled platform copies, not only the simulator's selected graph.
old=struct.pack('<8f',*([1.0,0.9458971619606018,0.2866846024990082,0.2]*2));assert old in raw
raw=raw.replace(old,struct.pack('<8f',*([.04,.28,1.,.12]*2)))
blue=texture('guardian_blue',np.full((4,4,4),[12,95,255,32],dtype=np.uint8))
pf=ParticleFile(raw)
for i,r in enumerate(pf.renderers()):
 pf.set_enabled(r,i%2==0)
 for prop in ['Blend.TextureBase','Diffuse.DiffuseMap']:
  if prop in r.props:pf.set_texture(r,prop,blue)
 if 'Opaque' in r.props and r.props['Opaque'].value_at is not None:pf.set_property(r,'Opaque',False)
 if 'Transparency' in r.props and r.props['Transparency'].value_at is not None:pf.set_property(r,'Transparency',True)
 if 'ModelInstanceTracking' in r.props:pf.set_property(r,'ModelInstanceTracking',False)
 if 'MonsterFade' in r.props and r.props['MonsterFade'].value_at is not None:pf.set_property(r,'MonsterFade',False)
shieldpath='data/hd/vfx/sc2/guardian_native.particles';save(shieldpath,pf.data());particles['guardian_native']=shieldpath
j={'type':'UnitDefinition','name':'sc2_shield','dependencies':copy.deepcopy(energy['dependencies']),'entities':[copy.deepcopy(root),copy.deepcopy(energy['entities'][0])]}
j['dependencies']['particles']=[{'path':shieldpath}];j['dependencies']['textures'].append({'path':blue})
for c in j['entities'][1]['components']:
 if c['type']=='VfxDefinitionComponent':c['filename']=shieldpath
save('data/hd/missiles/sc2_shield.json',j)
# One native skill event emits a tiled Shock Web area, radius six subtiles.
j=json.loads((W/'fx_sources/expansion_shock_field.json').read_text());j['name']='sc2_storm_area';tile=copy.deepcopy(j['entities'][1]);j['entities']=j['entities'][:1]
for x in range(-6,7,2):
 for z in range(-6,7,2):
  if x*x+z*z>49:continue
  e=copy.deepcopy(tile);e['name']=f'storm_{x}_{z}';e['id']=zlib.crc32(e['name'].encode())
  for c in e['components']:
   if c['type']=='TransformDefinitionComponent':c['position']={'x':x,'y':0,'z':z}
   if c['type']=='VfxDefinitionComponent':c['hardKillOnDestroy']=True
  j['entities'].append(e)
save('data/hd/missiles/sc2_storm_area.json',j)
# Persist mesh records separately; installer merges them without touching unrelated caches.
save('sc2-model-records.json',model_records);save('sc2-particles.json',particles)
(R/'src/workshop/sc2_ground/fx-assets.json').write_text(json.dumps(sorted(x for x in assets if x.startswith('data/')),indent=2))
print('Built',len(assets),'SC2 visual assets')

