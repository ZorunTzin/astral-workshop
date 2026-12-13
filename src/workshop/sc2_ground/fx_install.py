"""Merge SC2 attack VFX into source/stage, or install with --install after tests."""
from pathlib import Path
import json,csv,io,sys,shutil,datetime,struct,copy
R=Path(__file__).resolve().parents[3];sys.path.insert(0,str(R/'build/ultralisk/tools/d2rAI-toolkit'));from hdkit.formats import model_lod_desc as lod,d2r_texture as texread
S=R/'build/sc2_fx/overlay';H=Path(__file__).parent
roots=[('installed',Path(r'B:\D2R\Diablo II Resurrected\Mods\ReimaginedWorkshop\ReimaginedWorkshop.mpq'))] if '--install' in sys.argv else [('repo',R),('stage',R/'build/workshop-clusters')]
backup=R/'archive/local/backups/sc2-fx'/datetime.datetime.now().strftime('%Y%m%d-%H%M%S');assets=json.loads((H/'fx-assets.json').read_text());records=json.loads((S/'sc2-model-records.json').read_text());particles=json.loads((S/'sc2-particles.json').read_text())
def readrows(p):return list(csv.DictReader(p.open(encoding='utf-8-sig'),delimiter='\t'))
def encode(rs):
 b=io.StringIO(newline='');w=csv.DictWriter(b,rs[0].keys(),delimiter='\t',lineterminator='\r\n');w.writeheader();w.writerows(rs);return b.getvalue().encode()
keys=['burrow','spines','shield','echo','thermal','plasma','phase','acid','fungal','storm_cloud','storm_bolt','bile','needle','hydra','cannon','detonation']+[f'beam_{chr(97+i)}' for i in range(20)]+['firewall']
idsfile=H/'fx-ids.json'
if idsfile.exists():
 ids=json.loads(idsfile.read_text())
 for key in keys:
  if key not in ids['missiles']:ids['missiles'][key]=max(ids['missiles'].values())+1
 idsfile.write_text(json.dumps(ids,indent=2))
else:
 start=max(int(x['*ID']) for x in readrows(R/'data/global/excel/missiles.txt') if x['*ID'].isdigit())+1;state=max(int(x['*ID']) for x in readrows(R/'data/global/excel/states.txt') if x['*ID'].isdigit())+1
 ids={'missiles':{k:start+i for i,k in enumerate(keys)},'shield_state':state};idsfile.write_text(json.dumps(ids,indent=2))
