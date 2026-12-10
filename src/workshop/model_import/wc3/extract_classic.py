from pathlib import Path
import subprocess,json,shutil,os
r=Path(__file__).resolve().parents[4];tool=Path(os.environ['WC3_MDX_PROBE']);roster=json.loads((r/'src/workshop/model_import/wc3/roster.json').read_text());cfg=json.loads((r/'src/workshop/model_import/wc3/test-config.json').read_text())
for u,path in roster.items():
 args=[str(tool),os.environ.get('WC3_INSTALL',r'B:\Warcraft III'),'--export1','war3.w3mod:units\\'+path.replace('/','\\')+'.mdx',str(r/'build/wc3/export'),'--name',u,'--scale','0.025','--nobake','--noheroglow']
 p=subprocess.run(args,capture_output=True,text=True);(r/'build/wc3'/(u+'-export.log')).write_text(p.stdout+p.stderr);assert p.returncode==0,(u,p.stderr)
 root=r/'build/wc3/export'/u;model=root/(u+'.m3');assert model.exists();dest=r/'build/sc2_ground/sc2/assets/wc3'/(u+'.m3');dest.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(model,dest)
 for tex in root.rglob('*.dds'):shutil.copy2(tex,r/'build/sc2_ground/sc2/assets/textures'/tex.name)
 cfg[u]['model']='assets/wc3/'+u+'.m3';print('EXPORTED',u,flush=True)
(r/'src/workshop/model_import/wc3/test-config.json').write_text(json.dumps(cfg,indent=2))
