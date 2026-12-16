"""Build the Swarm test overlay from a clean Workshop data directory. No save edits."""
from pathlib import Path
import sys, csv, json, struct
from swarm_art import assets
from primal_brood import BROOD, PET, TEXT
root,out=map(Path,sys.argv[1:3])
reference=Path(sys.argv[3]) if len(sys.argv)>3 else root
def read(path):
 raw=(root/path).read_bytes()
 if path.endswith('/states.txt') and reference!=root:
  src=(reference/path).read_bytes()
  if len(raw.splitlines())<391:
   assert src.splitlines()[:len(raw.splitlines())]==raw.splitlines()
   raw=b'\r\n'.join(src.splitlines()[:391])+b'\r\n'
 return raw
def save(path,data):
 p=out/path;p.parent.mkdir(parents=True,exist_ok=True);p.write_bytes(data)
def dump(path,d):save(path,json.dumps(d,ensure_ascii=False,separators=(',',':')).encode())
def load(path):return json.loads(read(path))
written=set()
def row(table,key,id,base,**fields):
 path=prefix+table+'.txt'
 data=(out/path).read_bytes() if path in written else read(path)
 written.add(path)
 lines=data.splitlines(keepends=True)
 cols=lines[0].decode('utf-8-sig').rstrip('\r\n').split('\t')
 assert not fields.keys()-set(cols), (table,fields.keys()-set(cols))
 i=cols.index(key)
 def lookup(name):return [n for n,l in enumerate(lines) if l.split(b'\t')[i:i+1]==[name.encode()]]
 if base:
  src,=lookup(base)
  values=lines[src].decode().rstrip('\r\n').split('\t')
  values+=['']*(len(cols)-len(values))
 else:values=['']*len(cols)
 values[i]=id
 for k,v in fields.items():values[cols.index(k)]=str(v)
 if '*eol' in cols:values[cols.index('*eol')]='0'
 old=lookup(id)
 line='\t'.join(values).encode()+b'\r\n'
 if old:
  n,=old;lines[n]=line;raw=b''.join(lines)
 else:raw=data.rstrip(b'\r\n')+b'\r\n'+line
 save(path,raw)
labels={
 'WsHive':'The Infested Expanse','WsNest':'Heart of the Swarm',
 'WsQueen':'Kerrigan, the Queen of Blades','WsGrowth':'Creep Tumor','WsBrood':'Brood Chamber',
 'WsHiveHeart':'Heart of the Swarm','WsAscend':'Primal Ascension',
 'WsAscShort':'Embrace the power of the Swarm.',
 'WsAscLong':'For 10 seconds, gain\n+50% attack, cast and movement speed\n25% physical damage reduction\nRecover 3% of maximum life per second.\nKills have a 20% chance to summon\n' + TEXT['enUS'][1],
 'Wkb':"Portal to Kerrigan's Hive",
 'WsHiveHelp':'\n'.join(reversed(['The earth beneath Harrogath breathes.','From every wound in the mountain,','the Queen of Blades calls her brood.','Silence her before the Swarm answers.','Transmute alone in Harrogath (Act V).','Cross the Expanse to the red portal.']))}
de={'WsAscend':'Urtümlicher Aufstieg','WsAscShort':'Entfesselt die Macht des Schwarms.',
 'WsAscLong':'10 Sekunden lang erhaltet Ihr\n+50% Angriffs-, Zauber- und Lauftempo\n25% physische Schadensreduktion\nHeilt jede Sekunde 3% des max. Lebens.\nKills rufen mit 20% Chance einen\n' + TEXT['deDE'][1],
 'WsGrowth':'Kriechertumor','WsBrood':'Brutkammer','WsHive':'Verseuchte Weiten','WsNest':'Herz des Schwarms','WsHiveHeart':'Herz des Schwarms',
 'WsQueen':'Kerrigan, Königin der Klingen','Wkb':'Portal zu Kerrigans Bau',
 'WsHiveHelp':'\n'.join(reversed(['Der Boden unter Harrogath atmet.','Aus den Wunden des Berges ruft','die Königin der Klingen ihre Brut.','Bringt sie zum Schweigen.','Allein in Harrogath (Akt V) umwandeln.','Durchquert die Weiten zum roten Portal.']))}
for language in [labels,de]:language['WsAscShort']=language['WsAscLong']
p='local/lng/strings/item-names.json';strings=load(p)
last=max(x['id'] for f in (root/p).parent.glob('*.json') for x in json.loads(f.read_bytes()) if 'id' in x)
for key,value in labels.items():
 item=next((x for x in strings if x['Key']==key),None)
 if not item:
  last+=1; item={'id':last,'Key':key};strings.append(item)
 for language in strings[0].keys()-{'id','Key'}:
  item[language]=de.get(key,value) if language=='deDE' else value
  assert max(map(len,item[language].splitlines()))<=40,(key,language)
