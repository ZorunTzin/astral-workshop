import os
from pathlib import Path
import sys,os,json,re
REPO=Path(__file__).resolve().parents[3];R=REPO/'build/sc2_ground';T=REPO/'build/ultralisk/tools';sys.path.insert(0,str(T/'d2rAI-toolkit'));os.environ['MODKIT_CASCLIB']=str(T/'casc-build/Release/CascLib.dll')
from modkit.casc import Storage
config=json.loads(Path(os.environ.get('SC2_IMPORT_CONFIG',str(Path(__file__).parent/'ground-config.json'))).read_text());inv=json.loads((R/'casc-inventory.json').read_text());s=Storage(r'B:\StarCraft II');manifest={}
for unit,c in config.items():
 model='mods/liberty.sc2mod/base.sc2assets/'+c['model'];raw=s.read(model.replace('/','\\'));p=R/'sc2'/c['model'];p.parent.mkdir(parents=True,exist_ok=True);p.write_bytes(raw)
 textures=set(m.decode('ascii').replace('\\','/').split('/')[-1].lower() for m in re.findall(rb'[A-Za-z0-9_\\/ .-]+\.dds',raw,re.I))
 files=[]
 for texture in sorted(textures):
  candidates=[n for n,_,avail in inv if avail and n.lower().replace('\\','/').endswith('/assets/textures/'+texture)]
  candidates.sort(key=lambda n:(not n.startswith('mods\\liberty.sc2mod\\'),n))
  if not candidates:print('MISSING TEXTURE',unit,texture);continue
  p=R/'sc2/assets/textures'/texture;p.parent.mkdir(parents=True,exist_ok=True);p.write_bytes(s.read(candidates[0]));files.append(texture)
 manifest[unit]={'model':model,'textures':files};print(unit,files)
s.close();(R/('buildings-extracted.json' if os.environ.get('SC2_IMPORT_CONFIG') else 'extracted.json')).write_text(json.dumps(manifest,indent=2))
