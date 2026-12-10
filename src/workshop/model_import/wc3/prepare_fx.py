"""Add harmless native visuals for WC3 abilities. No player skills are modified."""
from pathlib import Path
import argparse,json
from prepare_runtime import rows,encoded,REPO
VISUALS={'FrostNovaVisual':('workshop_wc3_frostnova','frostnova'),'CoilVisual':('workshop_wc3_deathcoil','bonespirit'),'SwarmVisual':('workshop_wc3_swarm','poisonnova')}
VISUALS.update(PoisonAuraVisual=('workshop_wc3_poison_aura','corpsepoisoncloud'),LocustVisual=('workshop_wc3_locust','bonespirit'))
def prepare(root):
 ids=None
 for pre in ['', 'base/']:
  p=root/('data/global/excel/'+pre+'missiles.txt');rs=rows(p);by={x['Missile']:x for x in rs};nextid=max(int(x['*ID']) for x in rs if x['*ID'].isdigit())+1;current={}
  for constant,(name,donor) in VISUALS.items():
   old=by.get(name);index=int(old['*ID']) if old else nextid
   if old is None:nextid+=1
   row=by[donor].copy();row.update(Missile=name,**{'*ID':str(index)},Skill='',pSrvDoFunc='1',pSrvHitFunc='',pSrvDmgFunc='',pCltDoFunc='1',pCltHitFunc='',Vel='16',MaxVel='16',Range='25',VelLev='0',ClientSend='0',CollideType='0',CollideKill='0',ClientCol='0',Explosion='0',SrcDamage='0',EType='',EMin='0',EMax='0',MinDamage='0',MaxDamage='0',AlwaysExplode='0',TravelSound='',HitSound='')
   for k in row:
    if k.startswith(('SubMissile','HitSubMissile','CltSubMissile','CltHitSubMissile','ExplosionMissile')):row[k]=''
   row={k:v for k,v in row.items() if k in rs[0]}
   if constant in ('PoisonAuraVisual','LocustVisual'):row.update(Vel='0',MaxVel='0')
   if old is None:rs.append(row)
   else:old.update(row)
   current[constant]=index
  if ids:assert current==ids,'base/live missile IDs differ'
  ids=current;p.write_bytes(encoded(rs))
 p=root/'data/hd/missiles/missiles.json';reg=json.loads(p.read_text(encoding='utf-8-sig'))
 for name,donor in VISUALS.values():reg[name]=reg[donor]
 reg['workshop_wc3_locust']='workshop_wc3_locust'
 p.write_text(json.dumps(reg,separators=(',',':')))
 # Different insect appearance for the autonomous raven-like attack/return swarm.
 # Reuse the already imported SC2 locust, as a small elevated missile visual.
 import copy,shutil
 locust=json.loads((REPO/'data/hd/character/enemy/locust_test.json').read_text())
 locust['name']='workshop_wc3_locust'
 for entity in locust['entities']:
  entity['components']=[c for c in entity['components'] if c['type']!='DefinitionPreloadComponent']
  if entity['name']=='entity_root':
   entity['components'].append({'type':'TransformDefinitionComponent','name':'locust_flight_transform','position':{'x':0,'y':1.5,'z':0},'orientation':{'x':0,'y':0,'z':0,'w':1},'scale':{'x':0.3,'y':0.3,'z':0.3},'inheritOnlyPosition':False})
 (root/'data/hd/missiles/workshop_wc3_locust.json').write_text(json.dumps(locust,indent=2))
 files=sorted(set('data/hd/missiles/'+reg[name]+'.json' for name,_ in VISUALS.values()))
 # HD entities must preload custom definitions, as in the working SC2 pipeline.
 for actor in (root/'data/hd/character/enemy').glob('wc3_*_test.json'):
  j=json.loads(actor.read_text());deps=j['dependencies']['json']
  for f in files:
   if {'path':f} not in deps:deps.append({'path':f})
  components=j['entities'][0]['components'];components[:]=[c for c in components if c.get('name')!='workshop_wc3_preload']
  components.append({'type':'DefinitionPreloadComponent','name':'workshop_wc3_preload','missiles':[{'type':'UnitDefinitionListEntry','name':'wc3_projectile_'+str(i),'filename':f} for i,f in enumerate(files)],'overlays':[],'minions':[]})
  actor.write_text(json.dumps(j,indent=2))
 (REPO/'src/workshop/wc3/fx_bindings.h').write_text('#pragma once\nnamespace WC3 {\n'+''.join(f'inline constexpr int {n}={v};\n' for n,v in ids.items())+'}\n')
 print('Prepared five collision-free WC3 visuals and explicit actor preloads')
if __name__=='__main__':
 p=argparse.ArgumentParser();p.add_argument('--root',type=Path,required=True);prepare(p.parse_args().root)
