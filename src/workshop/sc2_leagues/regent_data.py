from pathlib import Path
import sys,json,csv,numpy as np,soundfile as sf
root,out=map(Path,sys.argv[1:3])
def put(name,b):
 p=out/name;p.parent.mkdir(parents=True,exist_ok=True);p.write_bytes(b)
def dump(name,d):put(name,json.dumps(d,ensure_ascii=False,indent=2).encode())
def get(name):return json.loads((root/name).read_bytes())
a=out/'local/sfx/workshop/regent/warning.flac';a.parent.mkdir(parents=True,exist_ok=True)
a.write_bytes((Path(__file__).parent/'warning.flac').read_bytes())
assert sf.info(a).samplerate==44100
strings={'WsRegent':'Zeratul','WsObelisk':'Void Crystal','WsMirror':'Void Echo','WsVoidJewel':'Crystal of the Void','WsVoidStep':'Void Step','WsVoidHelp':'Teleport and strike nearby enemies.\n200% weapon damage within 10 yards\nof your landing point.\nRecover 20% of maximum life and mana.\nCooldown 3 seconds.'}
p='local/lng/strings/item-names.json';rows=get(p)
last=max(r['id'] for q in (root/p).parent.glob('*.json') for r in get(q.relative_to(root)) if 'id' in r)
for key,value in strings.items():
 if key in ('WsRegent','WsVoidHelp'):
  for r in rows:
   if r['Key']==key:
    for locale in r.keys()-{'id','Key'}:r[locale]=value
 if not any(r['Key']==key for r in rows):
  last+=1;rows.append({'id':last,'Key':key,**{k:value for k in rows[0] if k not in ('id','Key')}})
next(r for r in rows if r['Key']=='WsVoidHelp')['deDE']='Teleportiert Euch und trefft Gegner\nim Umkreis von 10 Yards am Zielort.\n200% Waffenschaden\nStellt 20% des maximalen Lebens\nund Manas wieder her.\nAbklingzeit 3 Sekunden.'
dump(p,rows)
p='hd/character/monsters.json';reg=get(p)
for k,v in [('ws_regent','ws_sc2_darktemplar'),('ws_obelisk','ws_sc2_pylon'),('ws_mirror','ws_sc2_darktemplar')]:reg[k]=reg[v]
reg['ws_regent']='zeratul_test'
reg['ws_mirror']='zeratul_test'
dump(p,reg)
# HD resolution uses the missile name, not the legacy CelFile.
path='hd/missiles/missiles.json'
mapping=get(path)
canonical=Path(sys.argv[3]) if len(sys.argv)>3 else root
reference=json.loads((canonical/path).read_bytes())
for k,v in reference.items():
 if k.startswith('workshop_wc3_'):mapping.setdefault(k,v)
file='hd/missiles/workshop_wc3_locust.json'
if not (root/file).exists():put(file,(canonical/file).read_bytes())
mapping['ws_regent_impact']=mapping['meteorexplode']
mapping['ws_regent_mark']=mapping['meteorcenter']
for radius in range(1,10):
 key='ws_regent_seal_'+str(radius)
 mapping[key]=key
 prefab=get('hd/missiles/seal_rancor.json')
 prefab['name']=key
 for entity in prefab['entities']:
  for component in entity['components']:
   if component['type']=='VfxDefinitionComponent':component['hardKillOnDestroy']=True
   if component['type']=='TransformDefinitionComponent':
    component.update(scale={'x':radius/4,'y':1,'z':radius/4},position={'x':0,'y':0.04,'z':0},inheritOnlyPosition=True)
 dump('hd/missiles/'+key+'.json',prefab)
