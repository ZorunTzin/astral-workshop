import sys,bpy,json,math
from pathlib import Path
import numpy as np
from mathutils import Matrix
REPO=Path(__file__).resolve().parents[3];R=REPO/'build/sc2_ground';unit=sys.argv[sys.argv.index('--')+1];out=R/unit;out.mkdir(exist_ok=True)
sys.path.insert(0,str(REPO/'build/ultralisk/tools'));import m3studio;m3studio.register();from m3studio import shared
bpy.ops.wm.open_mainfile(filepath=str(R/(unit+'.blend')));arm=next(o for o in bpy.data.objects if o.type=='ARMATURE')
C=Matrix(((12,0,0,0),(0,0,12,0),(0,-12,0,0),(0,0,0,1)));Ci=C.inverted();bones=list(arm.data.bones);names=[b.name for b in bones];parents=[names.index(b.parent.name) if b.parent else -1 for b in bones];bind=np.array([C@arm.matrix_world@b.matrix_local@Ci for b in bones])
# WC3 GEOA visibility is carried by diffuse layer alpha. Use the living form;
# decay-only alternate meshes must not be drawn over the combat model.
if unit.startswith('wc3_'):
 stand=next((g.name for g in arm.m3_animation_groups if g.name=='Stand'),next(g.name for g in arm.m3_animation_groups if g.name.startswith('Stand')))
 arm.animation_data.action=bpy.data.actions[arm.name+'_'+stand+'_full']
 bpy.context.scene.frame_set(0)
parts=[];materials=[]
for ob in bpy.data.objects:
 if ob.type!='MESH' or not ob.m3_mesh_batches:continue
 batch=ob.m3_mesh_batches[0];ref=shared.m3_pointer_get(arm.m3_materialrefs,batch.material.handle)
 if ref.mat_type!='m3_materials_standard':continue
 mat=shared.m3_pointer_get(getattr(arm,ref.mat_type),ref.mat_handle)
 if unit.startswith('wc3_'):
  diffuse=shared.m3_pointer_get(arm.m3_materiallayers,mat.layer_diff)
  if diffuse and diffuse.color_value[3]<0.01:continue
 if mat.blend_mode!='OPAQUE' and not ((unit in ('pylon','warpgate','nexus') and mat.blend_mode=='ALPHAB') or unit in ('zealot','zeratul','kerrigan') or (unit=='disruptor' and ob.name=='Mesh.002')):continue
 layer={}
 for key in ['diff','norm','emis1']:
  h=getattr(mat,'layer_'+key,None);l=shared.m3_pointer_get(arm.m3_materiallayers,h) if h else None
  if l and l.color_bitmap:layer[key]=l.color_bitmap.replace('\\','/').split('/')[-1].lower()
 if not layer.get('diff'):continue
 layer['cutout']=bool((unit.startswith('wc3_') or unit in ('zeratul','kerrigan')) and mat.alpha_test_threshold>0);layer['mesh']=ob.name;layer['glow']=mat.blend_mode=='ADD';parts.append(ob);materials.append(layer)
