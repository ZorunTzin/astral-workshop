"""Repair native Raven AI input and keep the item-only summon out of class-tree cells."""
from pathlib import Path
from combat.port import read,write

def install(root):
 root=Path(root);assets=[]
 for folder in ('data/global/excel','data/global/excel/base'):
  d=root/folder;h,skills=read(d/'skills.txt');by={r['skill']:r for r in skills}
  alpha=by['Shape Shifting'];raven=by['Workshop Wild Raven']
  assert alpha['*Id']=='224'
  # Restore the original, working Avatar Raven summon, retaining Alpha activation.
  raven['summon']='druidhawk'
  raven['maxlvl']='1000' # Internal owner-level mirror, never player-invested points.
  by['Summon Zerglings']['charclass']=''
  write(d/'skills.txt',h,skills)
  h,descs=read(d/'skilldesc.txt');zerg=next(r for r in descs if r['skilldesc']==by['Summon Zerglings']['skilldesc'])
  # Item-only skills use the generic icon atlas, never a playable class.
  # No class-tree position means it cannot replace or be learned as Spirit Wolf.
  zerg.update(SkillPage='0',SkillRow='0',SkillColumn='0',ListRow='0')
  write(d/'skilldesc.txt',h,descs)
  assets.extend(folder+'/'+n+'.txt' for n in ('skills','skilldesc','monstats'))
 import json
 p=root/'data/local/lng/strings/skills.json';rows=json.loads(p.read_text(encoding='utf-8-sig'))
 for row in rows:
  if row.get('Key')=='WorkshopDruid224Desc':
   for lang in row:
    if lang not in ('id','Key'):row[lang]='reserve mana to empower your minions and summon ravens'
 p.write_text(json.dumps(rows,ensure_ascii=False,indent=2),encoding='utf8')
 assets.append(p.relative_to(root).as_posix())
 return assets

if __name__=='__main__':
 import sys
 install(sys.argv[1])
