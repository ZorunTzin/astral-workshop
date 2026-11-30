"""Merge the four locally validated Zerg models into Workshop without replacing shared caches."""
from pathlib import Path
import sys,json,csv,io,shutil,hashlib,datetime
REPO=Path(__file__).resolve().parents[3]
SOURCE=None
sys.path.insert(0,str(REPO/'build/ultralisk/tools/d2rAI-toolkit'))
from hdkit.formats import model_lod_desc as lod
UNITS={'zergling':{'donor':'thornhulk1','speed':7,'hp':(60,90)},'baneling':{'donor':'suicideminion1','speed':6,'hp':(40,65)},'hydralisk':{'donor':'quillrat1','speed':4,'hp':(120,180)},'roach':{'donor':'quillrat1','speed':4,'hp':(180,240)}}

def free_string_id(root):
    ids=set()
    for folder in [REPO/'data/local/lng/strings', root/'data/local/lng/strings']:
        for p in folder.glob('*.json'):
            entries=json.loads(p.read_text(encoding='utf-8-sig'))
            if isinstance(entries,list):
                ids.update(int(e['id']) for e in entries if isinstance(e,dict) and 'id' in e)
    return max(ids)+1

def integrate(root,backup,species,string_id):
    SOURCE=REPO/'build/zerg'/species/'overlay'
    ID=species+'_test'
    MODEL=f'data/hd/character/enemy/{ID}/torso.model'
    name=species.capitalize()
    key=name+'Test'
    config=UNITS[species]
    changes={}
    def read(rel):
        p=root/rel
        return (p if p.exists() else REPO/rel).read_bytes()
    def load(rel):return json.loads(read(rel).decode('utf-8-sig'))
    def dump(rel,obj):
        if rel=='data/hd/model_lod_desc.json':
            text=json.dumps(obj,separators=(',',':'))
        elif rel=='data/hd/texture_desc_cache.json':
            text=json.dumps(obj,indent=4)
        else:
            text=json.dumps(obj,ensure_ascii=False,indent=2)+'\n'
        changes[rel]=text.encode('utf-8')
    for p in (SOURCE/f'data/hd/character/enemy/{ID}').rglob('*'):
        if p.is_file():changes[p.relative_to(SOURCE).as_posix()]=p.read_bytes()
    rel=f'data/hd/character/enemy/{ID}.json';changes[rel]=(SOURCE/rel).read_bytes()
    rel='data/hd/model_lod_desc.bin';old=read(rel)
    changes[rel]=lod.add_own(old,{MODEL:lod.records((SOURCE/rel).read_bytes(),MODEL)})
    # The entire existing model index must survive, not just the donor entry.
    before=lod.parse(old)[0];after=lod.parse(changes[rel])[0]
    assert {e[:4] for e in before} <= {e[:4] for e in after}
    rel='data/hd/model_lod_desc.json';j=load(rel);j[MODEL]={'lods':2};dump(rel,j)
    rel='data/hd/texture_desc_cache.json';j=load(rel)
    new=[e for e in json.loads((SOURCE/rel).read_text()) if f'/{ID}/' in e['filename']]
    keys={e['filename'] for e in new};j=[e for e in j if e['filename'] not in keys]+new;dump(rel,j)
    rel='data/hd/character/monsters.json';j=load(rel);j[ID]=ID;dump(rel,j)
    rel='data/local/lng/strings/monsters.json';j=load(rel)
    if not any(e['Key']==key for e in j):
        locales=['enUS','deDE','esES','frFR','itIT','koKR','plPL','esMX','jaJP','ptBR','ruRU','zhTW','zhCN']
        j.append({'id':string_id,'Key':key,**{k:name for k in locales}})
    dump(rel,j)
    for prefix in ['', 'base/']:
        for table in ['monstats','levels']:
            rel='data/global/excel/'+prefix+table+'.txt'
            rows=list(csv.DictReader(io.StringIO(read(rel).decode('utf-8-sig')),delimiter='\t'));fields=list(rows[0])
            if table=='monstats':
                if not any(r['Id']==ID for r in rows):
                    row=dict(next(r for r in rows if r['Id']==config['donor']))
                    row.update({'Id':ID,'*hcIdx':str(max(int(r['*hcIdx']) for r in rows if r['*hcIdx'].isdigit())+1),'NextInClass':'','NameStr':key,'MinGrp':'1','MaxGrp':'2','Level':'1','minHP':str(config['hp'][0]),'maxHP':str(config['hp'][1]),'Velocity':str(config['speed']),'Run':str(config['speed'])})
                    if species=='roach':row['MissA2']='goospit1'
                    if species=='baneling':row['MonProp']=''
                    rows.append(row)
            else:
                row=next(r for r in rows if r['Id']=='2')
                # A local five-species test pool; preserve area level, density and every other area.
                row['NumMon']='5'
                for prefix in ['mon','nmon','umon']:
                    for k in list(row):
                        if k.startswith(prefix) and k[len(prefix):].isdigit():row[k]=''
                    for i,unit_id in enumerate(['ultralisk_test']+[u+'_test' for u in UNITS],1):row[prefix+str(i)]=unit_id
            buf=io.StringIO(newline='');w=csv.DictWriter(buf,fields,delimiter='\t',lineterminator='\r\n');w.writeheader();w.writerows(rows);changes[rel]=buf.getvalue().encode('utf-8')
    manifest=[]
    for rel,data in changes.items():
        p=root/rel
        if p.exists() and p.read_bytes()==data:continue
        if p.exists():
            b=backup/rel;b.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(p,b)
        p.parent.mkdir(parents=True,exist_ok=True);p.write_bytes(data)
        assert hashlib.sha256(p.read_bytes()).digest()==hashlib.sha256(data).digest()
        manifest.append(rel)
    backup.mkdir(parents=True,exist_ok=True)
    (backup/'changed-files.json').write_text(json.dumps(manifest,indent=2))
    print(root,':',len(manifest),'files updated')
    return sorted(changes)

if __name__=='__main__':
    stamp=datetime.datetime.now().strftime('%Y%m%d-%H%M%S')
    backup=REPO/'archive/local/backups/zerg-integration'/stamp
    roots=[REPO,REPO/'build/workshop-clusters',Path(r'B:\D2R\Diablo II Resurrected\Mods\ReimaginedWorkshop\ReimaginedWorkshop.mpq')]
    start=max(free_string_id(root) for root in roots);assets=set()
    for i,species in enumerate(UNITS):
        for label,root in zip(['repo','build','installed'],roots):
            assets.update(integrate(root,backup/species/label,species,start+i))
    (Path(__file__).parent/'zerg-assets.json').write_text(json.dumps(sorted(assets),indent=2))
    print('Backups:',backup)
