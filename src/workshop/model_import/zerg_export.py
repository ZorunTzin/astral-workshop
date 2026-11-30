import sys,bpy,json,math
from pathlib import Path
import numpy as np
from mathutils import Matrix
REPO=Path(__file__).resolve().parents[3];R=REPO/'build/zerg'
sys.path.insert(0,str(REPO/'build/ultralisk/tools'));import m3studio;m3studio.register()
unit=sys.argv[sys.argv.index('--')+1];out=R/unit;out.mkdir(exist_ok=True)
C=Matrix(((12,0,0,0),(0,0,12,0),(0,-12,0,0),(0,0,0,1)));Ci=C.inverted()
def load(kind):
 bpy.ops.wm.open_mainfile(filepath=str(R/(kind+'.blend')))
 return next(o for o in bpy.data.objects if o.type=='ARMATURE')
def sample(arm,action):
 groups={g.name:(g.frame_start,g.frame_end) for g in arm.m3_animation_groups}
 act=bpy.data.actions[arm.name+'_'+action+'_full'];arm.animation_data.action=act
 default=bpy.data.actions[arm.name+'_DEFAULTS']
 for fc in default.fcurves:
  try:arm.path_resolve(fc.data_path)[fc.array_index]=fc.evaluate(0)
  except Exception:pass
 start,end=groups[action];world=[]
 for f in range(start,end+1):
  bpy.context.scene.frame_set(f)
  world.append([np.array(C@arm.matrix_world@b.matrix@Ci) for b in arm.pose.bones])
 return [(f-start)/30 for f in range(start,end+1)],np.array(world)
arm=load(unit);bones=list(arm.data.bones);names=[b.name for b in bones];parents=[names.index(b.parent.name) if b.parent else -1 for b in bones]
bind=np.array([C@arm.matrix_world@b.matrix_local@Ci for b in bones]);pos=[];nrm=[];uv=[];idx=[];weights=[];tris=[]
# The separate Hydralisk Spikes mesh is an SC2 projectile effect; D2R creates its own missiles.
for mesh in [o for o in bpy.data.objects if o.type=='MESH' and o.name=='Mesh']:
 me=mesh.data;me.calc_loop_triangles();me.calc_normals_split();normal=(C@mesh.matrix_world).to_3x3().inverted().transposed()
 for tr in me.loop_triangles:
  tri=[]
  for li in tr.loops:
   v=me.vertices[me.loops[li].vertex_index];tri.append(len(pos));pos.append(list(C@mesh.matrix_world@v.co));nrm.append(list((normal@me.loops[li].normal).normalized()));u=me.uv_layers.active.data[li].uv;uv.append([u.x,1-u.y])
   gs=sorted([(names.index(mesh.vertex_groups[g.group].name),g.weight) for g in v.groups if mesh.vertex_groups[g.group].name in names],key=lambda x:-x[1])[:4]
   while len(gs)<4:gs.append((0,0))
   idx.append([g[0] for g in gs]);w=[g[1] for g in gs];assert sum(w)>0;weights.append([x/sum(w) for x in w])
  tris.append(tri)
clips={};groups={g.name for g in arm.m3_animation_groups}
for key,action in [('neutral','Stand'),('walk','Walk'),('attack1','Attack'),('attack2','Attack 01')]:
 if unit=='baneling' and key=='walk':action='Walk Superior'
 if action not in groups:action='Attack' if 'Attack' in groups else 'Stand'
 ts,world=sample(arm,action);local=np.empty_like(world)
 for i,p in enumerate(parents):local[:,i]=np.linalg.inv(world[:,p])@world[:,i] if p>=0 else world[:,i]
 clips[key]={'source':action,'times':ts,'matrices':local.tolist()}
if unit in ('zergling','roach'):
 # Their death files retain the deforming skeleton; retarget matching world bind deltas.
 death=load(unit+'death');dn=[b.name for b in death.data.bones];db=np.array([C@death.matrix_world@b.matrix_local@Ci for b in death.data.bones]);ts,dw=sample(death,'Death')
 world=np.empty((len(ts),len(names),4,4))
 for i,p in enumerate(parents):
  if names[i] in dn:
   d=dn.index(names[i]);world[:,i]=dw[:,d]@np.linalg.inv(db[d])@bind[i]
  else:world[:,i]=world[:,p]@np.linalg.inv(bind[p])@bind[i] if p>=0 else bind[i]
 local=np.empty_like(world)
 for i,p in enumerate(parents):local[:,i]=np.linalg.inv(world[:,p])@world[:,i] if p>=0 else world[:,i]
 clips['death']={'source':'separate SC2 Death, bind-delta retarget','times':ts,'matrices':local.tolist()}
else:
 # These source deaths replace the whole body with fragments, a different rig.
 # Keep a stable native corpse/explosion transition instead of mismatched bones.
 base=np.array(clips['neutral']['matrices'][0]);frames=[]
 for f in range(46):
  t=f/45;M=base.copy()
  if unit=='baneling':
   scale=max(.001,1+0.20*min(t/.2,1)-1.199*max(0,(t-.2)/.8));X=np.diag([scale,scale,scale,1])
  else:
   angle=-1.35*min(t*1.5,1);X=np.array(Matrix.Rotation(angle,4,'Z'));X[1,3]=-2*min(t*1.5,1)
  for i,p in enumerate(parents):
   if p<0:M[i]=X@M[i]
  frames.append(M.tolist())
 clips['death']={'source':'procedural burst shrink' if unit=='baneling' else 'procedural collapse','times':[f/30 for f in range(46)],'matrices':frames}
 if unit=='baneling':
  for key in ['attack1','attack2']:clips[key]=clips['death']
np.savez_compressed(out/'mesh.npz',pos=pos,nrm=nrm,uv=uv,tris=tris,bone_idx=idx,weights=weights)
(out/'rig.json').write_text(json.dumps({'names':names,'parents':parents,'bind':bind.tolist(),'clips':clips}))
print('EXPORTED',unit,len(pos),len(tris),len(names),[(k,len(v['times']),v['source']) for k,v in clips.items()])
