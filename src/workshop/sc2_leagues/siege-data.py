"""Generate the two siege presets and append private test records without renumbering existing IDs."""
from pathlib import Path
import struct,json,csv,sys
# D2 renders spelldescstr from the last line to the first.
ORB_NAME='Portal to Zeratuls Domain'
ORB_LINES=(
 'When Aiur fell, Zeratul led his Protoss',
 'army deep beneath Sanctuary.',
 'They came seeking a new home.',
 'Now they mean to take ours.',
 'Their machines have breached every wall.',
 'Only you, Nephalem, can stop them.',
 'Transmute alone in Harrogath (Act V).',
 'Seek the red portal at the far end.',
)
ORB_LABELS={'Wpb':ORB_NAME,'WsSiegeHelp':'\n'.join(reversed(ORB_LINES))}
def generate(root,out):
 def save(path,data):
  p=out/path;p.parent.mkdir(parents=True,exist_ok=True);p.write_bytes(data)
 def get(path):return json.loads((root/path).read_bytes().decode('utf-8-sig'))
 def put(path,obj,indent=2):
  save(path,json.dumps(obj,ensure_ascii=False,indent=indent,separators=None if indent else (',',':')).encode())
 levels=[(171,'Protoss Stronghold','siege-base',304,60),(172,'Zeratuls Domain','siege-sanctum',32,32)]
 labels={'WsDomainExit':'Protoss Stronghold',**ORB_LABELS,'WsPhoton':'Photon Cannon'}
 if '--orb-only' in sys.argv:
  p='local/lng/strings/item-names.json';rows=get(p)
  for key,value in ORB_LABELS.items():
   row,=[r for r in rows if r['Key']==key]
   for lang in row.keys()-{'id','Key'}:row[lang]=value
  put(p,rows)
  return
 for i,title,name,w,h in levels:
  labels['WsSiege'+str(i)]=title
  source=(root/'global/tiles/workshop/astral-arena.ds1').read_bytes()
  assert struct.unpack_from('<8I',source)==(18,32,32,2,0,0,1,1)
  a,b,f=[struct.unpack_from('<1089I',source,32+j*4356) for j in range(3)]
  walls=dict(zip(b,a));layers=[[],[],[],[]]
  def edge(x):
   if i==172:return 0
   if 270<=x<=292:return 19
   if x>268:return 1000
   x-=36
   if x<112:return 1000
   if 148<=x<=163:return 20
   return max(0,(x-163)//10*4)
  for y in range(h+1):
   for x in range(w+1):
    m=min(y,h-y);e=edge(x)
    # Close both ends of a step with a corner, including the concave end.
    adjacent=max(edge(x-1),edge(x+1))
    vert=m>=e and (x in (0,w) or (adjacent>e and m<=adjacent))
    hor=m==e or (vert and m==adjacent)
    o=(1 if hor else 0)+(2 if vert else 0)
    for layer,val in zip(layers,[walls[o] if o else 0,o,f[500] if m>=e else 0,0]):layer.append(val)
  save('global/tiles/workshop/'+name+'.ds1',struct.pack('<8I',18,w,h,2,0,0,1,1)+b''.join(struct.pack('<%dI'%len(v),*v) for v in layers)+bytes(8))
  if __import__("os").environ.get("ONLY_DOMAIN_MAP"):
   return
  scene=get('hd/env/preset/workshop/astral-frozen.json')
  scale=next(c for c in scene['terrain']['components'] if c['type']=='TransformDefinitionComponent')['scale']
  scale.update(x=(w+1)/34,z=(h+1)/13)
  from siege_floor import decorate
  decorate(scene,root,out,w,h,edge)
  put('hd/env/preset/workshop/'+name+'.json',scene,None)
 for prefix in ['global/excel/','global/excel/base/']:
  def append(file,key,entries):
   path=prefix+file+'.txt';raw=(root/path).read_bytes()
   reader=csv.DictReader(raw.decode('utf-8-sig').splitlines(),delimiter='\t')
   by={r[key]:r for r in reader};cols=reader.fieldnames
   for source,values in entries:
    r=by[source].copy();assert not values.keys()-set(cols),values.keys()-set(cols)
    r.update(values)
    if r[key] in by:
     lines=raw.splitlines(keepends=True)
     index=cols.index(key)
     found=[j for j,line in enumerate(lines) if line.split(b'\t')[index:index+1]==[r[key].encode()]]
     assert len(found)==1
     j=found[0];lines[j]='\t'.join(r[k] or '' for k in cols).encode()+b'\r\n'
     raw=b''.join(lines)
     continue
    line='\t'.join(r[k] or '' for k in cols)
    nl=b'\r\n' if b'\r\n' in raw else b'\n'
    raw=raw.rstrip(b'\r\n')+nl+line.encode()+nl
   save(path,raw)
  ls=[];ps=[]
  for i,title,name,w,h in levels:
   label='WsSiege'+str(i)
   r=dict(Name=title,Id=str(i),Layer=str(i-102),OffsetX=str(2564 if i==171 else 2900),LevelName=label,LevelWarp=label,LevelEntry=label)
   r.update(Intensity='0',Red='0',Green='0',Blue='0',**{'*IsInside':'0','LOSDraw':'0','BlankScreen':'0'})
   for suffix in ('','(N)','(H)'):
    r.update({'SizeX'+suffix:str(w),'SizeY'+suffix:str(h),'MonLvlEx'+suffix:'120','MonLvl'+suffix:'120'})
   ls.append(('166',r))
   ps.append(('1105',dict(Name=title,Def=str(1110+i-171),LevelId=str(i),SizeX=str(w),SizeY=str(h),File1='Workshop/'+name+'.ds1')))
  # Keep the destination inside both native tables, away from their upper bound.
  # Reserve a separate, unlinked room and never overwrite unrelated records.
  for file,key,num in [('levels','Id','173'),('lvlprest','Def','1112')]:
   for existing in csv.DictReader((root/(prefix+file+'.txt')).read_text(encoding='utf-8-sig').splitlines(),delimiter='\t'):
    if existing[key]==num:assert existing['Name']=='Workshop Sanctum Reserve'
  ls.append(('166',dict(ls[-1][1],Name='Workshop Sanctum Reserve',Id='173',Layer='71',OffsetX='3100',Portal='0')))
  ps.append(('1105',dict(ps[-1][1],Name='Workshop Sanctum Reserve',Def='1112',LevelId='173')))
  if any(row['Id']=='172' and row['LevelName']=='WsHive' for row in csv.DictReader((root/(prefix+'levels.txt')).read_text(encoding='utf-8-sig').splitlines(),delimiter='\t')):
   ls=ls[:1];ps=ps[:1]
  append('levels','Id',ls);append('lvlprest','Def',ps)
  # Decorative PP gates. No native level lookup or portal interaction.
  gates=[]
  for num,label in [('590','WsSiege172'),('591','WsDomainExit')]:
   for old in csv.DictReader((root/(prefix+'objects.txt')).read_text(encoding='utf-8-sig').splitlines(),delimiter='\t'):
    if old['*ID']==num:assert old['Name']==label
   gates.append(('60',{'*ID':num,'Name':label,'*Description':'Workshop proximity gate','SubClass':'0',
    'OperateFn':'0','InitFn':'0','Restore':'0','CollisionSubst':'0','Selectable2':'0',
    'HasCollision0':'0','HasCollision1':'0','HasCollision2':'0'}))
  append('objects','*ID',gates)
  append('monstats','Id',[('ws_sc2_pylon',dict(Id='ws_photon',NameStr='WsPhoton',BaseId='ws_photon',MonStatsEx='ws_photon',DamageRegen='0',AI='Idle',Velocity='0',Run='0',**{'*hcIdx':'1851'}))])
  append('monstats2','Id',[('ws_sc2_pylon',dict(Id='ws_photon',noGfxHitTest='1',htTop='-85',htLeft='-60',htWidth='120',htHeight='100',isAtt='1',isSel='1',noSel='0',revive='0'))])
  append('misc','code',[('Wa1',dict(name=ORB_NAME,code='Wpb',normcode='Wpb',ubercode='Wpb',ultracode='Wpb',namestr='Wpb',NightmareUpgrade='Wpb',HellUpgrade='Wpb',cost='1000000',spawnable='1',AkaraMin='1',AkaraMax='1',PermStoreItem='1',invfile='invsple',flippyfile='flpsple',spelldescstr='WsSiegeHelp'))])
  append('cubemain','description',[('Workshop - Open Arena 1',{'description':'Workshop Siege Portal','min diff':'0','input 1':'Wpb','output':'Red Portal,lvl=171,qty=1'})])
 p='hd/character/monsters.json';models=get(p);models['ws_photon']='ws_photon';put(p,models,None)
 p='hd/items/items.json';items=get(p)
 if not any('Wpb' in r for r in items):items.append({'Wpb':next(r['Lq1'] for r in items if 'Lq1' in r)})
 put(p,items)
 p='local/lng/strings/item-names.json';rows=get(p)
 last=max(r['id'] for f in (root/p).parent.glob('*.json') for r in get(f.relative_to(root)) if 'id' in r)
 for key,value in labels.items():
  old=next((r for r in rows if r['Key']==key),None)
  if old:
   for lang in old.keys()-{'id','Key'}:old[lang]=value
   continue
  last+=1;rows.append({'id':last,'Key':key,**{k:value for k in rows[0] if k not in ('id','Key')}})
 put(p,rows)
if __name__=='__main__':generate(Path(sys.argv[1]),Path(sys.argv[2]))