dump(p,strings)
for prefix in ['global/excel/','global/excel/base/']:
 # One outdoor preset for approach and arena. Keep two reserved rows above it.
 row('levels','Id','172','171',Name='The Infested Expanse',Layer=70,OffsetX=2900,LevelName='WsHive',LevelWarp='WsHive',LevelEntry='WsHive')
 row('lvlprest','Def','1111','1110',Name='The Infested Expanse',LevelId=172,File1='Workshop/swarm.ds1')
 for i in [173,174]:
  row('levels','Id',str(i),'173',Name='Workshop Sanctum Reserve',Layer=i-102,OffsetX=3250+(i-173)*75,Portal=0)
  row('lvlprest','Def',str(939+i),'1112',LevelId=i)
 for i,label in enumerate(['WsNest','WsHive']):
  row('objects','*ID',str(592+i),'590',Name=label,**{'*Description':'Hive proximity gate'})
 row('misc','code','Wkb','Wpb',name=labels['Wkb'],cost=1000000,normcode='Wkb',ubercode='Wkb',ultracode='Wkb',namestr='Wkb',NightmareUpgrade='Wkb',HellUpgrade='Wkb',spelldescstr='WsHiveHelp')
 row('cubemain','description','Workshop Hive Portal','Workshop Siege Portal',**{'input 1':'Wkb','output':'Red Portal,lvl=172,qty=1'})
 for i,(name,base,label) in enumerate([('ws_blades','ws_regent','WsQueen'),('ws_growth','ws_obelisk','WsGrowth'),('ws_brood','ws_obelisk','WsBrood'),('ws_cocoon','ws_obelisk','WsQueen')]):
  cols=read(prefix+'monstats.txt').decode('utf-8-sig').splitlines()[0].split('\t')
  extras={c:'Ws Hive Reward' if not i else '' for c in cols if c.startswith('TreasureClass')}
  if name=='ws_brood':extras['MonSound']='ws_sc2_nyduscanal'
  row('monstats','Id',name,base,BaseId=name,MonStatsEx=name,NameStr=label,**{'*hcIdx':1855+i},**extras)
  row('monstats2','Id',name,base)
 row('treasureclassex','Treasure Class','Ws Hive Reward','Ws Regent Reward',Item1='WsHiveHeart')
 fields={'*ID':1582,'invfile':'ws_hive_heart'}
 for i,(prop,a,b) in enumerate([('allskills',1,2),('hp%',10,20),('mana%',5,10),('ws-pet-damage',10,20),('ws-pet-life',15,30),('lifesteal',10,20),('red-dmg%',3,5),('oskill',1,1)],1):
  fields.update({'prop'+str(i):prop,'min'+str(i):a,'max'+str(i):b,'par'+str(i):'Primal Ascension' if i==8 else ''})
 row('uniqueitems','index','WsHiveHeart','WsVoidJewel',**fields)
 row('skilldesc','skilldesc','ws_ascension',None,IconCel=54,**{'str name':'WsAscend','str short':'WsAscShort','str long':'WsAscLong','str alt':'WsAscend'})
 row('skills','skill','Primal Ascension','Void Step',skilldesc='ws_ascension',**{'*Id':728},localdelay=750,ItemTgtDo='',ItemTarget='',warp='',stsound='',castoverlay='',ItemCastSound='',ItemCastOverlay='',SrcDam='',EType='',aurastate='ws_ascension',auralencalc=250)
 row('skilldesc','skilldesc','ws_primal_brood','ws_sc2_zerglings',SkillPage=0,SkillRow=0,SkillColumn=0,ListRow=0)
 # Clean builds add the private class with primal_brood.py after the Council.
 summon=BROOD if b'\n'+BROOD.encode()+b'\t' in read(prefix+'monstats.txt') else PET
 row('skills','skill','Workshop Primal Brood','Summon Zerglings',summon=summon,skilldesc='ws_primal_brood',**{'*Id':729},rightskill='',leftskill='',localdelay='',mana=0,minmana=0,startmana=0,ItemEffect='')
 for i,name in enumerate(['ws_ascension','ws_creep']):
  row('states','state',name,None,**{'*ID':390+i},notondead=1,skill='Primal Ascension' if not i else '')
 row('states','state','ws_cocoon','sc2_ground_HostBurrow',**{'*ID':392},gfxclass=1858)
p='global/excel/d2rloader/buffhud/buff-hud.txt'
save(p,read(p).rstrip(b'\r\n')+b'\r\nws_ascension\t390\ttimer\t0\t0\t728\t0\t1\r\n' if b'ws_ascension\t' not in read(p) else read(p))
p='hd/character/monsters.json';m=load(p)
m.setdefault('kerrigan_test','kerrigan_test')
m.update(ws_blades='ws_blades',ws_growth='ws_growth',ws_brood=m['ws_sc2_nyduscanal'],ws_cocoon='ws_cocoon');dump(p,m)
for t,key,info in [('items','Wkb',{'asset':'uniquecharm/ws_hive_orb'}),('uniques','ws_hive_heart',{k:'uniquecharm/ws_hive_heart' for k in ('normal','uber','ultra')})]:
 p='hd/items/'+t+'.json';d=load(p);dump(p,[x for x in d if key not in x]+[{key:info}])
for k in ['ws_hive_heart','ws_hive_orb']:
 p='hd/items/misc/uniquecharm/';save(p+k+'.json',read(p+'ws_void_jewel.json'))
assets(root,out,reference)
