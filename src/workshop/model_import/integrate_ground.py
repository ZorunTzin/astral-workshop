"""Stage/import the regular SC2 ground roster and private burrow/summon records."""
from pathlib import Path
import sys,json,csv,io,shutil,datetime
REPO=Path(__file__).resolve().parents[3];R=REPO/'build/sc2_ground';CONFIG=json.loads((Path(__file__).parent/'ground-config.json').read_text());UNITS=list(CONFIG)
sys.path.insert(0,str(REPO/'build/ultralisk/tools/d2rAI-toolkit'));from hdkit.formats import model_lod_desc as lod
INSTALLED=Path(r'B:\D2R\Diablo II Resurrected\Mods\ReimaginedWorkshop\ReimaginedWorkshop.mpq')
def rows(p):return list(csv.DictReader(p.open(encoding='utf-8-sig'),delimiter='\t'))
def encoded(rs):
 b=io.StringIO(newline='');w=csv.DictWriter(b,list(rs[0]),delimiter='\t',lineterminator='\r\n');w.writeheader();w.writerows(rs);return b.getvalue().encode()
def global_string_id():
 ids=[]
 for p in (REPO/'data/local/lng/strings').glob('*.json'):
  a=json.loads(p.read_text(encoding='utf-8-sig'))
  if isinstance(a,list):ids.extend(int(x['id']) for x in a if isinstance(x,dict) and 'id' in x)
 return max(ids)+1
bindings_path=REPO/'src/workshop/sc2_ground/data.json'
if bindings_path.exists():B=json.loads(bindings_path.read_text())
else:
 start=max(int(x['*hcIdx']) for x in rows(REPO/'data/global/excel/monstats.txt') if x['*hcIdx'].isdigit())+1
 state=max(int(x['*ID']) for x in rows(REPO/'data/global/excel/states.txt') if x['*ID'].isdigit())+1
 B={'classes':{u:start+i for i,u in enumerate(UNITS+['swarmhost_burrowed','lurker_burrowed'])},'states':{s:state+i for i,s in enumerate(['Slow','Root','Charge','Cloak','HostBurrow','LurkerBurrow'])},'strings':{u:global_string_id()+i for i,u in enumerate(UNITS)}}
 bindings_path.write_text(json.dumps(B,indent=2))
