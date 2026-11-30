from pathlib import Path
import sys,os,json
REPO=Path(__file__).resolve().parents[3];R=REPO/'build/zerg';T=REPO/'build/ultralisk/tools'
sys.path.insert(0,str(T/'d2rAI-toolkit'));os.environ['MODKIT_CASCLIB']=str(T/'casc-build/Release/CascLib.dll')
from modkit.casc import Storage
s=Storage(r'B:\StarCraft II');manifest=[]
for unit in ['zergling','baneling','hydralisk','roach']:
 for rel in ['assets/units/zerg/'+unit+'/'+unit+'.m3','assets/units/zerg/'+unit+'death/'+unit+'death.m3']+['assets/textures/'+unit+'_'+kind+'.dds' for kind in ['diffuse','normal','specular','emissive']]:
  source='mods/liberty.sc2mod/base.sc2assets/'+rel
  try: data=s.read(source.replace('/','\\'))
  except FileNotFoundError:
   if 'emissive' in rel:continue
   raise
  out=R/'sc2'/rel;out.parent.mkdir(parents=True,exist_ok=True);out.write_bytes(data);manifest.append({'source':source,'output':str(out)})
s.close();(R/'extracted.json').write_text(json.dumps(manifest,indent=2));print('Extracted',len(manifest),'source assets')
