from pathlib import Path
import struct,json,csv,sys
def verify(d):
 inv='uniquecharm/ws_void_jewel'
 entry,=[r['ws_void_jewel'] for r in json.loads((d/'hd/items/uniques.json').read_bytes()) if 'ws_void_jewel' in r]
 assert all(entry[t]==inv for t in ('normal','uber','ultra'))
 assert json.loads((d/('hd/items/misc/'+inv+'.json')).read_bytes())['dependencies']
 for suffix in ('.sprite','.lowend.sprite'):
  data=(d/('hd/global/ui/items/misc/'+inv+suffix)).read_bytes()
  v,fw,w,h,_,cnt=struct.unpack_from('<HH4I',data,4)
  assert v==31 and cnt==1 and w==fw and h==2*w and len(data)==40+w*h*4
  assert min(data[43::4])==0 and max(data[43::4])==255
  data=(d/('hd/global/ui/spells/submenu/skillicon'+suffix)).read_bytes()
  v,fw,w,h,_,cnt=struct.unpack_from('<HH4I',data,4)
  assert v==31 and cnt==62 and w==fw*cnt and len(data)==40+w*h*4
  def frame(k):return b''.join(data[40+(y*w+k*fw)*4:40+(y*w+k*fw+fw)*4] for y in range(h))
  assert sum(frame(58))>sum(frame(59))>0 and any(frame(60)) and frame(58)!=frame(60)
 labels={r['Key']:r for r in json.loads((d/'local/lng/strings/item-names.json').read_bytes())}
 reg=json.loads((d/'hd/character/monsters.json').read_bytes())
 assert (d/'local/sfx/workshop/regent/warning.flac').read_bytes()[:4]==b'fLaC'
 assert reg['ws_regent']==reg['ws_mirror']=='zeratul_test'
 assert labels['WsRegent']['enUS']=='Zeratul'
 mapping=json.loads((d/'hd/missiles/missiles.json').read_bytes())
 assert mapping['ws_regent_mark']=='meteor_target_indicator'
 for r in range(1,10):
  key='ws_regent_seal_'+str(r)
  assert mapping[key]==key and (d/('hd/missiles/'+key+'.json')).is_file()
 for pre in ('global/excel','global/excel/base'):
  def row(file,k,v):
   a,=[r for r in csv.DictReader((d/pre/(file+'.txt')).open(encoding='utf-8-sig'),delimiter='\t') if r[k]==v]
   return a
  for i,key in enumerate(['ws_regent','ws_obelisk','ws_mirror']):
   r=row('monstats','*hcIdx',str(1852+i))
   assert r['Id']==key and r['NameStr'] in labels and reg[key] and r['AI']==('Idle' if i else 'ThornHulk')
   if not i:assert r['Velocity']==r['Run']=='12'
   assert row('monstats2','Id',r['MonStatsEx'])['mKB']=='0'
   assert r['TreasureClass(H)']==('' if i else 'Ws Regent Reward')
  assert all(int(r['*ID'])==i for i,r in enumerate(csv.DictReader((d/pre/'missiles.txt').open(),delimiter='\t')))
  assert row('uniqueitems','index','WsVoidJewel')['*ID']=='1581'
  for radius in range(1,10):
   assert row('missiles','*ID',str(1164+radius))['Missile']=='ws_regent_seal_'+str(radius)
  assert row('monstats','Id','ws_regent')['Level(H)']=='120'
  drop=row('treasureclassex','Treasure Class','Ws Regent Reward')
  assert drop['Picks']=='-6' and drop['Item1']=='WsVoidJewel' and drop['Prob1']=='1'
  for i,key in enumerate(['Ws Goblin Crafting Materials','Runes 17','Act 5 (H) Equip C'],2):
   assert drop['Item'+str(i)]==key and row('treasureclassex','Treasure Class',key)
  cold=row('missiles','*ID','1174')
  assert cold['EType']=='cold' and cold['EMin']==cold['EMax']=='600' and cold['ELen']=='50'
  a=row('uniqueitems','index',drop['Item1'])
  assert a['index'] in labels and a['code']=='cm2' and a['invfile']=='ws_void_jewel'
  assert [a['prop'+str(i)] for i in range(1,9)]==['allskills','all-stats','swing2','cast2','move2','res-mag','red-dmg%','oskill']
  s=row('skills','skill',a['par8'])
  hit=row('missiles','*ID','1175')
  assert hit['Skill']==s['skill']=='Void Step' and hit['SrcDamage']==s['SrcDam']=='128'
  desc=row('skilldesc','skilldesc',s['skilldesc'])
  assert desc['str long']==desc['str short']=='WsVoidHelp'
  assert desc['str alt']==desc['str name']=='WsVoidStep'
  assert (desc['descdam'],desc['ddam calc1'],desc['ddam calc2'])==('7','100','0')
  for locale in labels['WsVoidHelp'].keys()-{'id','Key'}:
   tip=labels['WsVoidHelp'][locale]
   assert '\n' in tip and max(map(len,tip.splitlines()))<=40,(locale,tip)
   assert '200%' in tip and '10 yard' in tip.lower() and '20%' in tip
  assert s['*Id']=='727' and s['localdelay']=='75' and s['srvdofunc']=='18'
  assert row('skilldesc','skilldesc',s['skilldesc'])['IconCel']=='58'
  assert row('skilldesc','skilldesc',s['skilldesc'])['str name'] in labels
  assert row('missiles','*ID','1162')['Range']=='25'
  assert row('sounds','Sound',row('missiles','*ID','1163')['TravelSound'])['FileName']=='workshop/regent/warning.flac'
 print('PASS domain tables, assets and reward',d)
for p in sys.argv[1:]:verify(Path(p))
