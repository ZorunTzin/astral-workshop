import sys,bpy,json
from pathlib import Path
import numpy as np
from mathutils import Matrix
R=Path(r'B:\Github\reimagined-workshop\build\ultralisk')
sys.path.insert(0,str(R/'tools'));import m3studio;m3studio.register()
bpy.ops.wm.open_mainfile(filepath=str(R/'ultralisk.blend'))
arm=next(o for o in bpy.data.objects if o.type=='ARMATURE')
# Convert Blender Z-up to D2R Y-up; retain the SC2 rig and its bind poses.
C=Matrix(((12,0,0,0),(0,0,12,0),(0,-12,0,0),(0,0,0,1)));Ci=C.inverted()
bones=list(arm.data.bones);names=[b.name for b in bones];parents=[names.index(b.parent.name) if b.parent else -1 for b in bones]
bind=[C@arm.matrix_world@b.matrix_local@Ci for b in bones]
mesh=bpy.data.objects['Mesh'];me=mesh.data;me.calc_loop_triangles();me.calc_normals_split()
pos=[];nrm=[];uv=[];idx=[];weights=[];tris=[]
normal=(C@mesh.matrix_world).to_3x3().inverted().transposed()
for tr in me.loop_triangles:
 tri=[]
 for li in tr.loops:
  v=me.vertices[me.loops[li].vertex_index];tri.append(len(pos))
  pos.append(list(C@mesh.matrix_world@v.co));nrm.append(list((normal@me.loops[li].normal).normalized()));u=me.uv_layers.active.data[li].uv;uv.append([u.x,1-u.y])
  gs=sorted([(names.index(mesh.vertex_groups[g.group].name),g.weight) for g in v.groups if mesh.vertex_groups[g.group].name in names],key=lambda x:-x[1])[:4]
  while len(gs)<4:gs.append((0,0))
  idx.append([g[0] for g in gs]);w=[g[1] for g in gs];weights.append([x/sum(w) for x in w])
 tris.append(tri)
clips={}
groups={g.name:(g.frame_start,g.frame_end) for g in arm.m3_animation_groups}
print('GROUPS',groups)
for key,action in [('neutral','Stand'),('walk','Walk'),('attack1','Attack'),('attack2','Attack 01'),('death','Death')]:
 act=bpy.data.actions['Armature_'+action+'_full'];arm.animation_data.action=act
 start,end=groups.get(action,(max(0,int(act.frame_range[0])),int(act.frame_range[1])))
 # Reset channels absent from this action using the imported default pose.
 default=bpy.data.actions['Armature_DEFAULTS']
 for fc in default.fcurves:
  try:arm.path_resolve(fc.data_path)[fc.array_index]=fc.evaluate(0)
  except Exception:pass
 mats=[]
 for f in range(start,end+1):
  bpy.context.scene.frame_set(f)
  world=[C@arm.matrix_world@arm.pose.bones[n].matrix@Ci for n in names]
  local=[world[p].inverted()@world[i] if p>=0 else world[i] for i,p in enumerate(parents)]
  mats.append([np.array(m).tolist() for m in local])
 clips[key]={'times':[(f-start)/30 for f in range(start,end+1)],'matrices':mats}
np.savez_compressed(R/'ultralisk_mesh.npz',pos=pos,nrm=nrm,uv=uv,tris=tris,bone_idx=idx,weights=weights)
(R/'ultralisk_rig.json').write_text(json.dumps({'names':names,'parents':parents,'bind':[np.array(m).tolist() for m in bind],'clips':clips}))
print('EXPORTED',len(pos),len(tris),len(names),[(k,len(v['times'])) for k,v in clips.items()])
