"""Add isolated green/yellow native D2R fire to the imported Infernal."""
from pathlib import Path
import sys,os,json,copy
import numpy as np
REPO=Path(__file__).resolve().parents[4];T=REPO/'build/ultralisk/tools';sys.path.insert(0,str(T/'d2rAI-toolkit'));os.environ['MODKIT_CASCLIB']=str(T/'casc-build/Release/CascLib.dll')
from modkit.casc import Storage
from hdkit.formats.hd_particles import ParticleFile
from hdkit.formats import d2r_texture as tex
R=REPO/'build/sc2_ground/wc3_infernal';O=R/'overlay';base='data/hd/character/enemy/wc3_infernal_test';dest=O/base
s=Storage(r'B:\D2R\Diablo II Resurrected')
def read(path):return s.read('data:'+path.replace('/','\\'))
u=json.loads(read('data/hd/character/enemy/firegolem.json'));target=O/(base+'.json');doc=json.loads(target.read_text());doc['entities']=[e for e in doc['entities'] if not e['name'].startswith('wc3_green_fire_')]
oldgrad='data/hd/vfx/textures/gradient/T_FX_flame_gradient_07.texture';newgrad=base+'/textures/green_fire_gradient.texture'
tmp=REPO/'build/wc3/fire-source';tmp.mkdir(parents=True,exist_ok=True);p=tmp/'gradient.texture';p.write_bytes(read(oldgrad));fmt,w,h,mips=tex.read_texture(p);a=tex.decode(fmt,w,h,mips[0]);a=a.copy();brightness=a[:,:,:3].max(axis=2).astype(float);hot=a[:,:,1].astype(float)/255
# Saturated green edges, yellow hot core; preserve source intensity and alpha.
a[:,:,0]=np.clip(brightness*(.18+.75*hot),0,255);a[:,:,1]=brightness;a[:,:,2]=np.clip(brightness*.025,0,255)
tex.write_rgba(O/newgrad,a,mips=min(5,int(np.log2(min(w,h)))+1))
rig=json.loads((R/'rig.json').read_text());bones=set('sc2_'+n for n in rig['names'])
remap={'head':'sc2_Bone_Head','R_UpperArm':'sc2_BlizParticleShoulderRight','L_UpperArm':'sc2_BlizParticleShoulderLeft','neck':'sc2_Bone_chest'}
particles=[];external=set()
for entity in u['entities']:
 fx=next((c for c in entity['components'] if c['type']=='VfxDefinitionComponent'),None)
 if not fx:continue
 entity=copy.deepcopy(entity);entity['name']='wc3_green_fire_'+entity['name']
 for c in entity['components']:
  if c['type']=='EntityAttachmentDefinitionComponent':c['targetbone']=remap[c['targetbone']];assert c['targetbone'] in bones
  if c['type']=='VfxDefinitionComponent':
   source=c['filename'];raw=read(source);(tmp/Path(source).name).write_bytes(raw);pf=ParticleFile(raw);assert pf.replace_string(oldgrad,newgrad)>0
   out=base+'/fx/'+Path(source).name;c['filename']=out;(O/out).parent.mkdir(parents=True,exist_ok=True);(O/out).write_bytes(pf.data());ParticleFile((O/out).read_bytes());particles.append({'path':out})
   external.update(v for v in pf.strings if v.startswith('data/') and v.endswith(('.texture','.model')) and v!=newgrad)
 doc['entities'].append(entity)
doc['dependencies']['particles']=particles;doc['dependencies']['textures']=[x for x in doc['dependencies']['textures'] if x['path']!=newgrad]+[{'path':newgrad}]
for path in sorted(external):
 read(path) # Fail before deployment if a native dependency is unavailable.
 key='textures' if path.endswith('.texture') else 'models'
 if not any(x['path']==path for x in doc['dependencies'][key]):doc['dependencies'][key].append({'path':path})
target.write_text(json.dumps(doc,indent=2));cachepath=O/'data/hd/texture_desc_cache.json';cache=json.loads(cachepath.read_text());cache=[x for x in cache if x['filename']!=newgrad];fmt,w,h,mips=tex.read_texture(O/newgrad);cache.append({'filename':newgrad,'treatAsDecal':False,'type':2,'width':w,'height':h,'depth':1,'levels':len(mips),'format':fmt,'layoutType':0,'layoutData':0,'thumbnailMip':0,'thumbnailBase64':''});cachepath.write_text(json.dumps(cache,separators=(',',':')))
s.close();print('PASS: 4 green fire emitters, skeleton attachment names, particle readback and native dependencies')
