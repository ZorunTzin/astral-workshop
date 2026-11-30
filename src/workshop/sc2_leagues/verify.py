"""Verify installed data against approved effects and private event invariants."""
from pathlib import Path
import csv,json,sys
R=Path(sys.argv[1]);HERE=Path(__file__).parent
from sc2_leagues.data import BUILDINGS,UNITS
from leagues.crafting import RULES,COST
B=json.loads((HERE/'data.json').read_text())
def rows(n,pre=''):return list(csv.DictReader((R/f'data/global/excel/{pre}{n}.txt').open(encoding='utf-8-sig'),delimiter='\t'))
for pre in ['','base/']:
 mons={r['Id']:r for r in rows('monstats',pre)};props={r['code']:r for r in rows('properties',pre)}
 for n,cid in B['buildings'].items():
  r=mons['ws_sc2_'+n];assert int(r['*hcIdx'])==cid and r['Velocity']==r['Run']=='0' and r['AI']=='Idle' and r['killable']=='1'
  assert all(int(r['Exp'+suffix])=={'pylon':3200,'warpgate':5000,'nexus':8400,'nyduscanal':5000}[n] for suffix in ('','(N)','(H)'))
 sounds={r['Sound']:r for r in rows('sounds',pre)};profiles={r['Id']:r for r in rows('monsounds',pre)}
 for building,name in [('nexus','protoss'),('nyduscanal','nydus')]:
  profile=profiles[mons['ws_sc2_'+building]['MonSound']];sound=sounds['ws_sc2_'+name+'_spawn']
  assert profile['Init']==sound['Sound'] and sound['Loop']=='0' and sound['IsLocal']=='1'
  assert sound['Is2D']=='0' and sound['Tracking']=='1'
  missile=next(r for r in rows('missiles',pre) if r['Missile']=='ws_sc2_'+name+'_spawn_audio')
  assert not missile['TravelSound'] and missile['ClientSend']=='1' and missile['CollideType']=='0' and missile['SrcDamage']=='0'
  assert (R/'data/local/sfx'/sound['FileName']).read_bytes()[:4]==b'fLaC'
 assert all(sounds['ws_sc2_nydus_spawn'][k]==v for k,v in sounds['ws_sc2_protoss_spawn'].items() if k not in ('Sound','*Index','FileName','Volume Min','Volume Max'))
 assert sounds['ws_sc2_nydus_spawn']['Volume Min']==sounds['ws_sc2_nydus_spawn']['Volume Max']=='255'
 assert all(profiles['ws_sc2_nyduscanal'][k]==v for k,v in profiles['ws_sc2_nexus'].items() if k not in ('Id','Init'))
 skill=next(r for r in rows('skills',pre) if r['skill']=='Workshop Nydus Spawn Sound')
 assert all(not skill[k] for k in ('srvdofunc','cltdofunc','srvmissile','cltmissile','dosound'))
 for suffix in ('','(N)','(H)'):
  for field in ('A1MinD','A1MaxD'):assert int(mons['ws_sc2_baneling'][field+suffix])==2*int(mons['suicideminion1'][field+suffix])
 for n,cid in B['units'].items():
  r=mons['ws_sc2_'+n];assert int(r['*hcIdx'])==cid and all(not v or v=='0' for k,v in r.items() if k.startswith(('TreasureClass','Exp')))
 tc=rows('treasureclassex',pre)
 for race,code in [('protoss','q'),('zerg','r')]:
  indices=[next(i for i,r in enumerate(tc) if r['Treasure Class']==f'ws_sc2_{race}_{tier}') for tier in range(3)];assert indices==list(range(indices[0],indices[0]+3))
  for index in indices:
   r=tc[index];assert r['Picks']=='1' and r['NoDrop']=='0' and sum(int(r[f'Prob{i}']) for i in range(1,5))==100
   assert [r[f'Item{i}'] for i in range(1,5)]==[f'L{code}{i}' for i in range(1,5)]
 recipes=[r for r in rows('cubemain',pre) if r['description'].startswith('Workshop League Orb ')];assert len(recipes)==80
 for r in recipes:
  m=ord(r['input 2'][1])-110;t=int(r['input 2'][2])-1;g={'weap':0,'armo':1,'ring':2,'amul':2}[r['input 1']]
  expected=[]
  for prop,values,param in RULES[m*3+g]:
   v=values[t]
   if v:expected.append((prop,param,*(v if isinstance(v,tuple) else (v,v))))
  expected.append(('ws-orb-level',0,COST[t],COST[t]))
  actual=[(r[f'mod {i}'],int(r[f'mod {i} param'] or 0),int(r[f'mod {i} min']),int(r[f'mod {i} max'])) for i in range(1,6) if r[f'mod {i}']]
  assert actual==expected and r['op']=='15' and r['param']=='265'
 assert [props['ws-orb-speeds'][f'stat{i}'] for i in range(1,6)]==['item_fasterattackrate','item_fastercastrate','item_fastermovevelocity','item_fasterblockrate','item_fastergethitrate']
 assert [props['ws-orb-pierce'][f'stat{i}'] for i in range(1,5)]==['passive_fire_pierce','passive_ltng_pierce','passive_cold_pierce','passive_pois_pierce']
 for r in rows('levels',pre):assert not any(v.startswith('ws_sc2_') for v in r.values())
 for r in rows('misc',pre):
  if r['code'] in [f'L{x}{i}' for x in 'qr' for i in range(1,5)]:assert r['spelldescstr'].startswith('LeagueOrbHelp')
registry=json.loads((R/'data/hd/character/monsters.json').read_text())
for n in BUILDINGS:
 assert registry['ws_sc2_'+n]==n+'_test'
 p=R/f'data/hd/character/enemy/{n}_test.json';j=json.loads(p.read_text())
 for deps in j['dependencies'].values():
  for d in deps:
   if 'path' in d:
    q=R/d['path'];assert q.exists() or (q.suffix=='.model' and q.with_name(q.stem+'_lod0.model').exists()),d
print('PASS both table sets: stationary buildings, private zero-loot units, contiguous tier TCs, 80 exact recipes, five speeds, four resist pierces, model dependencies, no ordinary spawn leakage')
