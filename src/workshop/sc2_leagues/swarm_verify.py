"""Verify Workshop Hive overlays or an installed data directory."""
import csv,struct,json,sys
from pathlib import Path
root=Path(sys.argv[1])
def load(path):return json.loads((root/path).read_bytes())
def rows(key):
 with (root/base/(key+'.txt')).open(encoding='utf-8-sig',newline='') as f:return list(csv.DictReader(f,delimiter='\t'))
def one(table,k,v):
 a,=[r for r in rows(table) if r[k]==str(v)]
 return a
for base in ('global/excel','global/excel/base'):
 assert [int(r['Id']) for r in rows('levels') if r['Id'].isdigit()]==list(range(176))
 level=one('levels','Id',172)
 assert level['Portal']=='1' and level['LevelName']=='WsHive' and level['OffsetX']=='2900'
 assert one('lvlprest','LevelId',172)['File1']=='Workshop/swarm.ds1'
 orbit=one('levels','Id',175)
 assert (orbit['LevelName'],orbit['Portal']) in (('WsSiege172','0'),('WsOrbit','1'))
 assert one('levels','Id',174)['Portal']=='1'
 domain=one('misc','code','Wpb')
 orb=one('misc','code','Wkb')
 assert orb['cost']==domain['cost']=='1000000'
 assert orb['AkaraMin']==orb['AkaraMax']==orb['PermStoreItem']=='1'
 assert one('cubemain','input 1','Wkb')['output']=='Red Portal,lvl=172,qty=1'
 for i,k in enumerate(['ws_blades','ws_growth','ws_brood','ws_cocoon']):
  row=one('monstats','*hcIdx',1855+i)
  assert row['Id']==row['MonStatsEx']==one('monstats2','Id',k)['Id']
  assert all(v==('Ws Hive Reward' if i==0 else '') for col,v in row.items() if col and col.startswith('TreasureClass'))
 tc=one('treasureclassex','Treasure Class','Ws Hive Reward')
 assert tc['Picks']=='-6' and tc['Prob1']=='1' and tc['Item1']=='WsHiveHeart'
 orig=one('treasureclassex','Treasure Class','Ws Regent Reward')
 assert all(tc[k]==orig[k] for k in tc if k not in ('Treasure Class','Item1'))
 unique=one('uniqueitems','*ID',1582)
 assert unique['index']==tc['Item1'] and unique['par8']=='Primal Ascension'
 assert unique['prop4']=='ws-pet-damage' and unique['prop5']=='ws-pet-life'
 pet=one('skills','*Id',729)
 regular=one('skills','*Id',355)
 assert regular['summon']=='ws_sc2_zergling_pet' and pet['summon']=='ws_primal_zergling'
 assert pet['pettype']==regular['pettype']=='ws_sc2_zerglings' and pet['srvdofunc']=='119'
 assert not pet['rightskill'] and not pet['leftskill'] and pet['petmax']==regular['petmax']
 assert all(pet[k]==v for k,v in regular.items() if k and k.startswith('passive'))
 original=one('monstats','*hcIdx',1827)
 brood=one('monstats','*hcIdx',1866)
 assert original['Id']==regular['summon'] and brood['Id']==brood['BaseId']==brood['MonStatsEx']==pet['summon']
 assert brood['AI']=='DruidWolf' and brood['threat']==brood['killable']=='0' and brood['Align']=='1'
 assert all(brood[k]==v for k,v in original.items() if k not in ('Id','*hcIdx','BaseId','NextInClass','MonStatsEx','threat'))
 model=one('monstats2','Id',brood['MonStatsEx'])
 assert model['noSel']=='1' and all(model[k]=='0' for k in ('isAtt','isSel','alSel','shiftSel','corpseSel'))
 common=one('monstats2','Id',original['MonStatsEx'])
 assert common['isAtt']==common['isSel']=='1' and original['threat']=='10'
 assert [r['*Id'] for r in rows('skills') if r['summon']==brood['Id']]==['729']
 skill=one('skills','*Id',728)
 assert skill['skill']==unique['par8'] and skill['localdelay']=='750' and not skill['SrcDam']
 desc=one('skilldesc','skilldesc',skill['skilldesc'])
 assert desc['IconCel']=='54' and not desc.get('descdam') and desc['str long']=='WsAscLong'
 for i,k in enumerate(('ws_ascension','ws_creep')):assert one('states','*ID',390+i)['state']==k
 cocoon=one('states','*ID',392)
 assert cocoon['state']=='ws_cocoon' and cocoon['gfxclass']=='1858'
 assert cocoon['transform']==cocoon['disguise']==cocoon['gfxtype']=='1'
 assert one('monstats','*hcIdx',1858)['NameStr']=='WsQueen'
