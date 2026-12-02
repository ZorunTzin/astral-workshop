"""Regression: native AI hit budget, class-tree cell uniqueness, item-only Zergling grant."""
from pathlib import Path
import sys,hashlib
from combat.port import read
from summon_identity import install
root=Path(sys.argv[1])
for folder in ('data/global/excel','data/global/excel/base'):
 d=root/folder
 skills={r['skill']:r for r in read(d/'skills.txt')[1]}
 descs={r['skilldesc']:r for r in read(d/'skilldesc.txt')[1]}
 monsters={r['Id']:r for r in read(d/'monstats.txt')[1]}
 wolf=skills['Summon Spirit Wolf'];zerg=skills['Summon Zerglings'];raven=skills['Workshop Wild Raven'];alpha=skills['Shape Shifting']
 assert wolf['*Id']=='227' and wolf['summon']==wolf['pettype']=='spiritwolf'
 assert monsters['spiritwolf']['MonStatsEx']=='spiritwolf'
 wd=descs[wolf['skilldesc']];zd=descs[zerg['skilldesc']]
 assert wd['IconCel']=='6' and wd['SkillPage']=='1'
 assert all(zd[k]=='0' for k in ('SkillPage','SkillRow','SkillColumn','ListRow')) and zd['IconCel']=='60'
 cell=tuple(wd[k] for k in ('SkillPage','SkillRow','SkillColumn'))
 occupants=[r['skill'] for r in skills.values() if r['charclass']=='dru' and r['skilldesc'] in descs and tuple(descs[r['skilldesc']][k] for k in ('SkillPage','SkillRow','SkillColumn'))==cell]
 assert occupants==['Summon Spirit Wolf'],occupants
 assert zerg['*Id']=='355' and zerg['summon']=='ws_sc2_zergling_pet' and zerg['pettype']=='ws_sc2_zerglings'
 grants=[]
 for table in ('uniqueitems','setitems'):
  for r in read(d/(table+'.txt'))[1]:
   for i in range(1,13 if table=='uniqueitems' else 10):
    if r.get('prop'+str(i)) in ('oskill','skill') and r.get('par'+str(i)) in ('355','Summon Zerglings'):grants.append((table,r['index']))
 assert grants==[('uniqueitems','WorkshopMythical94')],grants
 ai=skills[monsters[raven['summon']]['Skill1']];assert ai is skills['Raven']
 assert raven['summon']=='druidhawk' and monsters[raven['summon']]['SkillDamage']=='Raven'
 assert zerg['charclass']==''
 assert raven['srvdofunc']=='114' and int(ai['MinDam'])>0 and int(ai['MaxDam'])>0
 assert raven['monanim']=='xx'
 assert ai['calc3']==raven['calc3']=="ln56+stat('ravenhits'.accr)"
 for level in (1,5,20,25,40):
  for extra in (0,3,10):assert int(ai['Param5'])+(level-1)*int(ai['Param6'])+extra==5+extra
 assert monsters['druidhawk']['Skill1']=='Raven'
paths=[root/folder/(n+'.txt') for folder in ('data/global/excel','data/global/excel/base') for n in ('skills','skilldesc','monstats')]
before=[p.read_bytes() for p in paths];install(root);assert before==[p.read_bytes() for p in paths]
print('PASS: Alpha Raven AI has 5 + bonus hits at levels 1..40; Spirit Wolf owns its tree cell/icon/monster; Zerglings are granted only by The Overmind; generation is idempotent.')
