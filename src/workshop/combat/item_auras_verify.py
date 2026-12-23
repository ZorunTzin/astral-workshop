from pathlib import Path
import sys
from item_auras_data import read
root=Path(sys.argv[1]) if len(sys.argv)>1 else Path(__file__).resolve().parents[3]
for folder in ('data/global/excel','data/global/excel/base'):
 _,rows=read(root/folder/'properties.txt')
 aura=next(r for r in rows if r['code']=='aura');skill=next(r for r in rows if r['code']=='oskill')
 for key in skill:
  if key not in ('code','*Id','*Enabled','*Notes'):assert aura[key]==skill[key],key
 assert aura['*Id']=='125'
 _,words=read(root/folder/'runes.txt')
 day=next(r for r in words if r['*Rune Name']=='Daylight')
 assert day['itype1']=='orb' and day['T1Code4']=='aura' and day['T1Param4']=='Conviction'
 assert day['T1Min4']==day['T1Max4']=='4'
 _,skills=read(root/folder/'skills.txt')
 conviction=next(r for r in skills if r['skill']==day['T1Param4'])
 assert conviction['itypea1']=='mele' and conviction['itypea2']==day['itype1']
 assert conviction['srvdofunc']=='18' and conviction['rightskill']=='1'
print('PASS: both tables grant item auras as oskills. Daylight grants level 4 Conviction and passes its weapon filter.')