labels=load('local/lng/strings/item-names.json')
for k in ('WsQueen','WsHive','WsNest','WsAscLong','WsAscend','WsHiveHelp','Wkb','WsHiveHeart','WsGrowth','WsBrood'):
 row,=[r for r in labels if r['Key']==k]
 for lang in ('deDE','enUS'):assert max(map(len,row[lang].splitlines()))<=40
assert b'ws_ascension\t390\ttimer\t0\t0\t728' in (root/'global/excel/d2rloader/buffhud/buff-hud.txt').read_bytes()
raw=(root/'global/tiles/workshop/swarm.ds1').read_bytes()
wall,orient,floor=[struct.unpack_from('<18605I',raw,32+74420*i) for i in range(3)]
free={(i%305,i//305) for i,v in enumerate(floor) if v and not wall[i]}
def flood(x,z):
 todo=[(x,z)];seen=set()
 while todo:
  x,z=todo.pop()
  if (x,z) in free and (x,z) not in seen:
   seen.add((x,z));todo.extend([(x+1,z),(x-1,z),(x,z-1),(x,z+1)])
 return seen
road,arena=flood(151,30),flood(285,30)
assert not road&arena and road|arena==free and (265,30) in road and (272,30) in arena
entities=load('hd/env/preset/workshop/swarm.json')['entities']
tiles=set();walls=0
for e in entities:
 t,m=e['components']
 if m['floorModel']:
  p=t['position'];x,z=int(p['x']/10),int(p['z']/10)
  tiles.update((a,b) for a in range(x-2,x+2) for b in range(z-2,z+2))
 else:walls+=1
assert free<=tiles and walls==sum(bool(x) for x in wall)
for suffix in ['.sprite','.lowend.sprite']:
 data=(root/('hd/global/ui/spells/submenu/skillicon'+suffix)).read_bytes()
 _,fw,w,h,_,n=struct.unpack_from('<HH4I',data,4)
 assert n==62 and len(data)==40+w*h*4
 for k in [54,55]:
  assert any(data[40+(h//2*w+k*(w//n))*4:40+(h//2*w+k*(w//n)+fw)*4])
 for kind in ['heart','orb']:
  raw=(root/('hd/global/ui/items/misc/uniquecharm/ws_hive_'+kind+suffix)).read_bytes()
  assert any(raw[43::4])
m=load('hd/character/monsters.json')
assert m['ws_primal_zergling']==m['ws_sc2_zergling_pet']=='zergling_test'
assert m['ws_blades']=='ws_blades' and m['ws_brood']==m['ws_sc2_nyduscanal']
for rel in ['.json','/animation/combined.animations','/torso_lod0.model','/skeleton/ws_blades.skeleton','/ws_blades_state_machine.json']:
 assert (root/('hd/character/enemy/ws_blades'+rel)).is_file()
assert m['ws_cocoon']=='ws_cocoon'
basepath='hd/character/enemy/ws_cocoon'
assert load(basepath+'.json')['name']=='ws_cocoon'
assert load('hd/model_lod_desc.json')['data/'+basepath+'/torso.model']['lods']==2
deps=load(basepath+'.json')['dependencies']
assert deps['skeletons']==[{'path':'data/'+basepath+'/skeleton/ws_cocoon.skeleton'}]
assert deps['models']==[{'path':'data/'+basepath+'/torso.model'}]
assert deps['json']==[{'path':'data/'+basepath+'/ws_cocoon_state_machine.json'}]
for part in ['animation/combined.animations','torso_lod0.model','skeleton/ws_cocoon.skeleton','ws_cocoon_state_machine.json']:
 assert (root/basepath/part).stat().st_size>0
cache=load('hd/texture_desc_cache.json')
for usage in ('albedo','normal','orm'):
 path=basepath+'/textures/'+usage+'texture.texture'
 assert {'path':'data/'+path} in deps['textures'] and (root/path).is_file()
 rec,=[e for e in cache if e['filename']=='data/'+path]
 assert rec['width']==rec['height']==512 and rec['levels']==7
for lang in ['deDE','enUS']:
 short,=[r[lang] for r in labels if r['Key']=='WsAscShort']
 assert short==next(r[lang] for r in labels if r['Key']=='WsAscLong')
 assert ('Gegner ignorieren ihn' if lang=='deDE' else 'enemies ignore') in short
 assert all(x in short for x in ('50%','25%','3%','20%','30'))
print('PASS Hive data',root,len(road),len(arena),walls)
