"""Keep public branding separate from stable mod, save and localization identifiers."""
from pathlib import Path
import json,re

def load_layout(path):
 text=path.read_text(encoding='utf-8-sig')
 # Strip comments without touching quoted text (including URLs).
 text=re.sub(r'"(?:\\.|[^"\\])*"|/\*.*?\*/|//[^\r\n]*',lambda m:m[0] if m[0].startswith('"') else '',text,flags=re.S)
 text=re.sub(r'"(?:\\.|[^"\\])*"|,\s*(?=[}\]])',lambda m:m[0] if m[0].startswith('"') else '',text)
 return json.loads(text)

def install(root):
 root=Path(root);assets=[]
 def visit(node):
  if isinstance(node,list):
   for child in node:visit(child)
  elif isinstance(node,dict):
   if node.get('name') in ('ReimaginedText','AstralWorkshopText'):
    node['name']='AstralWorkshopText';node['type']='TextBoxWidget'
    fields=node.get('fields')
    if fields is not None:
     fields.pop('filename',None);fields['text']='Astral Workshop'
     fields.setdefault('rect',{}).update(width=478,height=90)
     fields['style']={'alignment':{'h':'center','v':'center'},'pointSize':40,'fontColor':'$FontColorGold','dropShadow':'$DefaultDropShadow'}
   if node.get('name') in ('D2RReimaginedModInfo','AstralWorkshopModInfo'):
    node['name']='AstralWorkshopModInfo'
    if 'fields' in node:
     node['fields']['text']='Astral Workshop'
     node['fields'].setdefault('rect',{})['width']=600
   for key,value in list(node.items()):
    if key=='text' and isinstance(value,str) and re.search('reimagined',value,re.I):
     node[key]=('astral-workshop-compendium.chattyactor2.chatgpt.site\n\nGuides, skills, items and patch notes\n\ngithub.com/ZorunTzin/astral-workshop\n\nDownloads and releases' if 'd2r-reimagined.com' in value else re.sub(r'(?:D2R )?Reimagined(?:[ -]?Workshop)?','Astral Workshop',value,flags=re.I))
    elif isinstance(value,(dict,list)):visit(value)
 for path in (root/'data/global/ui/layouts').rglob('*.json'):
  text=path.read_text(encoding='utf-8-sig')
  if not re.search('reimagined|AstralWorkshopText|AstralWorkshopModInfo',text,re.I):continue
  obj=load_layout(path);visit(obj);path.write_text(json.dumps(obj,ensure_ascii=False,indent=2)+'\n',encoding='utf8');assets.append(path.relative_to(root).as_posix())
 for path in (root/'data/local/lng/strings').glob('*.json'):
  rows=json.loads(path.read_text(encoding='utf-8-sig'));changed=False
  for row in rows:
   for key,value in row.items():
    if key not in ('Key','id') and isinstance(value,str) and re.search('reimagined',value,re.I):
     row[key]=re.sub(r'(?:D2R )?Reimagined(?:[ -]?Workshop)?','Astral Workshop',value,flags=re.I);changed=True
  if changed:path.write_text(json.dumps(rows,ensure_ascii=False,indent=2)+'\n',encoding='utf8');assets.append(path.relative_to(root).as_posix())
 return assets
if __name__=='__main__':
 import sys
 print(json.dumps(install(sys.argv[1]),indent=2))
