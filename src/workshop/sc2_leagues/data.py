"""Private SC2 encounter classes: stable IDs, no unit loot, building rewards."""
from pathlib import Path
import json,sys,shutil
from combat.port import read,write
HERE=Path(__file__).parent
BUILDINGS=['pylon','warpgate','nexus','nyduscanal']
UNITS=['ultralisk','zergling','baneling','hydralisk','roach','queen','ravager','lurker','infestor','swarmhost','locust','zealot','adept','stalker','sentry','hightemplar','darktemplar','archon','immortal','disruptor']
# Relative power follows SC2 life/shields and unit roles; caster damage is in abilities.
HP=[1800,100,100,300,350,450,450,500,300,400,80,320,300,400,250,200,300,1350,900,500]
DAMAGE=[350,70,40,150,120,40,140,100,15,0,60,150,100,120,20,10,230,300,250,0]
def install(root):
 root=Path(root);assets=[]
 _,orig=read(root/'data/global/excel/monstats.txt');by={r['Id']:r for r in orig}
 bp=HERE/'data.json'
 if bp.exists():b=json.loads(bp.read_text())
 else:
  first=max(int(r['*hcIdx']) for r in orig if r['*hcIdx'].isdigit())+1
  b={'buildings':{n:first+i for i,n in enumerate(BUILDINGS)},'units':{n:first+4+i for i,n in enumerate(UNITS)}};bp.write_text(json.dumps(b,indent=2))
 mapping=json.loads((root/'data/hd/character/monsters.json').read_text(encoding='utf-8-sig'))
 for pre in ['','base/']:
  folder=root/('data/global/excel/'+pre)
  h,rs=read(folder/'treasureclassex.txt')
  for race,code in [('protoss','q'),('zerg','r')]:
   for tier,weights in enumerate([[80,15,4,1],[65,25,8,2],[50,32,15,3]]):
    name=f'ws_sc2_{race}_{tier}';r=next((r for r in rs if r['Treasure Class']==name),None)
    if r is None:r={k:'' for k in h};rs.append(r)
    r.update({'Treasure Class':name,'Picks':'1','NoDrop':'0','*eol':'0'})
    for i,w in enumerate(weights,1):r.update({f'Item{i}':f'L{code}{i}',f'Prob{i}':str(w)})
  write(folder/'treasureclassex.txt',h,rs)
  # TC IDs use the physical row index (including Expansion marker), as native parser.
  mythical_tc=next(i for i,r in enumerate(rs) if r['Treasure Class']=='Ws Mythical Pool')
  tc=[[next(i for i,r in enumerate(rs) if r['Treasure Class']==f'ws_sc2_{race}_{tier}') for tier in range(3)] for race in ['protoss','zerg']]
  h,rs=read(folder/'monstats.txt');by={r['Id']:r for r in rs}
  for building,names in [(True,BUILDINGS),(False,UNITS)]:
   for n in names:
    key='ws_sc2_'+n;r=next((r for r in rs if r['Id']==key),None)
    if r is None:r=by['zombie1' if building else n+'_test'].copy();rs.append(r)
    r.update(Id=key,**{'*hcIdx':str(b['buildings' if building else 'units'][n])},NextInClass='',Rarity='0',neverCount='1',isSpawn='0',MinGrp='1',MaxGrp='1',MonProp='',MonPropN='',MonPropH='')
    for k in list(r):
     if k.startswith(('TreasureClass','Exp')):r[k]=''
    if building:
     r.update(BaseId=key,MonStatsEx=key,NameStr='SC2Building_'+n,AI='Idle',Velocity='0',Run='0',Level='1',**{'Level(N)':'1','Level(H)':'1'},killable='1',enabled='1',inTown='0',boss='0',primeevil='0',noRatio='0',npc='0',Align='0',flying='0',opendoors='0')
     for k in list(r):
      if k.startswith(('Skill','Sk','Miss','A1MinD','A1MaxD','A2MinD','A2MaxD','El','Res','Drain','Crit')):r[k]=''
     if n in ['nexus','nyduscanal']:
      for k in list(r):
       if k.startswith('TreasureClass'):r[k]='ws_sc2_'+('protoss' if n=='nexus' else 'zerg')+'_0'
     for suffix in ('','(N)','(H)'):r['Exp'+suffix]=str({'pylon':3200,'warpgate':5000,'nexus':8400,'nyduscanal':5000}[n])
     mapping[key]=n+'_test'
    else:mapping[key]=mapping.get(n+'_test',n+'_test')
  # Disallow unknown donor columns introduced by schema spelling changes.
  for r in rs:
   for k in list(r):
    if k not in h:del r[k]
  suicide=next(r for r in rs if r['Id']=='suicideminion1')
  for r in rs:
   if r['Id'] in ('baneling_test','ws_sc2_baneling'):
    for suffix in ('','(N)','(H)'):
     for field in ('A1MinD','A1MaxD'):r[field+suffix]=str(2*int(suicide[field+suffix]))
  write(folder/'monstats.txt',h,rs)
  h,rs=read(folder/'monstats2.txt');donor=next(r for r in rs if r['Id']=='thornhulk1')
  for n in BUILDINGS:
   key='ws_sc2_'+n;r=next((r for r in rs if r['Id']==key),None)
   if r is None:r=donor.copy();rs.append(r)
   r.update(Id=key,SizeX='3',SizeY='3',Height='3',OverlayHeight='3',pixHeight='160',SizeX2='3',SizeY2='3',noSel='0',isSel='1',corpseSel='0',restore='0')
   for k in list(r):
    if k not in h:del r[k]
   rsz={'pylon':(100,160),'warpgate':(180,180),'nexus':(220,190),'nyduscanal':(150,180)}[n]
   for k,v in [('SelTop',-rsz[1]),('SelLeft',-rsz[0]//2),('SelWidth',rsz[0]),('SelHeight',rsz[1])]:
    if k in h:r[k]=str(v)
  write(folder/'monstats2.txt',h,rs)
  assets.extend('data/global/excel/'+pre+n+'.txt' for n in ['monstats','monstats2','treasureclassex'])
 p=root/'data/hd/character/monsters.json';p.write_text(json.dumps(mapping,indent=2));assets.append(p.relative_to(root).as_posix())
 p=root/'data/local/lng/strings/monsters.json';ss=json.loads(p.read_text(encoding='utf-8-sig'));last=max(r['id'] for f in p.parent.glob('*.json') for r in json.loads(f.read_text(encoding='utf-8-sig')) if 'id' in r)
 for n,title in zip(BUILDINGS,['Pylon','Warp Gate','Nexus','Nydus Canal']):
  key='SC2Building_'+n;r=next((r for r in ss if r['Key']==key),None)
  if r is None:last+=1;r={'id':last,'Key':key};ss.append(r)
  for lang in ss[0]:
   if lang not in ('id','Key'):r[lang]=title
 p.write_text(json.dumps(ss,indent=2,ensure_ascii=False),encoding="utf-8");assets.append(p.relative_to(root).as_posix())
 header='#pragma once\nnamespace SC2League {\ninline constexpr int Buildings[]={'+','.join(str(b['buildings'][n]) for n in BUILDINGS)+'};\n'
 header+='inline constexpr int Units[]={'+','.join(str(b['units'][n]) for n in UNITS)+'};\n'
 header+='inline constexpr int Originals[]={'+','.join(by[n+'_test']['*hcIdx'] for n in UNITS)+'};\n'
 header+='inline constexpr int LifeWeights[]={'+','.join(map(str,HP))+'};\ninline constexpr int DamageWeights[]={'+','.join(map(str,DAMAGE))+'};\n'
 header+='inline constexpr unsigned short MythicalTreasure='+str(mythical_tc)+';\n'
 header+='inline constexpr unsigned short Treasure[2][3]={'+','.join('{'+','.join(map(str,a))+'}' for a in tc)+'};\n}\n'
 out=root/'workshop/sc2_leagues';out.mkdir(parents=True,exist_ok=True);(out/'bindings.h').write_text(header)
 from sc2_leagues.audio import install as install_audio
 assets.extend(install_audio(root))
 return assets
