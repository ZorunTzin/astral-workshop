"""Final curse hardpoint limits and native corpse-explosion damage."""
from pathlib import Path
import json,re
from combat.port import read,write
CURSES={66,71,72,76,77,81,82,86,87,91}
EXPLOSIONS={'FMMP Pestfluch Explosion':10,'FMMP Virus Explosion':10,'FMMP Attract Explosion':40}
def install(root):
 root=Path(root);assets=[]
 for folder in ('data/global/excel','data/global/excel/base'):
  path=root/folder;head,rows=read(path/'skills.txt')
  for row in rows:
   if row['*Id'].isdigit() and int(row['*Id']) in CURSES:row['maxlvl']='25'
   if row['skill'] in EXPLOSIONS:
    row['Param1']=row['Param2']=str(EXPLOSIONS[row['skill']])
  write(path/'skills.txt',head,rows);assets.append(folder+'/skills.txt')
  head,rows=read(path/'skilldesc.txt')
  row=next(row for row in rows if row['skilldesc']=='attract')
  row['desccalca3']="(40*(100+8*(skill('Corpse Field'.blvl)+skill('Decrepify'.blvl)+skill('Terror'.blvl))))/100"
  write(path/'skilldesc.txt',head,rows);assets.append(folder+'/skilldesc.txt')
 path=root/'data/local/lng/strings/skills.json';rows=json.loads(path.read_text(encoding='utf-8-sig'))
 for row in rows:
  if row['Key'] not in ('skillld66','skillld77'):continue
  previous='20' if row['Key']=='skillld66' else '33'
  for lang,value in row.items():
   if lang not in ('Key','id') and isinstance(value,str):
    row[lang]=re.sub(r'(?<![0-9])'+previous+r'(?=\s*[%％])','10',value)
 write_text=json.dumps(rows,ensure_ascii=False,indent=2)+'\n';path.write_text(write_text,encoding='utf8');assets.append('data/local/lng/strings/skills.json')
 return assets
if __name__=='__main__':
 import sys
 print(json.dumps(install(sys.argv[1]),indent=2))
