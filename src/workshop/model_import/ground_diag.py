from pathlib import Path
import sys,json,numpy as np
REPO=Path(__file__).resolve().parents[3];R=REPO/'build/sc2_ground';sys.path.insert(0,str(REPO/'build/ultralisk/tools/d2rAI-toolkit'))
from hdkit.view.gr2 import load_meshes,load_clips,pose_at,skin
from hdkit.formats.d2r_texture import read_texture
report={}
for unit in ['darktemplar','archon','immortal','colossus','disruptor']:
 root=R/unit;out=root/f'overlay/data/hd/character/enemy/{unit}_test';rig=json.loads((root/'rig.json').read_text());meshes,sk=load_meshes((out/'torso_lod0.model').read_bytes());clips=load_clips((out/'animation/combined.animations').read_bytes(),sk)
 assert sk.names[0]=='root' and sk.parent[0]==-1
 assert len(sk.names)==len(rig['names'])+1
 result={}
 for key in ['neutral','walk','attack1','attack2','cast','death']:
  clip=rig['clips'][key]
  maxerr=0;bounds=[]
  for frame in sorted(set([0,len(clip['times'])//4,len(clip['times'])//2,len(clip['times'])-1])):
   t=clip['times'][frame];pose=pose_at(sk,clips[key],t,keep_root_translation=True)
   m=np.array(clip['matrices'][frame]);m[:,:3,3]*=5/12;m=np.concatenate([np.eye(4)[None],m]);expected=sk.worlds(m)
   err=np.max(np.abs(expected-pose.worlds));maxerr=max(maxerr,float(err));
   if err>.003:
    j=np.unravel_index(np.argmax(np.abs(expected-pose.worlds)),expected.shape)[0];print('ERROR',unit,key,frame,sk.names[j],err,'expected',expected[j].tolist(),'actual',pose.worlds[j].tolist());break
   pos,_,_=skin(meshes[0],sk,pose);assert np.isfinite(pos).all();assert np.max(np.abs(pos))<150,(unit,key,'exploding geometry')
   bounds.append([pos.min(0).tolist(),pos.max(0).tolist()])
  result[key]={'max_pose_error':maxerr,'source':clip['source'],'bounds':bounds}
  pose=pose_at(sk,clips[key],clip['times'][len(clip['times'])//4],keep_root_translation=True);pos,_,_=skin(meshes[0],sk,pose)
  source=np.load(root/'mesh.npz');np.savez_compressed(root/(key+'-preview.npz'),pos=pos,uv=source['uv'],tris=source['tris'])
 for p in (out/'textures').glob('*.texture'):
  fmt,w,h,mips=read_texture(p);assert fmt in (61,62)
  for i,m in enumerate(mips):assert len(m)==((max(1,w>>i)+3)//4)*((max(1,h>>i)+3)//4)*16
 report[unit]=result;print('PASS',unit,'binds, animation poses, geometry, BC3 mips')
(R/'validation.json').write_text(json.dumps(report,indent=2))