for label,root in roots:
 changes={x:(S/x).read_bytes() for x in assets}
 def load(rel):return json.loads((root/rel).read_text(encoding='utf-8-sig'))
 def jset(rel,obj):changes[rel]=json.dumps(obj,indent=2).encode()
 cache=load('data/hd/model_lod_desc.json');binary=(root/'data/hd/model_lod_desc.bin').read_bytes();binary=lod.add_own(binary,records)
 for k in records:cache[k]={'lods':2}
 changes['data/hd/model_lod_desc.bin']=binary;jset('data/hd/model_lod_desc.json',cache)
 tex=load('data/hd/texture_desc_cache.json')
 for rel in [x for x in assets if x.endswith('.texture')]:
  fmt,w,h,mips=texread.read_texture(S/rel);tex=[x for x in tex if x['filename']!=rel];tex.append({'filename':rel,'treatAsDecal':False,'type':2,'width':w,'height':h,'depth':1,'levels':len(mips),'format':fmt,'layoutType':0,'layoutData':0,'thumbnailMip':0,'thumbnailBase64':''})
 jset('data/hd/texture_desc_cache.json',tex)
 reg=load('data/hd/missiles/missiles.json')
 for key in keys:
  native={'bile':'fireball','needle':'spike_fiend_missle','acid':'sand_maggot_goo_spit','storm_bolt':'lightning_strike','hydra':'workshop_sc_hydra','storm_cloud':'sc2_storm_area','cannon':'sc2_cannon','fungal':'poison_sparks','detonation':'exp_arrow_explode','firewall':'ground_fire_big'}
  reg['workshop_sc_'+key]=native.get(key,'sc2_'+key)
  reg['sc_2_'+key]=reg['workshop_sc_'+key]
 jset('data/hd/missiles/missiles.json',reg)
 for pre in ['','base/']:
  folder='data/global/excel/'+pre;rows=readrows(root/(folder+'missiles.txt'));by={x['Missile']:x for x in rows}
  for key,cid in ids['missiles'].items():
   name='workshop_sc_'+key;basic=key in ['plasma','phase','acid','needle','hydra','cannon'];donor='firewall' if key=='firewall' else 'explodingarrowexp' if key=='detonation' else 'poisonexplosioncloud' if key=='fungal' else 'shock field on ground' if key=='storm_cloud' else 'fireball' if key=='bile' else 'goospit1' if key=='acid' else 'spike1' if basic else 'workshop_modifier_arenamarker';row=by[donor].copy()
   row.update(Missile=name,**{'*ID':str(cid)},Skill='',pSrvDoFunc='1',pSrvHitFunc='',pSrvDmgFunc='',pCltDoFunc='4' if key=='fungal' else '1',pCltHitFunc='',Vel='16' if basic else '8' if key in ['echo','bile'] else '0',MaxVel='16' if basic else '8' if key in ['echo','bile'] else '0',Range='100' if key=='storm_cloud' else '75' if basic or key in ['echo','bile','fungal'] else '110',LevRange='0',VelLev='0',ClientSend='0' if not basic else '1',CollideType='3' if basic else '0',CollideKill='1' if basic else '0',ClientCol='1' if basic else '0',Explosion='0',SrcDamage='128' if basic else '0',EType='',EMin='0',EMax='0',MinDamage='0',MaxDamage='0',AlwaysExplode='0',TravelSound='',HitSound='')
   if key=='acid':row.update(EType='pois',EMin='4',EMax='8',ELen='75',HitShift='8')
   for k in row:
    if k.startswith(('SubMissile','HitSubMissile','CltSubMissile','CltHitSubMissile','ExplosionMissile')):row[k]=''
   if key=='fungal':row.update(CltSubMissile1='poisonpuff',CltParam1='4',CltParam2='3',CltParam3='9')
   if key.startswith('beam_'):row.update(NumDirections='32',Vel='1',MaxVel='1',Light='0',Collision='0')
   if key=='firewall':row.update(Range='50',Light='5',Red='255',Green='100',Blue='20')
   if key=='echo':row.update(NumDirections='32',Vel='10',MaxVel='10')
   if key in ('plasma','phase','cannon'):row.update(Vel='21',MaxVel='21')
   if key=='detonation':row.update(Range='20',Light='5',Red='255',Green='150',Blue='40')
   row={k:v for k,v in row.items() if k in rows[0]}
   if name in by:assert by[name]['*ID']==str(cid);by[name].update(row)
   else:
    old=next((x for x in rows if x['*ID']==str(cid)),None)
    if old is not None:assert old['Missile']=='sc2_'+key;old.update(row)
    else:rows.append(row)
  changes[folder+'missiles.txt']=encode(rows)
  skills=readrows(root/(folder+'skills.txt'));template=next(x for x in skills if x['skill']=='Workshop Assassin Spikes Visual Cast')
  ids.setdefault('skills',{})
  for key in ['fungal','storm_cloud']:
   name='Workshop SC '+key+' Visual';existing=next((x for x in skills if x['skill']==name),None)
   if key not in ids['skills']:ids['skills'][key]=int(existing['*Id']) if existing else max(int(x['*Id']) for x in skills if x['*Id'].isdigit())+1
   row=template.copy();row.update(skill=name,**{'*Id':str(ids['skills'][key])},srvmissile='workshop_sc_'+key,cltmissile='workshop_sc_'+key)
   if existing:existing.update(row)
   else:skills.append(row)
  changes[folder+'skills.txt']=encode(skills)

  rows=readrows(root/(folder+'monstats.txt'))
  bolts={'queen':'needle','locust':'needle','hydralisk':'hydra','roach':'acid','adept':'phase','stalker':'phase','sentry':'plasma','immortal':'cannon'}
  for row in rows:
   unit=row['Id'].removesuffix('_test')
   if unit in bolts:row['MissA1']='';row['MissA2']='workshop_sc_'+bolts[unit]
   if unit in ['archon','ravager','colossus','disruptor','hightemplar','infestor','lurker','swarmhost']:row['MissA1']=row['MissA2']=''
  changes[folder+'monstats.txt']=encode(rows)
  rows=readrows(root/(folder+'states.txt'))
  if 'ultra_speed_state' not in ids:ids['ultra_speed_state']=max(int(x['*ID']) for x in rows if x['*ID'].isdigit())+1
  speed=next((x for x in rows if x['*ID']==str(ids['ultra_speed_state'])),None)
  if speed is None:speed={k:'' for k in rows[0]};rows.append(speed)
  speed.update(state='workshop_sc_ultra_speed',**{'*ID':str(ids['ultra_speed_state']),'*eol':'0'})
  name='workshop_sc_guardian_shield';row=next((x for x in rows if x['*ID']==str(ids['shield_state'])),None)
  if row is None:assert not any(x['*ID']==str(ids['shield_state']) for x in rows);row={k:'' for k in rows[0]};rows.append(row)
  row.update(state=name,**{'*ID':str(ids['shield_state']),'*eol':'0'},aura='1',overlay1='');changes[folder+'states.txt']=encode(rows)
  rows=readrows(root/(folder+'overlay.txt'));row=next((x for x in rows if x['overlay'] in [name,'sc2_guardian_shield']),None)
  if row is None:row=next(x for x in rows if x['overlay']=='aura_fanatic').copy();row['*ID']=str(max(int(x['*ID']) for x in rows if x['*ID'].isdigit())+1);rows.append(row)
  row.update(overlay=name,Filename=name,Character='common');changes[folder+'overlay.txt']=encode(rows)
 # Explicit HD preloads: native actors declare their missile/overlay definitions before casting.
 for unit in ['ultralisk','zergling','baneling','hydralisk','roach']+list(json.loads((R/'src/workshop/model_import/ground-config.json').read_text())):
  path=f'data/hd/character/enemy/{unit}_test.json';j=load(path)
  j['dependencies']['json']=[d for d in j['dependencies']['json'] if d.get('path')!='data/hd/missiles/firewall.json']
  files=sorted(set('data/hd/missiles/'+reg['workshop_sc_'+k]+'.json' for k in keys))
  overlay='data/hd/overlays/common/workshop_sc_guardian_shield.json'
  for f in files+[overlay]:
   if {'path':f} not in j['dependencies']['json']:j['dependencies']['json'].append({'path':f})
  components=j['entities'][0]['components'];components[:]=[c for c in components if c['type']!='DefinitionPreloadComponent']
  components.append({'type':'DefinitionPreloadComponent','name':'workshop_sc_preload','missiles':[{'type':'UnitDefinitionListEntry','name':'projectile_'+str(i),'filename':f} for i,f in enumerate(files)],'overlays':[{'type':'OverlayDefinitionListEntry','name':'guardian_bubble','filename':overlay}],'minions':[]})
  jset(path,j)
 # Bind persistent shapes directly to the actor: no drifting ground markers.
 for unit,key in [('sentry','sentry_core'),('archon','archon'),('swarmhost_burrowed','burrow'),('lurker_burrowed','burrow')]:
  path=f'data/hd/character/enemy/{unit}_test.json';j=json.loads(changes[path]) if path in changes else load(path);fx=json.loads((S/f'data/hd/missiles/sc2_{key}.json').read_text())
  for typ in ['particles','models','textures']:
   for d in fx['dependencies'][typ]:
    if d not in j['dependencies'][typ]:j['dependencies'][typ].append(d)
  entity=fx['entities'][1];entity['name']='sc2_permanent_'+key;j['entities']=[e for e in j['entities'] if e['name']!=entity['name']]+[entity];jset(path,j)
 # Proven native Fanaticism entity, directly attached as for workshop goblins.
 fx=json.loads((S/'data/hd/overlays/common/workshop_sc_guardian_shield.json').read_text())
 jset('data/hd/overlays/common/workshop_sc_guardian_shield.json',fx)
 path='data/hd/character/enemy/sentry_test.json';j=json.loads(changes[path])
 for typ in ['particles','models','textures']:
  for d in fx['dependencies'][typ]:
   if d not in j['dependencies'][typ]:j['dependencies'][typ].append(d)
 j['entities']=[e for e in j['entities'] if e['name']!='sc2_native_fanatic']+copy.deepcopy(fx['entities']);jset(path,j)
 changes['data/global/overlays/workshop_sc_guardian_shield.dcc']=(R/'src/workshop/goblins/glow_source/aurafanatic.dcc').read_bytes()
 for rel,data in changes.items():
  p=root/rel
  if p.exists() and p.read_bytes()==data:continue
  if p.exists():b=backup/label/rel;b.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(p,b)
  p.parent.mkdir(parents=True,exist_ok=True);p.write_bytes(data)
 print('Updated',label,len(changes),'files')
(H/'fx-deploy-assets.json').write_text(json.dumps(sorted(changes),indent=2))
idsfile.write_text(json.dumps(ids,indent=2))
(H/'visual_bindings.h').write_text(''.join('inline constexpr int '+k+'VisualSkill='+str(v)+';\n' for k,v in ids['skills'].items()))
(H/'fx_bindings.h').write_text('namespace FX {\n'+''.join('inline constexpr int '+k+'='+str(v)+';\n' for k,v in ids['missiles'].items())+'inline constexpr int ShieldState='+str(ids['shield_state'])+';\ninline constexpr int UltraliskSpeedState='+str(ids['ultra_speed_state'])+';\n}\n')
print('Backup',backup)