dump(path,mapping)
for pre in ['global/excel/','global/excel/base/']:
 file=pre+'missiles.txt'
 raw=(root/file).read_bytes().splitlines(keepends=True)
 ref=(canonical/file).read_bytes().splitlines(keepends=True)
 assert raw[0].strip()==ref[0].strip()
 idx=raw[0].strip().split(b'\t').index(b'*ID')
 def number(line):return int(line.split(b'\t')[idx])
 if number(raw[1154])==1162:
  gap=ref[1154:1163]
  assert all(r.startswith(b'workshop_wc3_') for r in gap)
  raw[1154:1154]=gap
 assert all(number(row)==i for i,row in enumerate(raw[1:]))
 put(file,b''.join(raw))
 def add(table,key,name,source=None,fields=None):
  file=pre+table+'.txt'
  b=((out/file) if (out/file).exists() else root/file).read_bytes()
  rd=csv.DictReader(b.decode('utf-8-sig').splitlines(),delimiter='\t')
  by={r[key]:r for r in rd};cols=rd.fieldnames
  r=by[source].copy() if source else dict.fromkeys(cols,'')
  if '*eol' in r:r['*eol']='0'
  r.update(fields or {});r[key]=name
  assert set(r)==set(cols),(table,set(r)-set(cols))
  for col in ['*ID','*Id','*hcIdx','*Index']:
   if col in r and r[col] and table!='monstats2':
    assert all(x[key]==name or x[col]!=r[col] for x in by.values()),(table,col,r[col])
  line='\t'.join(r[k] or '' for k in cols).encode()+b'\r\n'
  if name in by:
   lines=b.splitlines(keepends=True);j=cols.index(key)
   i,=[i for i,l in enumerate(lines) if l.split(b'\t')[j:j+1]==[name.encode()]]
   lines[i]=line;data=b''.join(lines)
  else:data=b.rstrip(b'\r\n')+b'\r\n'+line
  put(file,data)
 add('sounds','Sound','ws_regent_warn','ws_sc2_protoss_spawn',{'*Index':'12034','FileName':'workshop/regent/warning.flac','Is2D':'1','Tracking':'0','Volume Min':'150','Volume Max':'150'})
 for i in range(2):
  add('missiles','Missile',['ws_regent_mark','ws_regent_audio'][i],fields={'*ID':str(1162+i),'pSrvDoFunc':'1','pCltDoFunc':'1','Vel':'0','MaxVel':'0','Range':'25','ClientSend':'1','CollideType':'0','SrcDamage':'0','CelFile':'null' if i else 'MeteorTargetIndicator','AnimLen':'1' if i else '17','AnimSpeed':'16','animrate':'1024','LoopAnim':'1','Light':'0' if i else '5','Red':'255','Green':'8','Blue':'8','NumDirections':'1','TravelSound':'ws_regent_warn' if i else ''})
 for radius in range(10):
  if radius==0:
   add('missiles','Missile','ws_regent_impact','workshop_sanctified_ground',{'*ID':'1164','Range':'12','Light':'5','Red':'255','Green':'20','Blue':'5','SrcDamage':'0'})
   continue
  add('missiles','Missile','ws_regent_seal_'+str(radius),'workshop_sanctified_ground',{'*ID':str(1164+radius),'Range':'25','Red':'255','Green':'8','Blue':'8','Light':'5','SrcDamage':'0'})
 add('skilldesc','skilldesc','ws_void_step',fields={'IconCel':'58','str name':'WsVoidStep','str short':'WsVoidHelp','str long':'WsVoidHelp','str alt':'WsVoidStep','descdam':'7','ddam calc1':'100','ddam calc2':'0'})
 add('skills','skill','Void Step','Teleport',{'*Id':'727','charclass':'','skilldesc':'ws_void_step','srvdofunc':'18','ItemEffect':'18','SrcDam':'128','localdelay':'75','reqskill1':'','maxlvl':'1','reqlevel':'1','mana':'0','lvlmana':'0','minmana':'0','startmana':'0'})
 props={'*ID':'1581','lvl':'1','lvl req':'90','rarity':'1','code':'cm2','nolimit':'1','invfile':'ws_void_jewel','flippyfile':''}
 for i,(name,lo,hi) in enumerate([('allskills',1,2),('all-stats',20,50),('swing2',10,20),('cast2',10,20),('move2',15,25),('res-mag',5,10),('red-dmg%',3,5),('oskill',1,1)],1):
  props.update({'prop'+str(i):name,'min'+str(i):str(lo),'max'+str(i):str(hi),'par'+str(i):'Void Step' if i==8 else ''})
 add('uniqueitems','index','WsVoidJewel','Hellfire Torch',props)
 add('treasureclassex','Treasure Class','Ws Regent Reward',fields={'Picks':'-6','NoDrop':'0','Rare':'800','Item1':'WsVoidJewel','Prob1':'1','Item2':'Ws Goblin Crafting Materials','Prob2':'2','Item3':'Runes 17','Prob3':'1','Item4':'Act 5 (H) Equip C','Prob4':'2'})
 add('missiles','Missile','ws_regent_frost','workshop_modifier_hit',{'*ID':'1174','EType':'cold','EMin':'600','EMax':'600','ELen':'50'})
 add('missiles','Missile','ws_void_step_hit','workshop_big_shot_hit',{'*ID':'1175','Skill':'Void Step','SrcDamage':'128'})
 for i,(name,label,src) in enumerate([('ws_regent','WsRegent','ws_sc2_darktemplar'),('ws_obelisk','WsObelisk','ws_sc2_pylon'),('ws_mirror','WsMirror','ws_sc2_darktemplar')]):
  add('monstats2','Id',name,'workshop_sc_darktemplar' if i!=1 else src,{'mKB':'0','mGH':'0','isAtt':'1','isSel':'1','noSel':'0','noMap':'1','revive':'0','noGfxHitTest':'1','htTop':'-85','htLeft':'-48','htWidth':'96','htHeight':'100'})
  fields={'*hcIdx':str(1852+i),'BaseId':name,'MonStatsEx':name,'NameStr':label,'Level':'120','Level(N)':'120','Level(H)':'120','AI':'Idle','DescStr':'','hUndead':'0','lUndead':'0','NextInClass':'','boss':'1' if not i else '0','switchai':'0','DamageRegen':'0','isSpawn':'0','Velocity':'0','Run':'0','killable':'1','enabled':'1'}
  for k in (root/(pre+'monstats.txt')).read_text(encoding='utf-8-sig').splitlines()[0].split('\t'):
   if k.startswith('TreasureClass'):fields[k]='' if i else 'Ws Regent Reward'
   if k.startswith(('Skill','Sk1','Sk2','Sk3','Sk4','El1','MissA')):fields[k]=''
   if k.startswith(('ResDm','ResFi','ResCo','ResLi','ResMa','ResPo','coldeffect','Exp')):fields[k]='0'
  if not i:fields.update(AI='ThornHulk',Velocity='12',Run='12')
  add('monstats','Id',name,src,fields)
