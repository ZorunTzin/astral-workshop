"""Merge the locally validated Ultralisk into Workshop without replacing shared caches."""
from pathlib import Path
import sys,json,csv,io,shutil,hashlib,datetime
REPO=Path(__file__).resolve().parents[3]
SOURCE=REPO/'build/ultralisk/overlay'
sys.path.insert(0,str(REPO/'build/ultralisk/tools/d2rAI-toolkit'))
from hdkit.formats import model_lod_desc as lod
MODEL='data/hd/character/enemy/ultralisk_test/torso.model'
ID='ultralisk_test'

def free_string_id(root):
    ids=set()
    for folder in [REPO/'data/local/lng/strings', root/'data/local/lng/strings']:
        for p in folder.glob('*.json'):
            entries=json.loads(p.read_text(encoding='utf-8-sig'))
            if isinstance(entries,list):
                ids.update(int(e['id']) for e in entries if isinstance(e,dict) and 'id' in e)
    return max(ids)+1

def integrate(root,backup):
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
    for p in (SOURCE/'data/hd/character/enemy/ultralisk_test').rglob('*'):
        if p.is_file():changes[p.relative_to(SOURCE).as_posix()]=p.read_bytes()
    rel='data/hd/character/enemy/ultralisk_test.json';changes[rel]=(SOURCE/rel).read_bytes()
    rel='data/hd/model_lod_desc.bin';old=read(rel)
    changes[rel]=lod.add_own(old,{MODEL:lod.records((SOURCE/rel).read_bytes(),MODEL)})
    # The entire existing model index must survive, not just the donor entry.
    before=lod.parse(old)[0];after=lod.parse(changes[rel])[0]
    assert {e[:4] for e in before} <= {e[:4] for e in after}
    rel='data/hd/model_lod_desc.json';j=load(rel);j[MODEL]={'lods':2};dump(rel,j)
    rel='data/hd/texture_desc_cache.json';j=load(rel)
    new=[e for e in json.loads((SOURCE/rel).read_text()) if '/ultralisk_test/' in e['filename']]
    keys={e['filename'] for e in new};j=[e for e in j if e['filename'] not in keys]+new;dump(rel,j)
    rel='data/hd/character/monsters.json';j=load(rel);j[ID]=ID;dump(rel,j)
    rel='data/local/lng/strings/monsters.json';j=load(rel)
    if not any(e['Key']=='UltraliskTest' for e in j):
        locales=['enUS','deDE','esES','frFR','itIT','koKR','plPL','esMX','jaJP','ptBR','ruRU','zhTW','zhCN']
        j.append({'id':free_string_id(root),'Key':'UltraliskTest',**{k:'Ultralisk' for k in locales}})
    dump(rel,j)
    for prefix in ['', 'base/']:
        for table in ['monstats','levels']:
            rel='data/global/excel/'+prefix+table+'.txt'
            rows=list(csv.DictReader(io.StringIO(read(rel).decode('utf-8-sig')),delimiter='\t'));fields=list(rows[0])
            if table=='monstats':
                if not any(r['Id']==ID for r in rows):
                    row=dict(next(r for r in rows if r['Id']=='thornhulk1'))
                    row.update({'Id':ID,'*hcIdx':str(max(int(r['*hcIdx']) for r in rows if r['*hcIdx'].isdigit())+1),'NextInClass':'','NameStr':'UltraliskTest','MinGrp':'1','MaxGrp':'1','Level':'1','minHP':'80','maxHP':'100','A1MinD':'1','A1MaxD':'2'})
                    rows.append(row)
            else:
                row=next(r for r in rows if r['Id']=='2')
                # Replace only the zombie spawn slot; retain Fallen, Quill Rats and local density settings.
                for key in ['mon1','nmon1','umon1']:row[key]=ID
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
    backup=REPO/'archive/local/backups/ultralisk-integration'/stamp
    roots=[REPO,REPO/'build/workshop-clusters',Path(r'B:\D2R\Diablo II Resurrected\Mods\ReimaginedWorkshop\ReimaginedWorkshop.mpq')]
    for label,root in zip(['repo','build','installed'],roots):
        assets=integrate(root,backup/label)
    (Path(__file__).parent/'ultralisk-assets.json').write_text(json.dumps(assets,indent=2))
    print('Backups:',backup)
