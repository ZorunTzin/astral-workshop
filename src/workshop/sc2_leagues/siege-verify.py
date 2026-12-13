import struct,sys
from pathlib import Path
p=Path(sys.argv[1])
import csv
for table in ('misc.txt','base/misc.txt'):
 with (p/'global/excel'/table).open(encoding='utf-8-sig',newline='') as src:
  portal,=[r for r in csv.DictReader(src,delimiter='\t') if r['code']=='Wpb']
  assert portal['cost']=='1000000' and portal['AkaraMin']==portal['AkaraMax']=='1'
import json,runpy
orb=runpy.run_path(str(Path(__file__).with_name('siege-data.py')))
labels={r['Key']:r for r in json.loads((p/'local/lng/strings/item-names.json').read_bytes())}
for key,value in orb['ORB_LABELS'].items():
 for lang in labels[key].keys()-{'id','Key'}:assert labels[key][lang]==value
assert max(map(len,orb['ORB_LINES']))<=40
assert labels['WsSiegeHelp']['enUS'].splitlines()[::-1]==list(orb['ORB_LINES'])
raw=(p/'global/tiles/workshop/siege-base.ds1').read_bytes()
wall,orient,floor=[struct.unpack_from('<18605I',raw,32+74420*i) for i in range(3)]
free={(i%305,i//305) for i,v in enumerate(floor) if v and not wall[i]}
seen=set();todo=[(151,30)]
while todo:
 x,y=todo.pop()
 if (x,y) not in free or (x,y) in seen:continue
 seen.add((x,y));todo.extend([(x+1,y),(x-1,y),(x,y+1),(x,y-1)])
assert (265,30) in seen and (263,30) in seen
arena=free-seen
assert arena=={(x,y) for x in range(271,292) for y in range(20,41)}
assert (272,30) in arena and (274,30) in arena
log=Path(sys.argv[2]).read_text().splitlines()
assert log[-1]=='PASS siege'
bounds=[tuple(map(int,l.split()[1:])) for l in log if l.startswith('SAFE ')]
assert len(bounds)>675 and (585,150) in {(x,150) for x,lo,hi in bounds if lo<=150<=hi}
for x,lo,hi in bounds:
 for y in range(lo,hi+1):
  for dx in (-1,1):
   for dy in (-1,1):
    assert (148+(x+dx)//5,(y+dy)//5) in free,(x,y,dx,dy)
print('Validated clearance for',len(bounds),'columns')
points=[tuple(map(int,l.split()[1:])) for l in log if l.startswith('POS ')]
assert len(points)==620
for x,y,c in points:assert (148+x//5,y//5) in seen,(x,y,c)
print('Connected tiles',len(seen),'all 620 placements and exit reachable')
