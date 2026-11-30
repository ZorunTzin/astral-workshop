"""Targeted idempotent changes for existing Workshop stages (no skill/TC renumbering)."""
from pathlib import Path
import json
from combat.port import read,write

def install(root):
 root=Path(root);assets=[]
 for pre in ('','base/'):
  folder=root/('data/global/excel/'+pre)
  h,rows=read(folder/'misc.txt')
  for r in rows:
   if r['code'] in ['Wt'+str(i) for i in range(1,6)]+['Wo'+c for c in 'abcdefg']:
    for k in r:
     if k.startswith('Akara'):r[k]='0'
    r['PermStoreItem']='0'
  write(folder/'misc.txt',h,rows)
  h,rows=read(folder/'skilldesc.txt');r=next(r for r in rows if r['skilldesc']=='shock field')
  r.update(desccalca2='6+lvl/3',desccalca3='8+lvl',descline6='36',desctexta6='WorkshopAssassin256Line6',desccalca6='10+lvl')
  write(folder/'skilldesc.txt',h,rows)
  assets.extend('data/global/excel/'+pre+n+'.txt' for n in ('misc','skilldesc'))
 p=root/'data/local/lng/strings/skills.json';rows=json.loads(p.read_text(encoding='utf-8-sig'))
 labels={'WorkshopAssassin256Desc':'Every 3 seconds, pulls nearby enemies inward. Affected enemies are slowed and take increased damage. Boss movement may resist the pull.','WorkshopAssassin256Line6':'Enemies take +%d%% damage'}
 highest=max(r['id'] for f in p.parent.glob('*.json') for r in json.loads(f.read_text(encoding='utf-8-sig')) if 'id' in r)
 langs=[k for k in rows[0] if k not in ('id','Key')]
 for key,text in labels.items():
  r=next((r for r in rows if r['Key']==key),None)
  if r is None:highest+=1;r={'id':highest,'Key':key};rows.append(r)
  for lang in langs:r[lang]=text
 p.write_text(json.dumps(rows,ensure_ascii=False,indent=2),encoding='utf8');assets.append('data/local/lng/strings/skills.json')
 return assets
