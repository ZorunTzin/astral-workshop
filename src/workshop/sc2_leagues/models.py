"""Merge four private building overlays without replacing existing SC2 models."""
from pathlib import Path
import sys,json,shutil
R=Path(__file__).resolve().parents[3];sys.path.insert(0,str(R/'build/ultralisk/tools/d2rAI-toolkit'))
from hdkit.formats import model_lod_desc as lod
from sc2_leagues.data import BUILDINGS
root=Path(sys.argv[1]);assets=[]
cache=json.loads((root/'data/hd/texture_desc_cache.json').read_text());models=(root/'data/hd/model_lod_desc.bin').read_bytes();index=json.loads((root/'data/hd/model_lod_desc.json').read_text());mapping=json.loads((root/'data/hd/character/monsters.json').read_text())
for name in BUILDINGS:
 source=R/'build/sc2_ground'/name/'overlay'
 for p in (source/'data/hd/character/enemy').rglob('*'):
  if p.is_file():rel=p.relative_to(source);q=root/rel;q.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(p,q);assets.append(rel.as_posix())
 model=f'data/hd/character/enemy/{name}_test/torso.model';models=lod.add_own(models,{model:lod.records((source/'data/hd/model_lod_desc.bin').read_bytes(),model)});index[model]={'lods':2};mapping[name+'_test']=name+'_test'
 new=[e for e in json.loads((source/'data/hd/texture_desc_cache.json').read_text()) if '/'+name+'_test/' in e['filename']];keys={e['filename'] for e in new};cache=[e for e in cache if e['filename'] not in keys]+new
(root/'data/hd/model_lod_desc.bin').write_bytes(models)
for rel,obj in [('data/hd/model_lod_desc.json',index),('data/hd/texture_desc_cache.json',cache),('data/hd/character/monsters.json',mapping)]:
 (root/rel).write_text(json.dumps(obj,indent=2));assets.append(rel)
assets.append('data/hd/model_lod_desc.bin');(R/'src/workshop/sc2_leagues/model-assets.json').write_text(json.dumps(sorted(set(assets)),indent=2));print('Merged buildings',len(assets))
