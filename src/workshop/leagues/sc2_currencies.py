"""SC2 league currency item definitions and native artwork."""
from pathlib import Path
import json,struct,sys
sys.path.insert(0,str(Path(__file__).resolve().parents[1]))
from combat.port import read,write
from item_visuals import add_mappings
from PIL import Image
HERE=Path(__file__).parent
FAMILIES=[{'id':'protoss','name':'Protoss','color':[.2,.7,1.],'orbs':['Resonance','Warp','Khala','Ascendancy']},{'id':'zerg','name':'Zerg','color':[.65,.3,.85],'orbs':['Spore','Brood','Mutation','Overmind']}]
CODES=[[f'L{family}{tier}' for tier in range(1,5)] for family in ['q','r']]
HELP='Prepared league currency.\nCrafting effects and encounter drops are not active yet.\nStored in League items.'
def install(root):
 root=Path(root);assets=[];labels={};mapping={}
 def save(rel,data):
  p=root/rel;p.parent.mkdir(parents=True,exist_ok=True);p.write_bytes(data);assets.append(rel)
 for pre in ['','base/']:
  rel='data/global/excel/'+pre+'misc.txt';h,rows=read(root/rel);template=next(x for x in rows if x['code']=='Ln1')
  for m,family in enumerate(FAMILIES):
   for t,name in enumerate(family['orbs']):
    code=CODES[m][t];old=next((x for x in rows if x['code']==code),None)
    assert old is None or old['name']==name+' Orb (t'+str(t+1)+')',code
    row=template.copy();row.update(code=code,normcode=code,ubercode=code,ultracode=code,name=name+' Orb (t'+str(t+1)+')',namestr=code,NightmareUpgrade=code,HellUpgrade=code,spawnable='0',useable='0',pSpell='-1',spelldescstr=f'LeagueOrbHelp{m+3}{t}',spelldescstr2='',invwidth='1',invheight='1',AdvancedStashStackable='1',UICatOverride='wleague')
    if old is None:rows.append(row)
    else:old.update(row)
    labels[code]='\u00ffc'+('3' if m==0 else ';')+name+' Orb (t'+str(t+1)+')\u00ffc0'
  write(root/rel,h,rows);assets.append(rel)
 labels['WorkshopSCOrbPrepared']=HELP
 rel='data/local/lng/strings/item-names.json';strings=json.loads((root/rel).read_text(encoding='utf-8-sig'));last=max(x['id'] for f in (root/rel).parent.glob('*.json') for x in json.loads(f.read_text(encoding='utf-8-sig')) if 'id' in x)
 for key,value in labels.items():
  row=next((x for x in strings if x['Key']==key),None)
  if row is None:last+=1;row={'id':last,'Key':key};strings.append(row)
  for lang in strings[0]:
   if lang not in ['id','Key']:row[lang]=value
 save(rel,json.dumps(strings,ensure_ascii=False,indent=2).encode())
 for m,family in enumerate(FAMILIES):
  for t,code in enumerate(CODES[m]):
   name='workshop_league_'+family['id']+str(t);im=Image.open(HERE/'art'/(family['id']+str(t)+'.png')).convert('RGBA')
   assert im.getchannel('A').getextrema()==(0,255)
   for suffix,size in [('.sprite',98),('.lowend.sprite',49)]:
    icon=im.resize((size,size),Image.Resampling.LANCZOS);save('data/hd/global/ui/items/misc/uniquecharm/'+name+suffix,struct.pack('<4sHH8I',b'SpA1',31,size,size,size,0,1,0,0,0,0)+icon.tobytes())
   # Existing league ground jewel definition; no new encounter/drop behavior.
   ground=json.loads((root/'data/hd/items/misc/uniquecharm/workshop_league_night0.json').read_text())
   save('data/hd/items/misc/uniquecharm/'+name+'.json',json.dumps(ground,indent=2).encode());mapping[code]={'asset':'uniquecharm/'+name}
 add_mappings(root/'data/hd/items/items.json',mapping);assets.append('data/hd/items/items.json')
 return assets
if __name__=='__main__':
 root=Path(sys.argv[1]);assets=install(root)
 from leagues.stash import install as stash
 assets+=stash(root)
 (HERE/'sc2-assets.json').write_text(json.dumps(sorted(set(assets)),indent=2))
 print('Prepared 8 SC2 currencies and 20 League stash slots')
