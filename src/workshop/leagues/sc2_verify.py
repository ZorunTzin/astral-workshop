from pathlib import Path
import csv,json,sys,struct
R=Path(sys.argv[1]);codes=[f'L{m}{t}' for m in 'qr' for t in range(1,5)]
def rows(name,pre=''):return list(csv.DictReader((R/('data/global/excel/'+pre+name+'.txt')).open(encoding='utf-8-sig'),delimiter='\t'))
for pre in ['','base/']:
 misc=rows('misc',pre)
 for code in codes:
  found=[r for r in misc if r['code']==code];assert len(found)==1;item=found[0]
  assert item['spawnable']=='0' and item['useable']=='0' and item['AdvancedStashStackable']=='1' and item['UICatOverride']=='wleague'
  assert item['spelldescstr']==f'LeagueOrbHelp{3+ord(code[1])-ord("q")}{int(code[2])-1}'
  assert any(code in list(r.values()) for r in rows('treasureclassex',pre))
  assert sum(r.get('input 2')==code for r in rows('cubemain',pre))==4
for mode in ['','controller/']:
 j=json.loads((R/f'data/global/ui/layouts/{mode}bankexpansionlayouthd.json').read_text());group=next(c for c in j['children'] if c['name']=='advancedstash_materials');slots=[c for c in group['children'] if c['name'].startswith('LeagueOrb')]
 assert len(slots)==20 and len({c['fields']['itemCode'] for c in slots})==20
 for a in slots:
  r=a['fields']['rect'];assert r['width']==r['height']==98 and a['fields']['enabled']==False
  for b in slots:
   if a is b:continue
   s=b['fields']['rect'];assert r['x']+98<=s['x'] or s['x']+98<=r['x'] or r['y']+98<=s['y'] or s['y']+98<=r['y']
 for m in range(3):
  for t in range(4):
   c=next(c for c in slots if c['name']==f'LeagueOrb{m}{t}');assert c['fields']['rect']['x']==350+t*300 and c['fields']['rect']['y']==350+m*120-(212 if mode else 0)
for family in ['protoss','zerg']:
 for tier in range(4):
  for suffix,size in [('.sprite',98),('.lowend.sprite',49)]:
   p=R/f'data/hd/global/ui/items/misc/uniquecharm/workshop_league_{family}{tier}{suffix}';raw=p.read_bytes();assert len(raw)==40+size*size*4 and min(raw[43::4])==0 and max(raw[43::4])>240
print('PASS eight active currencies, 20 non-overlapping slots, stable old positions, transparent icons and both difficulty tables')
