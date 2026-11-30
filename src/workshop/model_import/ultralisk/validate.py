from pathlib import Path
import sys,json,numpy as np
R=Path(__file__).resolve().parent;sys.path.insert(0,str(R/'tools/d2rAI-toolkit'))
from hdkit.view.gr2 import load_meshes,load_clips,pose_at,skin
O=R/'overlay/data/hd/character/enemy/ultralisk_test';meshes,sk=load_meshes((O/'torso_lod0.model').read_bytes());clips=load_clips((O/'animation/combined.animations').read_bytes(),sk)
rig=json.loads((R/'ultralisk_rig.json').read_text());report={}
from attack_pose import simultaneous_attack
attack=simultaneous_attack(rig)
for key in rig['clips']:
 c=clips[key];t=rig['clips'][key]['times'][min(15,len(rig['clips'][key]['times'])-1)];p=pose_at(sk,c,t,keep_root_translation=True)
 source=attack if key in ('attack1','attack2') else rig['clips'][key]
 M=np.array(source['matrices'][int(round(t*30))]);M[:,:3,3]*=5/12;M=np.concatenate([np.eye(4)[None],M])
 expected=sk.worlds(M);err=float(np.abs(p.worlds-expected).max());assert err<.002,(key,err)
 pos,_,_=skin(meshes[0],sk,p);assert np.isfinite(pos).all();report[key]={'sample':t,'world_matrix_error':err,'bounds':[pos.min(0).tolist(),pos.max(0).tolist()]}
(R/'validation.json').write_text(json.dumps(report,indent=2));print(json.dumps(report,indent=2))

from hdkit.formats.d2r_texture import read_texture
for f in (O/'textures').glob('*.texture'):
 fmt,w,h,mips=read_texture(f)
 assert fmt in (61,62)
 for i,m in enumerate(mips):
  mw,mh=max(1,w>>i),max(1,h>>i)
  assert len(m)==((mw+3)//4)*((mh+3)//4)*16,(f,i,len(m))
import csv
excel=R/'overlay/data/global/excel'
rows=list(csv.DictReader((excel/'monstats.txt').open(),delimiter='\t'))
assert len([r for r in rows if r['Id']=='ultralisk_test'])==1
levels=list(csv.DictReader((excel/'levels.txt').open(),delimiter='\t'))
assert next(r for r in levels if r['Id']=='2')['mon1']=='ultralisk_test'
mapping=json.loads((R/'overlay/data/hd/character/monsters.json').read_text())
assert mapping['ultralisk_test']=='ultralisk_test'
assert mapping['thornhulk1']=='thornhulk1'
print('PASS: animation poses, compressed texture mip sizes, independent monster row and Blood Moor mapping')

assert sk.names[0]=='root' and sk.parent[0]==-1
assert sk.names[1]=='Dummy09' and sk.parent[1]==0
print('PASS: neutral D2R root preserves SC2 yaw below engine-controlled facing')

# Both D2R attack slots must play the combined strike, at every exported frame.
for frame, t in enumerate(attack['times']):
    expected = np.array(attack['matrices'][frame]); expected[:,:3,3] *= 5/12
    expected = sk.worlds(np.concatenate([np.eye(4)[None], expected]))
    for key in ('attack1', 'attack2'):
        actual = pose_at(sk, clips[key], t, keep_root_translation=True).worlds
        assert np.max(np.abs(actual-expected)) < .002, (key, frame)
for bone, source in [('Bone_ArmR','attack1'), ('Bone_ForeArmR','attack1'), ('Bone_ArmLowR','attack1'), ('Bone_ForeArmLowR','attack1'), ('Bone_ArmL','attack2'), ('Bone_ForeArmL','attack2'), ('Bone_ArmLow_L','attack2'), ('Bone_ForeArmLow_L','attack2')]:
    i = rig['names'].index(bone)
    poses = np.array(attack['matrices'])[:,i]
    assert np.array_equal(poses, np.array(rig['clips'][source]['matrices'])[:,i])
    assert np.max(np.abs(poses-poses[0])) > .1, bone
print('PASS: both attack slots animate all four claws together; original left/right strike tracks retained')
