from pathlib import Path
import csv,json
R=Path(__file__).resolve().parents[3]
for pre in ['','base/']:
 root=R/'data/global/excel'/pre
 def rows(name,key):return {r[key]:r for r in csv.DictReader((root/(name+'.txt')).open(),delimiter='\t')}
 mon=rows('monstats','Id');ex=rows('monstats2','Id');miss=rows('missiles','Missile')
 for name in ['lurker','swarmhost']:
  r=mon[name+'_test'];assert r['Velocity']==r['Run']=='0';assert ex[r['MonStatsEx']]['mWL']=='0'
 z=mon['zergling_test'];assert int(z['Velocity'])>=15 and int(z['MinGrp'])>=8 and int(z['maxHP'])<=18
 c=ex[mon['colossus_test']['MonStatsEx']];assert int(c['htHeight'])>=200 and int(c['htWidth'])>=130
 for name,key in [('queen','needle'),('locust','needle'),('roach','acid'),('hydralisk','hydra')]:assert mon[name+'_test']['MissA2']=='workshop_sc_'+key
 assert miss['workshop_sc_bile']['Vel']=='8' and miss['workshop_sc_bile']['ClientSend']=='0'
 assert miss['workshop_sc_fungal']['pCltDoFunc']=='4' and miss['workshop_sc_fungal']['SrcDamage']=='0'
 assert miss['workshop_sc_acid']['EType']=='pois'
 for row in mon.values():
  if row['*hcIdx'].isdigit() and 1780<=int(row['*hcIdx'])<=1802:assert ex[row['MonStatsEx']]['corpseSel']=='0'
rig=json.loads((R/'build/zerg/baneling/rig.json').read_text());assert rig['clips']['walk']['source']=='Walk Superior'
for name in ['sentry','archon','colossus','hightemplar','lurker']:
 j=json.loads((R/f'data/hd/character/enemy/{name}_test.json').read_text());p=next(c for c in j['entities'][0]['components'] if c['type']=='DefinitionPreloadComponent');assert len(p['missiles'])>=10
print('PASS immobilization, Zergling swarm balance, Colossus selection rectangle, projectile bindings/preloads, poison, corpses and Baneling roll clip')

for unit in ['zergling','baneling','hydralisk','roach','queen','ravager','lurker','infestor','swarmhost','locust','lurker_burrowed','swarmhost_burrowed']:
 j=json.loads((R/f'data/hd/character/enemy/{unit}_test.json').read_text());c=next(c for c in j['entities'][0]['components'] if c.get('name')=='workshop_sc_size');assert set(c['scale'].values())=={.5 if unit=='zergling' else .7}
assert mon['archon_test']['AI']=='ThornHulk' and not mon['archon_test']['MissA2'] and ex[mon['archon_test']['MonStatsEx']]['MeleeRng']=='4'
assert mon['immortal_test']['MissA2']=='workshop_sc_cannon'
print('PASS Zerg absolute size factors, Archon melee range/no missile, Immortal cannon')

assert miss['workshop_sc_fungal']['CltSubMissile1']=='poisonpuff'
for k in range(20):assert miss['workshop_sc_beam_'+chr(97+k)]['NumDirections']=='32'
