from pathlib import Path
import subprocess,os,json,time
repo=Path(__file__).resolve().parents[4];scripts=repo/'src/workshop/model_import';build=repo/'build/sc2_ground';config=scripts/'wc3/test-config.json';os.environ['SC2_IMPORT_CONFIG']=str(config)
blender=repo/'build/ultralisk/tools/blender-3.6.23-windows-x64/blender.exe'
for unit in json.loads(config.read_text()):
 for step in ['import','export','build']:
  if step=='import' and (build/(unit+'.blend')).exists():continue
  cmd=([str(blender),'-b','--python',str(scripts/('ground_'+step+'.py')),'--',unit] if step!='build' else ['python',str(scripts/'ground_build.py'),unit])
  log=build/(unit+'-'+step+'.log')
  env=os.environ.copy();env.pop('PYTHONPATH',None)
  if step=='build':env['PYTHONPATH']=str(repo/'build/ultralisk/tools/python')
  with log.open('w') as f:r=subprocess.run(cmd,stdout=f,stderr=subprocess.STDOUT,env=env)
  text=log.read_text(errors='replace')
  if r.returncode or 'Traceback (most recent call last)' in text:print('FAILED',unit,step,text[-2500:],flush=True);raise SystemExit(1)
  print('DONE',unit,step,flush=True)

subprocess.run(['python',str(scripts/'wc3/infernal_fire.py')],check=True)
