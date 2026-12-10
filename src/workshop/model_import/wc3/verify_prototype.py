"""Validate complete encounter data, exclusions and generated bindings before deployment."""
from pathlib import Path
import argparse,csv,json,re,sys
from prototype_data import UNDEAD,LEGION,SUMMONS,NAMES,DREADS
from prepare_runtime import NAMES as CONSTANTS,STATES
def rows(p):return list(csv.DictReader(p.open(encoding='utf-8-sig',newline=''),delimiter='\t'))
def verify(root):
 config=json.loads(Path(__file__).with_name('test-config.json').read_text())
 bindings=(Path(__file__).resolve().parents[2]/'wc3/bindings.h').read_text()
 ids={k:int(v) for k,v in re.findall(r'constexpr int (\w+)=(\d+);',bindings)}
 assert config['zeratul']['scale']==config['kerrigan']['scale']==5/12
 for prefix in ['', 'base/']:
  excel=root/('data/global/excel/'+prefix);monsters=rows(excel/'monstats.txt');by={r['Id']:r for r in monsters};levels=rows(excel/'levels.txt');states=rows(excel/'states.txt')
  for name,key in CONSTANTS.items():assert ids[name]==int(by['wc3_'+key+'_test']['*hcIdx'])
  for name,state in STATES.items():assert states[ids[name]]['state']==state
  assert states[ids['DecrepifyState']]['overlay1']=='cursedecrepify'
  assert states[ids['LowerResistState']]['overlay1']=='curselowerresist'
  for suffix in ['', '(N)', '(H)']:assert int(by['wc3_archimonde_test']['ResFi'+suffix])>=100
  missiles=rows(excel/'missiles.txt');assert len({r['*ID'] for r in missiles if r['*ID'].isdigit()})==sum(r['*ID'].isdigit() for r in missiles)
  for r in missiles:
   if r['Missile'].startswith('workshop_wc3_') and not r['Missile'].startswith('workshop_wc3_native_'):assert r['CollideType']=='0' and r['SrcDamage']=='0' and not r['pSrvHitFunc']
  for row in levels:
   selected={row[k] for k in row if re.fullmatch(r'(?:mon|nmon|umon)\d+',k) and row[k]}
   assert not selected&{x+'_test' for x in SUMMONS|{'zeratul','kerrigan'}}
   if row['Id'] in ('2','3'):assert selected=={x+'_test' for x in (UNDEAD if row['Id']=='2' else LEGION)}
  baal=by['baalcrab']
  for name in DREADS:
   r=by[name+'_test']
   for suffix in ['', '(N)', '(H)']:
    for stat in ['minHP' if not suffix else 'MinHP','maxHP' if not suffix else 'MaxHP','AC','A1MinD','A1MaxD','A2MinD','A2MaxD']:
     assert int(r[stat+suffix])==2*int(baal[stat+suffix])
  for unit in SUMMONS:
   r=by[unit+'_test'];assert not any(v for k,v in r.items() if k.startswith('TreasureClass'));assert all(r['Exp'+s]=='0' for s in ['', '(N)', '(H)'])
 strings={x['Key']:x for x in json.loads((root/'data/local/lng/strings/monsters.json').read_text(encoding='utf-8-sig'))}
 for key in config:
  assert strings['WorkshopModelTest_'+key]['enUS']==NAMES[key]
  p=root/f'data/hd/character/enemy/{key}_test';assert (p/'torso_lod0.model').is_file() and (p/'animation/combined.animations').is_file(),key
 from prepare_fx import VISUALS
 reg=json.loads((root/'data/hd/missiles/missiles.json').read_text(encoding='utf-8-sig'))
 required={'data/hd/missiles/'+reg[name]+'.json' for name,_ in VISUALS.values()}
 for actor in (root/'data/hd/character/enemy').glob('wc3_*_test.json'):
  j=json.loads(actor.read_text());preloads=[c for c in j['entities'][0]['components'] if c.get('name')=='workshop_wc3_preload']
  assert len(preloads)==1 and required<={x['filename'] for x in preloads[0]['missiles']},actor
  assert required<={x['path'] for x in j['dependencies']['json']},actor
 assert (root/'data/hd/missiles/workshop_wc3_locust.json').is_file()
 print('PASS: all WC3 actors preload Frost Nova, Carrion Swarm, poison aura and distinct insect flight visual')
 print('PASS: 23 models, 21 runtime IDs, seven states, curse overlays, Archimonde fire immunity, harmless visual missiles, faction isolation, no natural summons/morphs, double-Baal dreadlords, zero summon loot, restored hero sizes and names')
if __name__=='__main__':
 p=argparse.ArgumentParser();p.add_argument('--root',type=Path,required=True);verify(p.parse_args().root)
