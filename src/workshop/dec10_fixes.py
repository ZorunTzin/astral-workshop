"""Idempotent December fixes; preserve table identities and save bit widths."""
from pathlib import Path
import json,re
from combat.port import read,write

# Keep both inactive helper slots in the historical allocation order. Later
# skills have stable IDs that must not shift on a clean table rebuild.
HANDLERS={40:18,46:23,50:18,52:25,57:29,58:23,60:18,68:None,117:18,138:68,149:68,155:68,235:None,249:124,250:124}
BUFFS={sid:fn for sid,fn in HANDLERS.items() if fn is not None}
REPLACEMENTS={40:38,46:47,50:45,52:47,57:53,58:49,60:59,117:112,138:130,149:146,155:154,249:244,250:234}

def restore_casts(by,ds):
 # The native periodic event would dispatch srvdofunc 18 a second time and
 # toggle the reservation off. ReservedClassBuffs now drives strikes itself.
 by[57].update(periodic='')
 for sid,mana in ((68,'11'),(235,'5')):
  s=by[sid]
  s.update(srvdofunc='18',startmana='1',minmana='1',mana=mana,lvlmana='1',auralencalc='')
  d=ds[s['skilldesc']]
  for key,value in list(d.items()):
   if value!='WorkshopAuraReserved':continue
   for kind in ('line','texta','textb','calca','calcb'):d[key.replace('texta',kind)]=''
  d.update(descline1='36',desctexta1='StrSkill3',desctextb1='',desccalca1='usmc',desccalcb1='256')

def remove_shield_bindings(text):
 return re.sub(r'(?m)^\{(?:68|235),[^{}\n]+\},?\n','',text)

