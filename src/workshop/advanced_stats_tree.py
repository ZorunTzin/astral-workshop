"""Idempotent targeted Omnislash and Advanced Stats UI integration."""
import copy,json,re
from pathlib import Path
from combat.port import read,write
HERE=Path(__file__).resolve().parent
CLEAR=('warp','Kick','SearchEnemyNear','AttackNoMana','stsuccessonly','tgtoverlay','finishing','prgchargestocast','prgchargesconsumed','ItemCheckStart')
def install(root):
 root=Path(root);assets=[]
 for folder in ('data/global/excel','data/global/excel/base'):
  p=root/folder/'skills.txt';head,rows=read(p);r=next(r for r in rows if r['*Id']=='275')
  delay=r['localdelay'];r.update({k:'' for k in CLEAR});r['weapsel']='0';assert r['localdelay']==delay
  write(p,head,rows);assets.append(str(p.relative_to(root)).replace('\\','/'))
 raw=(HERE/'integration/upstream/advancedstatspanelhd.json').read_text()
 base=json.loads(re.sub(r',\s*([}\]])',r'\1',raw))
 for controller in (False,True):
  layout=copy.deepcopy(base)
  if controller:layout['fields'].update(rect={'x':1182,'y':-583},anchor={'x':0.0,'y':0.397})
  children=layout['children'];by={c['name']:c for c in children}
  by['ListContainer']['fields']['rect'].update(y=610,height=833)
  by['ScrollBar']['fields']['rect'].update(y=610,height=783)
  by['ScrollBackground']['fields']['rect']['y']=600
  def text(name,caption,x,y,w,visible=True):
   children.append({'type':'TextBoxWidget','name':name,'fields':{'rect':{'x':x,'y':y,'width':w,'height':55},'text':caption,'visible':visible,'enabled':False,'style':{'fontColor':'$FontColorWhite','pointSize':'$SmallFontSize','alignment':{'h':'left','v':'center'},'options':{'lineWrap':False}}}})
  labels=['Cooldown Recovery','Trap Damage','Bleed Damage','Bleed Duration','Melee Splash Damage','Splash Radius (yards)']
  for row,label in enumerate(labels):
   y=195+row*65;text('AstralLabel_'+str(row),label,148,y,395)
   for pos in range(5):
    for digit in range(10):text(f'AstralDigit_{row}_{pos}_{digit}',str(digit),548+pos*23,y,23,False)
   if row<5:text('AstralPercent_'+str(row),'%',670,y,40)
   else:
    for digit in (0,1):text('AstralFraction_'+str(digit),'.5' if digit else '.0',663,y,55,False)
  rel='data/global/ui/layouts/'+('controller/' if controller else '')+'advancedstatspanelhd.json';p=root/rel;p.parent.mkdir(parents=True,exist_ok=True);p.write_text(json.dumps(layout,indent=2));assets.append(rel)
 manifest=root/'workshop/mythicals/sc2-assets.json';data=json.loads(manifest.read_text());manifest.write_text(json.dumps(sorted(set(data+assets)),indent=2))
 return assets
if __name__=='__main__':
 import sys
 install(sys.argv[1])