assert parts,unit
grid=math.ceil(math.sqrt(len(parts)));pos=[];nrm=[];uv=[];idx=[];weights=[];tris=[]
for tile,ob in enumerate(parts):
 me=ob.data;me.calc_loop_triangles();me.calc_normals_split();normal=(C@ob.matrix_world).to_3x3().inverted().transposed()
 for tr in me.loop_triangles:
  tri=[]
  for li in tr.loops:
   v=me.vertices[me.loops[li].vertex_index];tri.append(len(pos));pos.append(list(C@ob.matrix_world@v.co));nrm.append(list((normal@me.loops[li].normal).normalized()));u=me.uv_layers.active.data[li].uv
   uv.append([(tile%grid+min(.999,max(.001,u.x)))/grid,(tile//grid+min(.999,max(.001,1-u.y)))/grid])
   gs=sorted([(names.index(ob.vertex_groups[g.group].name),g.weight) for g in v.groups if ob.vertex_groups[g.group].name in names],key=lambda x:-x[1])[:4]
   while len(gs)<4:gs.append((0,0))
   w=[x[1] for x in gs];assert sum(w)>0;idx.append([x[0] for x in gs]);weights.append([x/sum(w) for x in w])
  tris.append(tri)
groups={g.name:(g.frame_start,g.frame_end) for g in arm.m3_animation_groups};clips={}
def export(key,choices):
 action=next((a for a in choices if a in groups),None)
 if unit.startswith('wc3_'):
  stem={'neutral':'Stand','walk':'Walk','attack1':'Attack','attack2':'Attack','cast':'Spell','death':'Death'}.get(key)
  matched=[a for a in groups if stem and a.lower().startswith(stem.lower()) and not any(x in a for x in ('Flesh','Bone','Alternate','Lumber','Gold'))]
  if matched and (action is None or (action=='Stand' and key!='neutral')):action=matched[min(1,len(matched)-1) if key=='attack2' else 0]
 if action is None and key in ('attack1','attack2','cast'):
  action=next((a for a in groups if 'Attack' in a),next((a for a in groups if a.startswith('Stand')),None))
 if action is None and key=='walk':action=next((a for a in groups if a.lower().startswith(('walk','run'))),next((a for a in groups if a.startswith('Stand')),None))
 if action is None:return
 arm.animation_data.action=bpy.data.actions[arm.name+'_'+action+'_full']
 for fc in bpy.data.actions[arm.name+'_DEFAULTS'].fcurves:
  try:arm.path_resolve(fc.data_path)[fc.array_index]=fc.evaluate(0)
  except Exception:pass
 start,end=groups[action];mats=[]
 for f in range(start,end+1):
  bpy.context.scene.frame_set(f);world=[C@arm.matrix_world@arm.pose.bones[n].matrix@Ci for n in names]
  mats.append([np.array(world[p].inverted_safe()@world[i] if p>=0 else world[i]).tolist() for i,p in enumerate(parents)])
 clips[key]={'source':action,'times':[(f-start)/30 for f in range(start,end+1)],'matrices':mats}
export('neutral',['Stand Superior'] if unit=='warpgate' else ['Stand','Stand 01','GLstand']);export('walk',['Walk A','Walk'] if unit=='colossus' else ['Walk','Walk 01','Walk A','Stand']);export('attack1',['Attack','Attack - 1','Attack -01','Attack - 01','Attack 02','Spell A','Spell','Stand Work Start','Stand']);export('attack2',['Attack 01','Attack -02','Attack - 02','Attack - 2','Attack','Attack 02','Spell','Stand Work Start','Stand']);export('cast',['Spell','Spell A','Spell Alternate','Stand Work Start','Attack','Stand']);export('death',['Death','Death Silentkill']);export('burrow',['Burrow','Burrow 01']);export('unburrow',['Unburrow','Unburrow 01'])
if unit in ('swarmhost','lurker'):
 b=clips['burrow']['matrices'][-1];clips['burrow_idle']={'source':'end of Burrow','times':[0,1],'matrices':[b,b]}
 if unit=='swarmhost':export('burrow_attack',['Spell Alternate','Spell Channel','Attack'])
 else:clips['burrow_attack']=clips['burrow_idle']
if 'death' not in clips:
 base=np.array(clips['neutral']['matrices'][0]);frames=[]
 for f in range(31):
  t=f/30;M=base.copy();X=np.array(Matrix.Rotation(-1.35*t,4,'Z'));X[1,3]=-3*t
  for i,p in enumerate(parents):
   if p<0:M[i]=X@M[i]
  frames.append(M.tolist())
 clips['death']={'source':'procedural collapse','times':[f/30 for f in range(31)],'matrices':frames}
# SC2 attachment-only hardpoints may carry sentinel translations near 1e9.
# Reset only unused leaf bones; never touch a weighted bone or an ancestor.
used={i for ids,ws in zip(idx,weights) for i,w in zip(ids,ws) if w>0}
for i,n in enumerate(names):
 if i in used or i in parents:continue
 if any(np.max(np.abs(np.array(c['matrices'])[:,i,:3,3]))>10000 for c in clips.values()):
  bind[i]=bind[parents[i]] if parents[i]>=0 else np.eye(4)
  for c in clips.values():
   for frame in c['matrices']:frame[i]=np.eye(4).tolist()
  print('Reset unused sentinel attachment',n)
np.savez_compressed(out/'mesh.npz',pos=pos,nrm=nrm,uv=uv,tris=tris,bone_idx=idx,weights=weights)
(out/'rig.json').write_text(json.dumps({'names':names,'parents':parents,'bind':bind.tolist(),'clips':clips}));(out/'materials.json').write_text(json.dumps({'grid':grid,'materials':materials},indent=2))
print('EXPORTED',unit,len(pos),len(names),[(k,v['source']) for k,v in clips.items()])
