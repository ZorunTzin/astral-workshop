"""Four SC2 Mythicals; stable append-only item/skill/monster identities."""
from pathlib import Path
import json,copy,shutil
from combat.port import read,write
HERE=Path(__file__).parent
TEXTS=["Gain Flat Magic damage to attacks equal to 100% of your maximum mana","Every 4 seconds without taking damage, gain a shield which absorbs 50% of your maximum mana","+1 Maximum Summons","Count every kill made with this weapon\nEvery 500 kills grant 10% enhanced damage, 1% lifesteal and 1% attackspeed"]
def e(p,a,b=None,par=''):return [p,str(par),str(a),str(a if b is None else b)]
ITEMS=[('Psionic Blade','psionic-blade','weapons','7cr',3,[e('dmg%',180,240),e('swing2',30,40),e('mana',200,300),e('mana%',20,30),e('enr',35,50),e('manasteal',5,8),e('allskills',2)]),('Shield of Aiur','shield-of-aiur','armor','uit',3,[e('ac%',180,240),e('mana',200,300),e('mana%',20,30),e('enr',30,40),e('block2',30),e('block',15,20),e('res-all',30,40),e('allskills',2)]),('The Overmind','the-overmind','armor','buc',2,[e('ac',250,350),e('ws-pet-count',1),e('ws-pet-damage',35,50),e('ws-pet-speed',20,30),e('ws-pet-life',50,75),e('allskills',2),e('res-all',25,35),e('hp',100,150)]),("Kerrigan's Claw",'kerrigans-claw','weapons','7cr',3,[e('dmg%',250,350),e('dmg-norm',100,150),e('swing2',30,40),e('lifesteal',8,12),e('att%',100,150),e('deadly',20,30),e('all-stats',25,40)])]
def install(root):
 root=Path(root);out=root/'workshop/mythicals';out.mkdir(parents=True,exist_ok=True);assets=[];labels={};catalog_path=out/'catalog.json'
 catalog=json.loads((catalog_path if catalog_path.exists() else HERE/'catalog.json').read_text())
 for pre in ('','base/'):
  folder=root/('data/global/excel/'+pre);tabs={n:read(folder/(n+'.txt')) for n in ('itemstatcost','properties','itemtypes','uniqueitems','weapons','armor','skills','skilldesc','monstats','pettype','states','treasureclassex','superuniques')}
  def up(table,key,value,donor=None):
   h,rs=tabs[table];r=next((r for r in rs if r[key]==value),None)
   if r is None:r=copy.deepcopy(donor) if donor else {k:'' for k in h};r[key]=value;rs.append(r)
   return r
  # Obsolete time-of-day AR stat keeps its existing 22 saved bits; never alter saved widths.
  sh,stats=tabs['itemstatcost'];counter=next(r for r in stats if r['*ID']=='299');assert counter['Stat'] in ('item_tohit_undead_bytime','ws_sc2_weapon_kills') and counter['Save Bits']=='22'
  if counter['Stat']=='item_tohit_undead_bytime':
   for f in folder.glob('*.txt'):
    if f.stem not in ('itemstatcost','properties'):assert 'att-und/time' not in f.read_text(encoding='utf-8-sig'),f
  counter.update(Stat='ws_sc2_weapon_kills',op='',**{'op stat1':'','descfunc':'0','descval':'1','descstrpos':'WsSC2Kills','descstrneg':'WsSC2Kills','descpriority':'185','Encode':'0','Signed':'0'})
  prop=up('properties','code','ws-sc2-kills');prop.update(func1='1',stat1='ws_sc2_weapon_kills',**{'*Enabled':'1','*eol':'0'})
  if not prop.get('*Id'):prop['*Id']=str(max(int(r['*Id']) for r in tabs['properties'][1] if r['*Id'].isdigit())+1)
  old=next(r for r in tabs['properties'][1] if r['code']=='att-und/time');old['stat1']='ws_sc2_weapon_kills'
  state=up('states','state','ws_sc2_items');
  if not state.get('*ID'):state['*ID']=str(max(int(r['*ID']) for r in tabs['states'][1] if r['*ID'].isdigit())+1)
  state.update(aura='1',damblue='1',**{'*eol':'0'})
  mons=tabs['monstats'][1];pet=up('monstats','Id','ws_sc2_zergling_pet',next(r for r in mons if r['Id']=='spiritwolf'))
  if not pet.get('NameStr')=='WsSC2Zergling':pet['*hcIdx']=str(max(int(r['*hcIdx']) for r in mons if r['*hcIdx'].isdigit())+1)
  pet.update(NameStr='WsSC2Zergling',BaseId='ws_sc2_zergling_pet',MonStatsEx=next(r for r in mons if r['Id']=='zergling_test')['MonStatsEx'],Velocity='12',Run='18',killable='0',Align='1',noRatio='1',Rarity='0',MonSound='',MonProp='',MonPropN='',MonPropH='')
  for k in list(pet):
   if k.startswith(('TreasureClass','Exp','Skill','Sk','Miss','El')):pet[k]=''
  for suffix in ('','(N)','(H)'):
   pet.update({k+suffix:v for k,v in [('MinHP' if suffix else 'minHP','1000'),('MaxHP' if suffix else 'maxHP','1000'),('A1MinD','0'),('A1MaxD','0'),('A1TH','10000')]})
  pt=up('pettype','pet type','ws_sc2_zerglings',next(r for r in tabs['pettype'][1] if r['pet type']=='spiritwolf'));pt.update(**{'pet type':'ws_sc2_zerglings','name':'WsSC2Zergling','icontype':'2','baseicon':'ws_sc2_zergling'})
  if '*ID' in pt:pt['*ID']=str(next(i for i,r in enumerate(tabs['pettype'][1]) if r is pt))
  skills=tabs['skills'][1]
  # Oskills have a nine-bit saved skill ID. Reuse the unreferenced native placeholder.
  sk=next(r for r in skills if r['*Id']=='355')
  assert sk['skill'] in ('ShamanFireEx','Summon Zerglings')
  for f in folder.glob('*.txt'):
   if f.stem!='skills':assert 'ShamanFireEx' not in f.read_text(encoding='utf-8-sig'),f
  for r in skills:
   if r is not sk and r['skill']=='Summon Zerglings':r.update(skill='Ws Reserved SC2 Summon',skilldesc='',InGame='0')
  sk.clear();sk.update(copy.deepcopy(next(r for r in skills if r['skill']=='Summon Spirit Wolf')));sk.update(skill='Summon Zerglings',**{'*Id':'355'})
  sk.update(charclass='',skilldesc='ws_sc2_zerglings',summon=pet['Id'],pettype='ws_sc2_zerglings',petmax="9+stat('ws_pet_count'.accr)",summode='NU',srvdofunc='119',srvstfunc='',reqlevel='1',reqskill1='',reqskill2='',reqskill3='',maxlvl='1',mana='25',minmana='25',lvlmana='0',localdelay='1500',globaldelay='0',calc1='0',calc2='ulvl',calc3='0',calc4='0',InTown='0')
  for k in list(sk):
   if k.startswith(('passivestat','passivecalc','aurastat','EMin','EMax','ELen','EDmg')) or k in ('EType','calc5','calc6'):sk[k]=''
  for i,(stat,calc) in enumerate([('mindamage','3000'),('maxdamage','3000'),('damagepercent',"stat('ws_pet_damage'.accr)"),('attackrate',"150+stat('ws_pet_speed'.accr)"),('velocitypercent',"100+stat('ws_pet_speed'.accr)"),('maxhp',"1000*256*(100+stat('ws_pet_life'.accr))/100")],1):sk['passivestat'+str(i)]=stat;sk['passivecalc'+str(i)]=calc
  desc=up('skilldesc','skilldesc','ws_sc2_zerglings',next(r for r in tabs['skilldesc'][1] if r['skilldesc']=='summon spirit wolf'));desc.update(**{'SkillPage':'0','SkillRow':'0','SkillColumn':'0','ListRow':'0','IconCel':'60','str name':'WsSC2SummonName','str short':'WsSC2SummonDesc','str long':'WsSC2SummonDesc','str alt':'WsSC2SummonName'})
  for k in list(desc):
   if k.startswith(('descline','desctext','desccalc','dsc2','dsc3')):desc[k]=''
  for i,(name,slug,table,base,height,normal) in enumerate(ITEMS):
   ordinal=92+i;key='WorkshopMythical'+str(ordinal);code='Y'+str(ordinal);h,rows=tabs[table];donor=next(r for r in rows if r['code']==base);b=up(table,'code',code,donor)
   typ=up('itemtypes','Code','ym'+str(ordinal),next(r for r in tabs['itemtypes'][1] if r['Code']==donor['type']));typ.update(ItemType=name,Equiv1=donor['type'],Equiv2='myth',TreasureClass='0',Rarity='0',VarInvGfx='0')
   b.update(name=key+'Base',namestr=key+'Base',normcode='',ubercode='',ultracode=code,type=typ['Code'],spawnable='0',rarity='0',unique='1',level='90',levelreq='90',reqstr='100',invwidth='2',invheight=str(height),uniqueinvfile='',setinvfile='',**{'gamble cost':'0','magic lvl':'0','auto prefix':'','NightmareUpgrade':'xxx','HellUpgrade':'xxx','PermStoreItem':'0'})
   if table=='weapons':b.update(mindam='40',maxdam='65',reqdex='100')
   for k in b:
    if k.endswith(('Min','Max','MagicMin','MagicMax')):b[k]='0'
   u=up('uniqueitems','index',key)
   if not u.get('*ID'):u['*ID']=str(max(int(r['*ID']) for r in tabs['uniqueitems'][1] if r['*ID'].isdigit())+1)
   u.update(version='100',spawnable='1',rarity='1',nolimit='1',lvl='1',code=code,**{'lvl req':'90','*ItemName':name,'cost mult':'12','cost add':'100000','disableChronicle':'0','*eol':'0'})
   effects=[e('ws-mythical-power',1,par=46+i),*normal]
   if i==2:effects.append(e('oskill',1,par=sk['skill']))
   effects.append(e('droponly',1))
   for j,ef in enumerate(effects,1):u.update({a+str(j):v for a,v in zip(('prop','par','min','max'),ef)})
   if not pre:catalog=[r for r in catalog if r['id']!=ordinal];catalog.append(dict(id=ordinal,uniqueId=int(u['*ID']),key=key,code=code,name=name,base=base,source='Original SC2-inspired Workshop design',properties=effects,adaptations=[TEXTS[i]]))
   labels[key]='\u00ffc;'+name+'\u00ffc4';labels[key+'Base']='Mythical '+('Phase Blade' if table=='weapons' else 'Monarch' if i==1 else 'Buckler')
  # Extend the existing last pool group; do not reorder TC rows (native bindings remain valid).
  tc=tabs['treasureclassex'][1];top=next(r for r in tc if r['Treasure Class']=='Ws Mythical Pool');g=next(r for r in tc if r['Treasure Class']==top['Item7'])
  for i in range(4):g['Item'+str(5+i)]='WorkshopMythical'+str(92+i);g['Prob'+str(5+i)]='1'
  top['Prob7']='8'
  test_name='Ws SC2 Mythical Test Corpsefire'
  test=up('treasureclassex','Treasure Class',test_name)
  test.update({k:'' for k in tabs['treasureclassex'][0]});test.update({'Treasure Class':test_name,'Picks':'-4','NoDrop':'0','Unique':'1024','*eol':'0'})
  for i in range(4):test['Item'+str(i+1)]='WorkshopMythical'+str(92+i);test['Prob'+str(i+1)]='1'
  enabled=json.loads((HERE/'sc2-test-drops.json').read_text()).get('enabled',False)
  corpse=next(r for r in tabs['superuniques'][1] if r['Superunique']=='Corpsefire')
  for field in [k for k in corpse if k.startswith('TC')]:
   if enabled:corpse[field]=test_name
   elif corpse[field]==test_name:
    originals={r['Treasure Class'].removeprefix('Ws Mythical Test Original '):r['Item1'] for r in tc if r['Treasure Class'].startswith('Ws Mythical Test Original ')}
    # Empty original Desecrated slots were also overridden by the test. Restore
    # their ordinary difficulty fallback when no saved dedicated route exists.
    corpse[field]=originals.get(field,originals[field.replace(' Desecrated','')])

  for n,(h,rows) in tabs.items():
   for row in rows:
    for key in list(row):
     if key not in h:del row[key]
  for n,(h,rows) in tabs.items():write(folder/(n+'.txt'),h,rows);assets.append(str((folder/(n+'.txt')).relative_to(root)).replace('\\','/'))
 catalog_path.write_text(json.dumps(catalog,indent=2,ensure_ascii=False))
 bindings=f'constexpr int ItemState={state["*ID"]},ZerglingSkill={sk["*Id"]},ZerglingClass={pet["*hcIdx"]},KillProperty={next(i for i,r in enumerate(x for x in tabs["properties"][1] if x["code"] and x["code"]!="Expansion") if r["code"]=="ws-sc2-kills")};\n'
 (out/'sc2_bindings.h').write_text(bindings)
 labels.update(WsSC2Kills='Kills with this weapon',WsSC2Zergling='Zergling',WsSC2SummonName='Summon Zerglings',WsSC2SummonDesc='Summons 9 Zerglings + Maximum Summons bonuses.\nInvulnerable. Duration: 30 seconds.\nCooldown: 60 seconds. Physical damage: 3000.\nBenefits from minion bonuses.')
 labels.update(WorkshopPetlife='\u00ffc3Minion Maximum Life (%)',WorkshopPetdamage='\u00ffc3Minion Damage (%)',WorkshopPetspeed='\u00ffc3Minion Attack and Movement Speed (%)',WorkshopPetcount='\u00ffc4Maximum Summons')
 p=root/'data/local/lng/strings/item-names.json';ss=json.loads(p.read_text(encoding='utf-8-sig'));last=max(r['id'] for f in p.parent.glob('*.json') for r in json.loads(f.read_text(encoding='utf-8-sig')) if 'id' in r)
 for key,text in labels.items():
  r=next((r for r in ss if r['Key']==key),None)
  if r is None:last+=1;r={'id':last,'Key':key};ss.append(r)
  for lang in ss[0]:
   if lang not in ('id','Key'):r[lang]=text
 p.write_text(json.dumps(ss,indent=2,ensure_ascii=False),encoding='utf-8');assets.append(str(p.relative_to(root)).replace('\\','/'))
 mappings={f:{k:v for r in json.loads((root/f'data/hd/items/{f}.json').read_text(encoding='utf-8-sig')) for k,v in r.items()} for f in ('items','uniques')}
 for i,(name,slug,table,base,height,normal) in enumerate(ITEMS):
  asset='sc2/workshopmythical'+str(92+i);kind='weapon' if table=='weapons' else 'armor'
  for suffix in ('.sprite','.lowend.sprite'):
   rel=f'data/hd/global/ui/items/{kind}/{asset}{suffix}';p=root/rel;p.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(HERE.parent/'sc2_leagues/item-art'/(slug+suffix),p);assets.append(rel)
  model=HERE/'poe-models'/((base if (HERE/'poe-models'/(base+'.json')).exists() else 'ush')+'.json');rel=f'data/hd/items/{kind}/{asset}.json';p=root/rel;p.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(model,p);assets.append(rel)
  mappings['items']['Y'+str(92+i)]={'asset':asset};mappings['uniques']['workshopmythical'+str(92+i)]=dict.fromkeys(('normal','uber','ultra'),asset)
 for f,m in mappings.items():
  rel=f'data/hd/items/{f}.json';(root/rel).write_text(json.dumps([{k:v} for k,v in m.items()],indent=2));assets.append(rel)
 p=root/'data/hd/character/monsters.json';m=json.loads(p.read_text());m['ws_sc2_zergling_pet']=m['zergling_test'];p.write_text(json.dumps(m,indent=2));assets.append(str(p.relative_to(root)).replace('\\','/'))
 # Shared equipped/dropped models must not contain unconditionally playing loot beams.
 from mythicals.sc2_icons import install as install_icons
 assets.extend(install_icons(root))
 (out/'sc2-assets.json').write_text(json.dumps(assets,indent=2))
 p=out/'assets.json';p.write_text(json.dumps(sorted(set(json.loads(p.read_text())+assets)),indent=2))
 return assets
