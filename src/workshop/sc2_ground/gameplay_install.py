"""Private SC2 gameplay rows, click rectangles and approved Baneling rolling animation."""
from pathlib import Path
import csv,io,json,sys,shutil,datetime
R=Path(__file__).resolve().parents[3];H=Path(__file__).parent
roots=[('installed',Path(r'B:\D2R\Diablo II Resurrected\Mods\ReimaginedWorkshop\ReimaginedWorkshop.mpq'))] if '--install' in sys.argv else [('repo',R),('stage',R/'build/workshop-clusters')]
bak=R/'archive/local/backups/sc2-gameplay'/datetime.datetime.now().strftime('%Y%m%d-%H%M%S')
def rows(p):return list(csv.DictReader(p.open(encoding='utf-8-sig'),delimiter='\t'))
def encode(rs):
 b=io.StringIO(newline='');w=csv.DictWriter(b,rs[0].keys(),delimiter='\t',lineterminator='\r\n');w.writeheader();w.writerows(rs);return b.getvalue().encode()
for label,root in roots:
 changes={}
 for pre in ['','base/']:
  folder='data/global/excel/'+pre;ms=rows(root/(folder+'monstats.txt'));ex=rows(root/(folder+'monstats2.txt'));by={x['Id']:x for x in ex}
  for row in ms:
   if not row['Id'].endswith('_test') or not row['*hcIdx'].isdigit() or not 1780<=int(row['*hcIdx'])<=1802:continue
   unit=row['Id'].removesuffix('_test');name='workshop_sc_'+unit
   if name not in by:
    x=by[row['MonStatsEx']].copy();x.update(Id=name,**{'*hcIdx':str(max(int(x['*hcIdx']) for x in ex if x['*hcIdx'].isdigit())+1)});ex.append(x);by[name]=x
   row['MonStatsEx']=name;x=by[name];x.update(corpseSel='0',revive='0',deadCol='0',limitCorpses='1')
   if unit.startswith(('lurker','swarmhost')):row.update(Velocity='0',Run='0');x.update(mWL='0',mRN='0')
   if unit=='archon':
    row.update(AI='ThornHulk',BaseId='thornhulk1',MissA1='',MissA2='');x['MeleeRng']='4'
   if unit=='colossus':x.update(Height='4',OverlayHeight='4',pixHeight='220',SizeX='3',SizeY='3',noGfxHitTest='1',htTop='-185',htLeft='-65',htWidth='130',htHeight='200',large='1',small='0')
   if unit=='zergling':
    row.update(MinGrp='8',MaxGrp='14',Rarity='5',Velocity='15',Run='20')
    for k in row:
     if k.lower().startswith('minhp'):row[k]='10'
     if k.lower().startswith('maxhp'):row[k]='18'
     if k.startswith(('A1MinD','A2MinD')):row[k]='5'
     if k.startswith(('A1MaxD','A2MaxD')):row[k]='10'
     if k.startswith('aidel'):row[k]='1'
  changes[folder+'monstats.txt']=encode(ms);changes[folder+'monstats2.txt']=encode(ex)
 for unit in ['zergling','baneling','hydralisk','roach','queen','ravager','lurker','infestor','swarmhost','locust','lurker_burrowed','swarmhost_burrowed']:
  rel=f'data/hd/character/enemy/{unit}_test.json';j=json.loads((root/rel).read_text());cs=j['entities'][0]['components'];cs[:]=[c for c in cs if c.get('name')!='workshop_sc_size'];factor=.5 if unit=='zergling' else .7;cs.append({'type':'TransformDefinitionComponent','name':'workshop_sc_size','position':{'x':0,'y':0,'z':0},'orientation':{'x':0,'y':0,'z':0,'w':1},'scale':{'x':factor,'y':factor,'z':factor},'inheritOnlyPosition':False});changes[rel]=json.dumps(j,indent=2).encode()
 rel='data/hd/character/enemy/baneling_test/animation/combined.animations';changes[rel]=(R/'build/zerg/baneling/overlay'/rel).read_bytes()
 for rel,data in changes.items():
  p=root/rel
  if p.exists() and p.read_bytes()==data:continue
  b=bak/label/rel;b.parent.mkdir(parents=True,exist_ok=True)
  if p.exists():shutil.copy2(p,b)
  p.parent.mkdir(parents=True,exist_ok=True);p.write_bytes(data)
 print('Updated',label,len(changes),'gameplay assets')
(H/'gameplay-assets.json').write_text(json.dumps(sorted(changes),indent=2))
