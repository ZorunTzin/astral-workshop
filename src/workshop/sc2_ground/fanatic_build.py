"""Native Fanaticism for Sentry: texture-only tint, original particle bytecode."""
from pathlib import Path
import json,struct,zlib
R=Path(__file__).resolve().parents[3];H=Path(__file__).parent;S=R/'src/workshop/goblins/glow_source';O=R/'build/sc2_fx/overlay'
assets=set(json.loads((H/'fx-assets.json').read_text()))
def save(rel,raw):
 p=O/rel;p.parent.mkdir(parents=True,exist_ok=True);p.write_bytes(raw);assets.add(rel)
def padded(stem,old):return stem+'_'*(len(old)-len(stem)-8)+'.texture'
oldgrad='data/hd/vfx/textures/gradient/T_FX_FadedYellow_Gradient.texture';oldwhite='data/hd/vfx/textures/default/White.texture'
grad=padded('data/hd/vfx/sc2/fanatic_cyan',oldgrad);white=padded('data/hd/vfx/sc2/fanatic_dim',oldwhite)
raw=bytearray((S/'T_FX_FadedYellow_Gradient.texture').read_bytes());size,offset=struct.unpack_from('<II',raw,36);start=40+offset
for i in range(start,len(raw),4):
 v=max(raw[i:i+3])*.6
 for c,factor in enumerate((.06,.65,1.)):raw[i+c]=round(v*factor)
save(grad,raw)
raw=bytearray((S/'White.texture').read_bytes());size,offset=struct.unpack_from('<II',raw,36)
for i in range(40+offset,len(raw),4):raw[i:i+3]=bytes([35,130,180])
save(white,raw)
original=(S/'aura_fanatic.particles').read_bytes();particle=original.replace(oldgrad.encode(),grad.encode()).replace(oldwhite.encode(),white.encode())
assert particle.replace(grad.encode(),oldgrad.encode()).replace(white.encode(),oldwhite.encode())==original
path='data/hd/vfx/sc2/fanatic_cyan.particles';save(path,particle)
j=json.loads((S/'aura_fanatic.json').read_text());j['name']='workshop_sc_guardian_shield';j['dependencies']['particles']=[{'path':path}];j['dependencies']['textures'] += [{'path':grad},{'path':white}]
for e in j['entities']:
 e['name']='sc2_native_fanatic';e['id']=zlib.crc32(e['name'].encode())
 for c in e['components']:
  if c['type']=='VfxDefinitionComponent':c['filename']=path;c['hardKillOnDestroy']=True
 e['components'].append({'type':'TransformDefinitionComponent','name':'sentry_fanatic_transform','position':{'x':0,'y':0,'z':0},'orientation':{'x':0,'y':0,'z':0,'w':1},'scale':{'x':1.5,'y':1.5,'z':1.5},'inheritOnlyPosition':True})
save('data/hd/overlays/common/workshop_sc_guardian_shield.json',json.dumps(j,indent=2).encode())
(H/'fx-assets.json').write_text(json.dumps(sorted(assets),indent=2));print('PASS native Fanaticism bytecode unchanged; private blue/cyan textures and direct attachment built')
