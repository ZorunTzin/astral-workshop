import bpy,sys,json,os,numpy as np
from pathlib import Path
from mathutils import Vector
R=Path(__file__).resolve().parents[4]/'build/sc2_ground'
bpy.ops.object.select_all(action='SELECT');bpy.ops.object.delete(use_global=False)
for index,unit in enumerate(list(json.loads(Path(os.environ.get('SC2_IMPORT_CONFIG',str(Path(__file__).with_name('test-config.json')))).read_text()))):
 d=np.load(R/unit/'neutral-preview.npz');p=d['pos'];p=np.stack([p[:,0],-p[:,2],p[:,1]],axis=1);offset=(index%4*22-33,index//4*24-36,0);p+=offset
 me=bpy.data.meshes.new(unit);me.from_pydata(p.tolist(),[],d['tris'].tolist());me.update();ob=bpy.data.objects.new(unit,me);bpy.context.collection.objects.link(ob)
 uv=me.uv_layers.new()
 for poly in me.polygons:
  for li in poly.loop_indices:
   u,v=d['uv'][me.loops[li].vertex_index];uv.data[li].uv=(u,1-v)
 mat=bpy.data.materials.new(unit);mat.use_nodes=True;nodes=mat.node_tree.nodes;bs=nodes.get('Principled BSDF');tex=nodes.new('ShaderNodeTexImage');tex.image=bpy.data.images.load(str(R/unit/'albedo.png'));mat.node_tree.links.new(tex.outputs['Color'],bs.inputs['Base Color']);bs.inputs['Roughness'].default_value=.7;mat.blend_method='CLIP';mat.alpha_threshold=.125;mat.node_tree.links.new(tex.outputs['Alpha'],bs.inputs['Alpha']);me.materials.append(mat)
 bpy.ops.object.text_add(location=(offset[0]-4,offset[1]-7,.05));label=bpy.context.object;label.data.body=unit.upper();label.data.size=.8
bpy.ops.mesh.primitive_plane_add(size=300);plane=bpy.context.object;plane.location.z=-.6
mat=bpy.data.materials.new('Ground');mat.diffuse_color=(.055,.065,.08,1);plane.data.materials.append(mat)
for loc,energy,size in [((5,-15,35),6000,20),((-20,10,20),4000,18)]:
 bpy.ops.object.light_add(type='AREA',location=loc);light=bpy.context.object;light.data.energy=energy;light.data.size=size;light.rotation_euler=(-light.location).to_track_quat('-Z','Y').to_euler()
bpy.ops.object.camera_add(location=(12,-100,120));cam=bpy.context.object;cam.rotation_euler=(Vector((0,0,2))-cam.location).to_track_quat('-Z','Y').to_euler();cam.data.type='ORTHO';cam.data.ortho_scale=124;bpy.context.scene.camera=cam
scene=bpy.context.scene;scene.render.engine='BLENDER_EEVEE';scene.world.color=(.2,.2,.2);scene.render.resolution_x=1800;scene.render.resolution_y=1800;scene.render.resolution_percentage=100;scene.view_settings.view_transform='Standard';scene.render.filepath=str(R/'wc3-test-preview.png');bpy.ops.render.render(write_still=True)