stamp=datetime.datetime.now().strftime('%Y%m%d-%H%M%S');backup=REPO/'archive/local/backups/sc2-ground'/stamp
roots=[('installed',INSTALLED)] if '--install' in sys.argv else [('repo',REPO),('build',REPO/'build/workshop-clusters')]
assets=set()
for label,root in roots:
 changes={}
 def read(rel):return (root/rel if (root/rel).exists() else REPO/rel).read_bytes()
 def load(rel):return json.loads(read(rel).decode('utf-8-sig'))
 def dump(rel,obj):
  options={'separators':(',',':')} if rel.endswith('model_lod_desc.json') else {'indent':4 if rel.endswith('texture_desc_cache.json') else 2,'ensure_ascii':False}
  changes[rel]=json.dumps(obj,**options).encode('utf-8')
 cache=load('data/hd/texture_desc_cache.json');models=read('data/hd/model_lod_desc.bin');index=load('data/hd/model_lod_desc.json');mapping=load('data/hd/character/monsters.json')
 for u in UNITS:
  source=R/u/'overlay'
  for p in (source/'data/hd/character/enemy').rglob('*'):
   if p.is_file():changes[p.relative_to(source).as_posix()]=p.read_bytes()
  aliases=[u]+([u+'_burrowed'] if u in ['swarmhost','lurker'] else [])
  for name in aliases:
   model=f'data/hd/character/enemy/{name}_test/torso.model';models=lod.add_own(models,{model:lod.records((source/'data/hd/model_lod_desc.bin').read_bytes(),model)});index[model]={'lods':2};mapping[name+'_test']=name+'_test'
  new=[x for x in json.loads((source/'data/hd/texture_desc_cache.json').read_text()) if any('/'+a+'_test/' in x['filename'] for a in aliases)];keys={x['filename'] for x in new};cache=[x for x in cache if x['filename'] not in keys]+new
 changes['data/hd/model_lod_desc.bin']=models;dump('data/hd/model_lod_desc.json',index);dump('data/hd/texture_desc_cache.json',cache);dump('data/hd/character/monsters.json',mapping)
 strings=load('data/local/lng/strings/monsters.json')
 for u in UNITS:
  key='SC2Ground_'+u
  if not any(e['Key']==key for e in strings):strings.append({'id':B['strings'][u],'Key':key,**{l:{'hightemplar':'High Templar','darktemplar':'Dark Templar','swarmhost':'Swarm Host'}.get(u,u.capitalize()) for l in ['enUS','deDE','esES','frFR','itIT','koKR','plPL','esMX','jaJP','ptBR','ruRU','zhTW','zhCN']}})
 dump('data/local/lng/strings/monsters.json',strings)
 for prefix in ['', 'base/']:
  rel='data/global/excel/'+prefix+'monstats.txt';rs=list(csv.DictReader(io.StringIO(read(rel).decode('utf-8-sig')),delimiter='\t'));by={x['Id']:x for x in rs}
  for name,cid in B['classes'].items():
   species=name.replace('_burrowed','');mid=name+'_test'
   if mid in by:assert int(by[mid]['*hcIdx'])==cid;continue
   donor='thornhulk1' if species in ['zealot','darktemplar'] else 'zombie1' if species in ['lurker','swarmhost'] else 'quillrat1';row=by[donor].copy()
   row.update(Id=mid,**{'*hcIdx':str(cid)},NextInClass='',NameStr='SC2Ground_'+species,MinGrp='1',MaxGrp='2',Level='1',Velocity='4',Run='4',MonProp='')
   if species in ['queen','ravager','locust']:row['MissA2']='goospit1'
   if species in ['infestor','hightemplar','disruptor','lurker','swarmhost']:row['MissA2']=''
   if species in ['lurker','swarmhost']:
    for k in row:
     if k.startswith(('A1MinD','A1MaxD','A2MinD','A2MaxD')):row[k]='0'
   if CONFIG[species]['race']=='protoss':row['El1Type']='mag'
   if species=='locust' or name.endswith('_burrowed'):
    row.update(Rarity='0',neverCount='1',isSpawn='0',MaxGrp='1')
    for k in row:
     if k.startswith(('TreasureClass','Exp')):row[k]=''
   rs.append(row);by[mid]=row
  changes[rel]=encoded(rs)
  rel='data/global/excel/'+prefix+'states.txt';rs=list(csv.DictReader(io.StringIO(read(rel).decode('utf-8-sig')),delimiter='\t'));have={x['state'] for x in rs}
  for name,sid in B['states'].items():
   if 'sc2_ground_'+name in have:continue
   row={k:'' for k in rs[0]};row.update(state='sc2_ground_'+name,**{'*ID':str(sid),'*eol':'0'})
   if name in ['HostBurrow','LurkerBurrow']:
    cls='swarmhost_burrowed' if name=='HostBurrow' else 'lurker_burrowed';row.update(transform='1',disguise='1',gfxtype='1',gfxclass=str(B['classes'][cls]))
   if name=='Cloak':row.update(hide='1')
   rs.append(row)
  changes[rel]=encoded(rs)
  rel='data/global/excel/'+prefix+'levels.txt';rs=list(csv.DictReader(io.StringIO(read(rel).decode('utf-8-sig')),delimiter='\t'))
  pools={'2':['ultralisk_test','zergling_test','baneling_test','hydralisk_test','roach_test']+[u+'_test' for u in ['queen','ravager','lurker','infestor','swarmhost']],'3':[u+'_test' for u in UNITS if CONFIG[u]['race']=='protoss']}
  for row in rs:
   if row['Id'] not in pools:continue
   pool=pools[row['Id']];row['NumMon']=str(len(pool))
   for pre in ['mon','nmon','umon']:
    for k in row:
     if k.startswith(pre) and k[len(pre):].isdigit():row[k]=''
    for i,u in enumerate(pool,1):row[pre+str(i)]=u
  changes[rel]=encoded(rs)
 for rel,data in changes.items():
  p=root/rel
  if p.exists() and p.read_bytes()==data:continue
  if p.exists():b=backup/label/rel;b.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(p,b)
  p.parent.mkdir(parents=True,exist_ok=True);p.write_bytes(data)
 assets.update(changes);print('Updated',label,len(changes),'files')
(Path(__file__).parent/'ground-assets.json').write_text(json.dumps(sorted(assets),indent=2))
text='inline constexpr int Classes[]={'+','.join(str(B['classes'][u]) for u in UNITS)+'};\n'
text+=''.join('inline constexpr int '+s+'State='+str(i)+';\n' for s,i in B['states'].items())
(REPO/'src/workshop/sc2_ground/bindings.h').write_text(text)
print('Backup',backup)
