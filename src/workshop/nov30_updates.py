"""Idempotent reservation conversion for the two original Assassin buffs."""
from pathlib import Path
import json,re
from combat.port import read,write

def install(root):
 root=Path(root);assets=[];bindings=[]
 for folder in ('data/global/excel','data/global/excel/base'):
  p=root/folder;h,skills=read(p/'skills.txt');dh,ds=read(p/'skilldesc.txt');th,states=read(p/'states.txt')
  by={int(r['*Id']):r for r in skills if r['*Id'].isdigit()}
  local=[]
  for sid in (258,267):
   row=by[sid];name=f'Workshop Reserved Assassin Level {sid}'
   helper=next((r for r in skills if r['skill']==name),None)
   if helper is None:
    helper={k:'' for k in h};helper.update(skill=name,**{'*Id':str(max(int(r['*Id']) for r in skills if r['*Id'].isdigit())+1),'calc4':f"skill('{row['skill']}'.lvl)",'InGame':'1','*eol':'0'});skills.append(helper)
   state=next(r for r in states if r['state']==row['aurastate'])
   # Remove native mutual exclusion: the reservation budget governs coexistence.
   state['group']='';state['aura']='1'
   row.update(mana='0',startmana='0',minmana='0',lvlmana='0',auralencalc='75')
   d=next(r for r in ds if r['skilldesc']==row['skilldesc'])
   for prefix,limit in (('desc',6),('dsc2',4),('dsc3',7)):
    for i in range(1,limit+1):
     if d.get(f'{prefix}calca{i}') in ('ln56','par5','par6') or d.get(f'{prefix}texta{i}') in ('StrSkill3','StrSkill4'):
      for field in ('line','texta','textb','calca','calcb'):d[prefix+field+str(i)]=''
   d.update(dsc3line7='36',dsc3texta7='WorkshopAssassinReservation',dsc3calca7="max(1,(15+3*lvl)*100/(100+stat('workshop_reservation_efficiency'.accr)))")
   local.append((sid,18,int(state['*ID']),int(helper['*Id']),15,3))
  if bindings:assert local==bindings
  bindings=local
  for file,header,rows in (('skills',h,skills),('skilldesc',dh,ds),('states',th,states)):
   write(p/(file+'.txt'),header,rows);assets.append(folder+'/'+file+'.txt')
 for p in (root/'workshop/combat/aura_bindings.h',):
  s=p.read_text();s=re.sub(r',?\n\{(?:258|267),[^}]+\}', '',s)
  s=s.replace('\n};',',\n'+',\n'.join('{'+','.join(map(str,b))+'}' for b in bindings)+'\n};',1);p.write_text(s)
 p=root/'data/local/lng/strings/skills.json';rows=json.loads(p.read_text(encoding='utf-8-sig'))
 r=next((r for r in rows if r['Key']=='WorkshopAssassinReservation'),None)
 if r is None:
  last=max(r['id'] for f in p.parent.glob('*.json') for r in json.loads(f.read_text(encoding='utf-8-sig')) if 'id' in r)
  r={'id':last+1,'Key':'WorkshopAssassinReservation'};rows.append(r)
 for lang in rows[0]:
  if lang not in ('id','Key'):r[lang]='Mana reserved: %d'
 p.write_text(json.dumps(rows,ensure_ascii=False,indent=2),encoding='utf8');assets.append(p.relative_to(root).as_posix())
 # All Assassin reservations follow the same required-level tiers and 150% factor as Paladin.
 costs={}
 for folder in ('data/global/excel','data/global/excel/base'):
  p=root/folder;_,skills=read(p/'skills.txt');dh,descs=read(p/'skilldesc.txt')
  for sid in (258,267,263,278,276,257,277):
   row=next(r for r in skills if r['*Id']==str(sid));tier={1:1,6:2,12:3,18:4,24:5,30:6}[int(row['reqlevel'])]
   costs[sid]=(15*tier,3*tier);base,growth=costs[sid]
   desc=next(r for r in descs if r['skilldesc']==row['skilldesc'])
   formula=f"max(1,({base}+{growth}*lvl)*150/(100+stat('workshop_reservation_efficiency'.accr)))"
   for key,value in list(desc.items()):
    if 'calca' in key and 'workshop_reservation_efficiency' in value:desc[key]=formula
  write(p/'skilldesc.txt',dh,descs)
 p=root/'workshop/combat/aura_bindings.h';text=p.read_text()
 for sid,(base,growth) in costs.items():
  text=re.sub(r'(\{'+str(sid)+r',\d+,\d+,\d+,)\d+,\d+(\})',lambda m:m[1]+f'{base},{growth}'+m[2],text)
 p.write_text(text)
 _,monsters=read(root/'data/global/excel/monstats.txt')
 bosses=[int(r['*hcIdx']) for r in monsters if r.get('boss')=='1' and r.get('*hcIdx','').isdigit()]
 (root/'workshop/combat/elite_boss_classes.h').write_text('#pragma once\nnamespace EliteResistance {inline constexpr int BossClasses[]={'+','.join(map(str,bosses))+'};}\n')
 return assets
