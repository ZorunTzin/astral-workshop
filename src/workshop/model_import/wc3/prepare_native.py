from pathlib import Path
import sys,json
sys.path.insert(0,str(Path(__file__).resolve().parent))
from prepare_runtime import rows,encoded,REPO
SPECS={'NativeFrostNova':('Workshop WC3 Legacy Frost Nova','Poison Nova','frostnova','cold'), 'NativeCoil':('Workshop WC3 Death Coil','Bone Spear','bonespear','mag'), 'NativeImpale':('Workshop WC3 Impale','Bone Spear','bonespear',''), 'NativePoisonNova':('Workshop WC3 Death Poison Nova','Poison Nova','poisonnova','pois')}
# Short missile keys resolve directly to unfiltered, already installed HD effects.
# Migrate existing entries in place so saved skill and missile indices stay stable.
VISUALS={
 'NativeFrostNova':('workshop_wc3_native_frost_ring','winters_pulse','FrostMissile'),
 'NativeImpale':('workshop_wc3_native_impale','sc2_spines','ImpaleMissile'),
 'NativePoisonNova':('workshop_wc3_native_poison_ring','blightburst','PoisonMissile'),
}
def legacy(key):return 'workshop_wc3_native_'+key.lower()
def prepare(root,header=REPO/'src/workshop/wc3/native_bindings.h'):
 ids={}
 for pre in ('','base/'):
  folder=root/('data/global/excel/'+pre);sp=folder/'skills.txt'
  if not sp.exists():sp.parent.mkdir(parents=True,exist_ok=True);sp.write_bytes((REPO/('data/global/excel/'+pre+'skills.txt')).read_bytes())
  skills=rows(sp);missiles=rows(folder/'missiles.txt');by={x['skill']:x for x in skills};mb={x['Missile']:x for x in missiles}
  for constant,(name,donor,missile,element) in SPECS.items():
   old=by.get(name);sid=int(old['*Id']) if old else max(int(x['*Id']) for x in skills if x['*Id'].isdigit())+1
   row=by[donor].copy();row.update(skill=name,**{'*Id':str(sid)},charclass='',skilldesc='',reqlevel='1',mana='0',lvlmana='0',minmana='0',delay='',EType=element,EMin='12',EMax='20',ELev1='3',ELev2='3',ELev3='3',ELev4='3',ELev5='3',EDmgSymPerCalc='',DmgSymPerCalc='',aurastate='',auratargetstate='',auraevent1='',auraeventfunc1='',passivestate='')
   mn=VISUALS[constant][0] if constant in VISUALS else legacy(constant)
   row['srvmissilea']=row['cltmissilea']=mn
   if constant=='NativeFrostNova':row.update(ELen='50',ELevLen1='0',ELevLen2='0',ELevLen3='0')
   if constant=='NativeImpale':
    row.update(MinDam='15',MaxDam='25',MinLevDam1='3',MaxLevDam1='3',calc1='1',
               cltstfunc='',cltdofunc='',cltmissilea='',cltmissileb='',cltmissilec='',
               stsound='',ItemCltEffect='',ItemCastSound='')
   row={k:v for k,v in row.items() if k in skills[0]}
   if old:old.update(row)
   else:skills.append(row)
   mold=mb.get(mn) or mb.get(legacy(constant));mid=int(mold['*ID']) if mold else max(int(x['*ID']) for x in missiles if x['*ID'].isdigit())+1
   m=mb[missile].copy();m.update(Missile=mn,**{'*ID':str(mid)},Skill=name,Vel='12',MaxVel='12',Range='45')
   if constant=='NativeCoil':m.update(CelFile='BoneSpirit',CollideKill='1',pCltDoFunc='1',pSrvDoFunc='1')
   if constant in VISUALS:
    key=VISUALS[constant][2]
    if pre:assert ids[key]==mid
    ids[key]=mid
    m['ClientSend']='0'  # WC3 publishes each visual exactly once.
   if constant in ('NativeFrostNova','NativePoisonNova'):
    # The donor's -1000 braking stalls a speed-12 ring long before frame 45.
    m['Accel']='0'
   if constant=='NativeImpale':
    # Invisible damage carrier. Only the stationary ground spikes are published.
    m.update(pCltDoFunc='1',pCltHitFunc='',CltParam1='',CelFile='SpikeLeft',
             LoopAnim='',NumDirections='1',TravelSound='',HitSound='',ExplosionMissile='',
             CltSubMissile1='',CltHitSubMissile1='',ClientCol='0',Light='0')
    m['*client param1 desc']=''
   if mold:mold.update(m)
   else:missiles.append(m)
   if pre:assert ids[constant]==sid
   ids[constant]=sid
  sp.write_bytes(encoded(skills));(folder/'missiles.txt').write_bytes(encoded(missiles))
 regp=root/'data/hd/missiles/missiles.json';reg=json.loads(regp.read_text(encoding='utf-8-sig'))
 for key,(name,fx,_) in VISUALS.items():
  reg.pop(legacy(key),None)
  if key=='NativeImpale':
   reg[name]=fx
   continue
  # The source definitions still declare the vanilla name and vanilla dependencies.
  # Register a distinct WC3 definition that preloads the particle it really uses.
  template=Path('data/hd/missiles')/(fx+'.json')
  j=json.loads(((root if (root/template).is_file() else REPO)/template).read_bytes())
  j['name']=name
  particles=[{'path':c['filename']} for e in j['entities'] for c in e['components'] if c['type']=='VfxDefinitionComponent']
  assert particles
  j['dependencies']['particles']=particles
  (regp.parent/(name+'.json')).write_bytes(json.dumps(j,indent=2).encode())
  reg[name]=name
 reg[legacy('NativeCoil')]=reg['bonespirit']
 regp.write_bytes(json.dumps(reg,indent=2).encode())
 effects={'wc3_lich_test':'NativeFrostNova','wc3_lichking_test':'NativeFrostNova',
          'wc3_abomination_test':'NativePoisonNova','wc3_cryptlord_test':'NativeImpale'}
 for p in (root/'data/hd/character/enemy').glob('wc3_*_test.json'):
  # Preserve existing Death Coil preloads when refreshing an imported actor.
  if p.stem not in effects and p.stem!='wc3_deathknight_test':continue
  if p.stem=='wc3_deathknight_test' and 'workshop_wc3_native_preload' in p.read_text():continue
  fx=reg[VISUALS[effects[p.stem]][0]] if p.stem in effects else reg[legacy('NativeCoil')]
  files=['data/hd/missiles/'+fx+'.json']
  j=json.loads(p.read_text());deps=j['dependencies']['json'];cs=j['entities'][0]['components'];cs[:]=[c for c in cs if c.get('name')!='workshop_wc3_native_preload']
  deps[:]=[d for d in deps if d.get('path')!='data/hd/missiles/bone_spear.json']
  for f in files:
   if {'path':f} not in deps:deps.append({'path':f})
  cs.append({'type':'DefinitionPreloadComponent','name':'workshop_wc3_native_preload','missiles':[{'type':'UnitDefinitionListEntry','name':'native_'+str(i),'filename':f} for i,f in enumerate(files)],'overlays':[],'minions':[]});p.write_text(json.dumps(j,indent=2))
 header.write_text('#pragma once\nnamespace WC3 {\n'+''.join(f'constexpr int {k}={v};\n' for k,v in ids.items())+'}\n')
 print(ids)
if __name__=='__main__':prepare(Path(sys.argv[1]))