import struct,subprocess,tempfile
def rgba(icon,w,h):
 here=Path(__file__).resolve().parent
 with tempfile.TemporaryDirectory() as temp:
  dest=Path(temp)/'pixels'
  subprocess.run(['pwsh','-NoProfile','-File',str(here/'encode_void.ps1'),str(here/'item-art'/(icon+'.png')),str(dest),str(w),str(h)],check=True)
  pixels=np.frombuffer(dest.read_bytes(),dtype=np.uint8).reshape(h,w,4)
  return pixels[:,:,[2,1,0,3]].copy()
for ext in ('.sprite','.lowend.sprite'):
 inv='hd/global/ui/items/misc/uniquecharm/'
 header=bytearray((root/(inv+'workshop_astral_sigil'+ext)).read_bytes()[:40])
 w,h=struct.unpack_from('<II',header,8)
 assert w==h and not struct.unpack_from('<I',header,32)[0]
 struct.pack_into('<I',header,12,h*2)
 put(inv+'ws_void_jewel'+ext,header+rgba('void-jewel',w,h*2).tobytes())
 # Frames 54..59 are unused padding before the summon pair.
 path='hd/global/ui/spells/submenu/skillicon'+ext
 raw=(root/path).read_bytes()
 ver,fw,w,h,_,count=struct.unpack_from('<HH4I',raw,4)
 assert ver==31 and count==62 and w==fw*count
 sheet=np.frombuffer(raw[40:],dtype=np.uint8).reshape(h,count,fw,4).copy()
 normal=rgba('void-step',fw,h)
 pressed=normal.copy()
 pressed[:,:,:3]=(normal[:,:,:3]*.55).astype(np.uint8)
 for i,pixels in enumerate((normal,pressed),58):
  assert not sheet[:,i].any() or np.array_equal(sheet[:,i],pixels)
  sheet[:,i]=pixels
 put(path,raw[:40]+sheet.tobytes())
inv='hd/items/misc/uniquecharm/'
put(inv+'ws_void_jewel.json',(root/(inv+'workshop_astral_sigil.json')).read_bytes())
path='hd/items/uniques.json'
rows=[r for r in get(path) if 'ws_void_jewel' not in r]
rows.append({'ws_void_jewel':dict.fromkeys(('normal','uber','ultra'),'uniquecharm/ws_void_jewel')})
dump(path,rows)
print('Verified',out,len(list(out.rglob('*.txt'))),'tables, labels and audio')
