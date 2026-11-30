import sys,bpy
sys.path.insert(0,r'B:\Github\reimagined-workshop\build\ultralisk\tools')
import m3studio
m3studio.register()
bpy.ops.object.select_all(action='SELECT'); bpy.ops.object.delete(use_global=False)
from m3studio.io_m3_import import Importer
i=Importer(); i.m3_import(r'B:\Github\reimagined-workshop\build\ultralisk\sc2\assets\units\zerg\ultralisk\ultralisk.m3',opts=[True,True,True,False])
print('IMPORT_DONE',[(o.name,o.type) for o in bpy.data.objects]); print('ACTIONS',[(a.name) for a in bpy.data.actions])
bpy.ops.wm.save_as_mainfile(filepath=r'B:\Github\reimagined-workshop\build\ultralisk\ultralisk.blend')
