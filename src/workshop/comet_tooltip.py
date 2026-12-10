from pathlib import Path
import csv,io,json

def patch(root):
 root=Path(root)
 for folder in ('data/global/excel','data/global/excel/base'):
  p=root/folder/'skilldesc.txt';raw=p.read_bytes();text=raw.decode('utf-8-sig');reader=csv.DictReader(io.StringIO(text),delimiter='\t');fields=reader.fieldnames;rows=list(reader)
  d=next(x for x in rows if x['skilldesc']=='comet')
  d.update({'descdam':'5','descmissile1':'cometfire','str short':'WorkshopCometDescription','str long':'WorkshopCometDescription'})
  def line(pre,i,kind,a,b='',ca='',cb=''):
   for key,val in zip(('line','texta','textb','calca','calcb'),(kind,a,b,ca,cb)):d[pre+key+str(i)]=val
  line('desc',1,'36','StrSkill3',ca='usmc',cb='256')
  line('desc',2,'75','StrSkill6',ca='enma',cb='exma')
  line('desc',3,'75','WorkshopCometGroundCold',ca='m1eo*25*3*(mael+100)/100/256',cb='m1ey*25*3*(mael+100)/100/256')
  line('dsc2',1,'36','StrSkillCastingDelaySingular','StrSkillCastingDelayPlural','25','25')
  line('dsc2',2,'36','StrSkillRadiusSingular','StrSkill18','ln12*2','3')
  line('dsc2',3,'36','StrSkillDurationSingular','StrSkill20','ln34','25')
  out=io.StringIO(newline='');w=csv.DictWriter(out,fieldnames=fields,delimiter='\t',lineterminator='\r\n');w.writeheader();w.writerows(rows);p.write_bytes(out.getvalue().encode('utf-8'))
 p=root/'data/local/lng/strings/skills.json';rows=json.loads(p.read_text(encoding='utf-8-sig'));key='WorkshopCometGroundCold';entry=next((x for x in rows if x['Key']==key),None)
 if entry is None:
  entry={k:v for k,v in rows[0].items()};entry['id']=max(int(x['id']) for f in p.parent.glob('*.json') for x in json.loads(f.read_text(encoding='utf-8-sig')) if 'id' in x)+1;entry['Key']=key;rows.append(entry)
 for lang in entry:
  if lang not in ('id','Key'):entry[lang]='Ground cold damage per second: '
 entry['deDE']='Kaelteschaden am Boden pro Sekunde: '
 p.write_text(json.dumps(rows,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
if __name__=='__main__':
 import sys
 patch(sys.argv[1])