def install(root):
 root=Path(root);audit={};bindings=root/'workshop/combat/aura_bindings.h';newdefs=[]
 canonical=root/'src/workshop/combat/aura_bindings.h'
 if canonical.exists():bindings=canonical
 text=remove_shield_bindings(bindings.read_text())
 for folder in ('data/global/excel','data/global/excel/base'):
  p=root/folder;sh,skills=read(p/'skills.txt');by={int(r['*Id']):r for r in skills if r['*Id'].isdigit()};names={r['skill']:r for r in skills}
  _,states=read(p/'states.txt');stateids={r['state']:int(r['*ID']) for r in states if r['*ID'].isdigit()}
  dh,descs=read(p/'skilldesc.txt');ds={r['skilldesc']:r for r in descs};defs=[]
  restore_casts(by,ds)
  for sid,fn in HANDLERS.items():
   s=by[sid];name='Workshop Reserved Level '+s['skill'];helper=names.get(name)
   if helper is None:
    helper={k:'' for k in sh};helper.update(skill=name,**{'*Id':str(max(by)+1),'calc4':"skill('"+s['skill']+"'.lvl)",'reqlevel':'1','maxlvl':'1','*eol':'0'});skills.append(helper);by[int(helper['*Id'])]=helper;names[name]=helper
   if fn is None:continue
   base=15*(min(30,max(1,int(s['reqlevel'] or 1)))//6+1);base=min(base,90);growth=base//5
   defs.append((sid,fn,stateids[s['aurastate']],int(helper['*Id']),base,growth))
   s.update(srvdofunc='18',mana='0',lvlmana='0',minmana='0',startmana='0',auralencalc='75')
   d=ds[s['skilldesc']]
   for prefix,n in [('desc',6),('dsc2',4),('dsc3',7)]:
    for i in range(1,n+1):
     if d.get(prefix+'line'+str(i))=='1' or d.get(prefix+'texta'+str(i)) in ('StrSkill3','StrSkillDurationSingular','StrSkillDurationPlural','StrSkillBlazeDuration','Secplev2'): # Retain projectile fire/cold/freeze lengths, remove buff duration and cast cost.
      for kind in ['line','texta','textb','calca','calcb']:d[prefix+kind+str(i)]=''
   slots=[(pre,i) for pre,n in [('desc',6),('dsc2',4),('dsc3',7)] for i in range(1,n+1)]
   existing=next(((pre,i) for pre,i in slots if d.get(pre+'texta'+str(i))=='WorkshopAuraReserved'),None)
   pre,i=existing or next((pre,i) for pre,i in slots if not d.get(pre+'line'+str(i)))
   d.update({pre+'line'+str(i):'3',pre+'texta'+str(i):'WorkshopAuraReserved',pre+'textb'+str(i):'WorkshopAuraEmpty',pre+'calca'+str(i):f'({base}+{growth}*lvl)*150/(100+stat(\'workshop_reservation_efficiency\'.accr))',pre+'calcb'+str(i):''})
  if newdefs:assert defs==newdefs
  newdefs=defs
  by[54].update(restrict='1',State1='',State2='',State3='')
  comet=by[476];d=ds[comet['skilldesc']];d['str long']=d['str short']='WorkshopCometDescription'
  write(p/'skills.txt',sh,skills);write(p/'skilldesc.txt',dh,descs)
  # Buff charges are replaced with a usable offensive skill of the same class.
  blocked=set(BUFFS)|{int(v) for v in re.findall(r'\{(\d+),',text)}|{223,228,150}
  changed=[]
  fallback={'ama':12,'sor':47,'nec':67,'pal':112,'bar':146,'dru':225,'ass':256}
  for table in ('magicprefix','magicsuffix','automagic'):
   h,rows=read(p/(table+'.txt'))
   for r in rows:
    for i in range(1,4):
     if r.get(f'mod{i}code')!='charged':continue
     v=r[f'mod{i}param'];s=by.get(int(v)) if v.isdigit() else names.get(v)
     if s and int(s['*Id']) in blocked:
      target=REPLACEMENTS.get(int(s['*Id']),fallback.get(s['charclass'],47));r[f'mod{i}param']=by[target]['skill'];changed.append((table,r['name'],s['skill'],by[target]['skill']))
   write(p/(table+'.txt'),h,rows)
  h,rows=read(p/'cubemain.txt');_,sets=read(p/'setitems.txt');sets={r['index']:r for r in sets}
  for r in rows:
   if r['description'].startswith('Workshop - Direct set reforge '):r.update(lvl=str(max(100,int(sets[r['output']]['lvl'] or 0))),ilvl='0',plvl='0')
  write(p/'cubemain.txt',h,rows)
  # Native Rogue admission checks bow/bow-quiver ancestry. Preserve actual
  # crossbow weapon classes and the explicit xboq/xbow ammunition pairing.
  h,types=read(p/'itemtypes.txt');tb={r['Code']:r for r in types}
  tb['xbow']['Equiv2']='bow';tb['xboq']['Equiv1']='bowq'
  write(p/'itemtypes.txt',h,types)
  h,mons=read(p/'monstats.txt');removed=[]
  for r in mons:
   if r['MonProp']=='death_nova_monprop' and (r['MonType']=='scarab' or r['BaseId'].startswith('scarab')):r['MonProp']='';removed.append(r['Id'])
  from endgame.labyrinth_balance import SOURCES,RESISTS
  mb={r['Id']:r for r in mons}
  extra={'maghda':'succubus4','chargingbovine':'hellbovine','skeletonking':'skeleton3','skeletonking_knights':'doomknight3','nakrul':'megademon1','nakrul2':'megademon1','nakrul3':'megademon1','belial':'diablo','belial_clone':'diablo'}
  for target,source in extra.items():
   if target in mb:
    for f in RESISTS:mb[target][f]=str(int(mb[source][f] or 0)+15)
  for r in mons:
   if r['MonProp']=='labprop2' and all(int(r[f] or 0)>=100 for f in RESISTS):
    for f in RESISTS:r[f]='75'
  for r in mons:
   if r['Id'].startswith('workshop_modifier_clone_'):
    donor=next((x for x in mons if x['*hcIdx']==r['Id'].removeprefix('workshop_modifier_clone_')),None)
    if donor and (donor['Id'] in extra or donor['MonProp']=='labprop2'):
     for f in RESISTS:r[f]=donor[f]
  # Catch any remaining blanket immunity Labyrinth rows, without touching unrelated bosses.
  for r in mons:
   if r['Id'].startswith('lab') and all(int(r[f] or 0)>=100 for f in RESISTS):
    donor=mb.get(SOURCES.get(r['Id'],r['BaseId']))
    for f in RESISTS:r[f]=str(min(95,int(donor[f] or 0)+15)) if donor is not None and donor is not r else '75'
  write(p/'monstats.txt',h,mons)
  h,props=read(p/'monprop.txt')
  for r in props:
   if r['Id'] in ('magdha_monprop','nakrul_monprop','nakrul2_monprop','nakrul3_monprop'):
    for i in range(1,7):
     if r.get(f'prop{i} (H)')=='aura' and r.get(f'par{i} (H)') in ('507','529'):
      for k in ('prop','par','min','max'):r[f'{k}{i} (H)']=''
  write(p/'monprop.txt',h,props)
  h,tcs=read(p/'treasureclassex.txt')
  for r in tcs:
   m=re.fullmatch(r'Ws League 1 ([012])(?: \([NH]\))?',r['Treasure Class'])
   if m:r['Prob1']='218';r['NoDrop']=str(4*[900,233,0][int(m[1])]+400-218)
  write(p/'treasureclassex.txt',h,tcs)
  audit[folder]={'charge_replacements':changed,'removed_beetle_novas':removed}
 for d in newdefs:
  record='{'+','.join(map(str,d))+'}'
  pattern=r'\{'+str(d[0])+r',[^{}\n]+\}'
  if re.search(pattern,text):text=re.sub(pattern,record,text)
  else:text=text.replace('\n};','\n'+record+',\n};',1)
 # Existing last record may omit its comma.
 text=re.sub(r'(\{[^{}\n]+\})(\n\{)',r'\1,\2',text)
 bindings.write_text(text)
 legacy=root/'workshop/combat/aura_bindings.h'
 if legacy!=bindings and legacy.exists():legacy.write_text(text)
 for rel in ['data/global/ui/layouts/buffhud/BuffHudhd.json']:
  p=root/rel;j=json.loads(p.read_text(encoding='utf-8-sig'));j['fields']['anchor']['x']=0.0;grid=next(c for c in j['children'] if c['name']=='BuffGrid');grid['fields']['rect']['x']=40;p.write_text(json.dumps(j,indent=2))
 p=root/'data/local/lng/strings/skills.json';rows=json.loads(p.read_text(encoding='utf-8-sig'));key='WorkshopCometDescription';r=next((x for x in rows if x['Key']==key),None)
 if r is None:
  highest=max(x['id'] for f in p.parent.glob('*.json') for x in json.loads(f.read_text(encoding='utf-8-sig')) if 'id' in x);r={'id':highest+1,'Key':key};rows.append(r)
 for locale in rows[0]:
  if locale not in ('id','Key'):r[locale]='Call down a comet at the target location.'
 p.write_text(json.dumps(rows,ensure_ascii=False,indent=2),encoding='utf8')
 (root/'workshop/DEC10-FIXES.json').write_text(json.dumps(audit,indent=2))
 from comet_tooltip import patch as patch_comet_tooltip
 patch_comet_tooltip(root)
 return audit

if __name__=='__main__':
 import sys
 print(json.dumps(install(sys.argv[1]),indent=2))
