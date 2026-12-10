"""Install the isolated WC3/SC2 hero visual test into an existing local mod.
Blood Moor and Cold Plains hold separate factions; summons stay out of natural pools. All overwritten files are backed up.
"""
from pathlib import Path
import argparse,csv,io,json,shutil,datetime,sys,hashlib
REPO=Path(__file__).resolve().parents[4]
CONFIG=Path(__file__).with_name('test-config.json')
UNITS=list(json.loads(CONFIG.read_text()))
from prototype_data import NAMES,UNDEAD,LEGION,tune
sys.path.insert(0,str(REPO/'build/ultralisk/tools/d2rAI-toolkit'))
from hdkit.formats import model_lod_desc as lod

def rows(data):return list(csv.DictReader(io.StringIO(data.decode('utf-8-sig')),delimiter='\t'))
def encoded(rs):
 b=io.StringIO(newline='');w=csv.DictWriter(b,list(rs[0]),delimiter='\t',lineterminator='\r\n');w.writeheader();w.writerows(rs);return b.getvalue().encode()
def main():
 ap=argparse.ArgumentParser();ap.add_argument('--root',type=Path,required=True);ap.add_argument('--install',action='store_true');args=ap.parse_args();root=args.root.resolve()
 assert (root/'data/global/excel/monstats.txt').is_file(),root
 changes={}
 def read(rel):return (root/rel).read_bytes()
 def load(rel):return json.loads(read(rel).decode('utf-8-sig'))
 def dump(rel,obj):changes[rel]=json.dumps(obj,ensure_ascii=False,separators=(',',':')).encode()
 cache=load('data/hd/texture_desc_cache.json');models=read('data/hd/model_lod_desc.bin');index=load('data/hd/model_lod_desc.json');mapping=load('data/hd/character/monsters.json')
 for u in UNITS:
  source=REPO/'build/sc2_ground'/u/'overlay'
  for p in (source/'data/hd/character/enemy').rglob('*'):
   if p.is_file():changes[p.relative_to(source).as_posix()]=p.read_bytes()
  model=f'data/hd/character/enemy/{u}_test/torso.model'
  record=lod.records((source/'data/hd/model_lod_desc.bin').read_bytes(),model)
  try:existing=lod.records(models,model)
  except (KeyError,ValueError,AssertionError):existing=None
  if existing!=record:models=lod.add_own(models,{model:record})
  index[model]={'lods':2};mapping[u+'_test']=u+'_test'
  new=[x for x in json.loads((source/'data/hd/texture_desc_cache.json').read_text()) if f'/{u}_test/' in x['filename']];keys={x['filename'] for x in new};cache=[x for x in cache if x['filename'] not in keys]+new
 changes['data/hd/model_lod_desc.bin']=models;dump('data/hd/model_lod_desc.json',index);dump('data/hd/texture_desc_cache.json',cache);dump('data/hd/character/monsters.json',mapping)
 ids=[]
 for p in (root/'data/local/lng/strings').glob('*.json'):
  a=json.loads(p.read_text(encoding='utf-8-sig'))
  if isinstance(a,list):ids.extend(int(x['id']) for x in a if isinstance(x,dict) and 'id' in x)
 nextid=max(ids)+1;strings=load('data/local/lng/strings/monsters.json');langs=['enUS','deDE','esES','frFR','itIT','koKR','plPL','esMX','jaJP','ptBR','ruRU','zhTW','zhCN']
 for u in UNITS:
  key='WorkshopModelTest_'+u
  for existing in strings:
   if existing['Key']==key:existing.update({l:NAMES[u] for l in langs})
  if not any(x['Key']==key for x in strings):strings.append({'id':nextid,'Key':key,**{l:NAMES[u] for l in langs}});nextid+=1
 dump('data/local/lng/strings/monsters.json',strings)
 for prefix in ['', 'base/']:
  rel='data/global/excel/'+prefix+'monstats.txt'
  if not (root/rel).exists():continue
  rs=rows(read(rel));by={x['Id']:x for x in rs};nextidx=max(int(x['*hcIdx']) for x in rs if x['*hcIdx'].isdigit())+1
  for u in UNITS:
   mid=u+'_test'
   existing=by.get(mid)
   row=by['thornhulk1'].copy();row.update(Id=mid,**{'*hcIdx':str(nextidx)},NextInClass='',NameStr='WorkshopModelTest_'+u,MinGrp='1',MaxGrp='2',Level='1',Velocity='4',Run='6',MonProp='',Rarity='1')
   # Existing D2R melee AI is intentional: this is a model/animation test.
   row=tune(row,u,by['baalcrab'])
   if existing is not None:
    row['*hcIdx']=existing['*hcIdx'];existing.update(row)
   else:rs.append(row);by[mid]=row;nextidx+=1
  assert len({x['Id'] for x in rs})==len(rs)
  changes[rel]=encoded(rs)
  rel='data/global/excel/'+prefix+'levels.txt';levels=rows(read(rel));original=[x.copy() for x in levels]
  for row in levels:
   if row['Id'] not in ('2','3'):continue
   pool=UNDEAD if row['Id']=='2' else LEGION
   row['NumMon']=str(len(pool))
   for pre in ['mon','nmon','umon']:
    slots=[k for k in row if k.startswith(pre) and k[len(pre):].isdigit()];assert len(slots)>=len(pool)
    for k in slots:row[k]=''
    for i,u in enumerate(pool,1):row[pre+str(i)]=u+'_test'
   for k in ['MonDen','MonDen(N)','MonDen(H)']:row[k]='700'
  assert all(a==b for a,b in zip(original,levels) if a['Id'] not in ('2','3'))
  changes[rel]=encoded(levels)
 backup=REPO/'archive/local/backups/wc3-blood-moor'/datetime.datetime.now().strftime('%Y%m%d-%H%M%S')
 manifest={'root':str(root),'units':UNITS,'changed':[],'created':[],'sha256':{}}
 for rel,data in changes.items():
  p=root/rel
  if p.exists() and p.read_bytes()==data:continue
  manifest['changed' if p.exists() else 'created'].append(rel);manifest['sha256'][rel]=hashlib.sha256(data).hexdigest()
  if args.install:
   if p.exists():b=backup/rel;b.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(p,b)
   p.parent.mkdir(parents=True,exist_ok=True);p.write_bytes(data);assert p.read_bytes()==data
 if args.install:
  backup.mkdir(parents=True,exist_ok=True);(backup/'manifest.json').write_text(json.dumps(manifest,indent=2))
 print(json.dumps({'installed':args.install,'units':len(UNITS),'changed':len(manifest['changed']),'created':len(manifest['created']),'backup':str(backup)},indent=2))
if __name__=='__main__':main()
