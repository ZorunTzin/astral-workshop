import os
import sys,bpy,json
from pathlib import Path
REPO=Path(__file__).resolve().parents[3];R=REPO/'build/sc2_ground'
config=json.loads(Path(os.environ.get('SC2_IMPORT_CONFIG',str(Path(__file__).parent/'ground-config.json'))).read_text())
sys.path.insert(0,str(REPO/'build/ultralisk/tools'));import m3studio;m3studio.register()
from m3studio.io_m3_import import Importer
unit=sys.argv[sys.argv.index('--')+1]
bpy.ops.object.select_all(action='SELECT');bpy.ops.object.delete(use_global=False)
Importer().m3_import(str(R/'sc2'/config[unit]['model']),opts=[True,True,True,False])
arm=next(o for o in bpy.data.objects if o.type=='ARMATURE')
report={'objects':[(o.name,o.type,len(o.data.vertices) if o.type=='MESH' else 0) for o in bpy.data.objects],'groups':[(g.name,g.frame_start,g.frame_end) for g in arm.m3_animation_groups],'actions':[a.name for a in bpy.data.actions],'bones':[b.name for b in arm.data.bones]}
print('INSPECT',unit,json.dumps(report))
(R/(unit+'-inspect.json')).write_text(json.dumps(report,indent=2))
bpy.ops.wm.save_as_mainfile(filepath=str(R/(unit+'.blend')))
