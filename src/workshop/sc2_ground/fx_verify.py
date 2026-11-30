from pathlib import Path
import sys,json,csv,numpy as np
R=Path(__file__).resolve().parents[3];sys.path.insert(0,str(R/'build/ultralisk/tools/d2rAI-toolkit'))
from hdkit.fx.sim import Sim
from hdkit.view.gr2 import load_meshes
from hdkit.formats import model_lod_desc as lod
ids=json.loads((Path(__file__).parent/'fx-ids.json').read_text());reg=json.loads((R/'data/hd/missiles/missiles.json').read_text())
for key,num in ids['missiles'].items():
 rows=list(csv.DictReader((R/'data/global/excel/missiles.txt').open(),delimiter='\t'));row=next(x for x in rows if x['Missile']=='workshop_sc_'+key);assert int(row['*ID'])==num
 assert reg['workshop_sc_'+key] and not any(c.isdigit() for c in row['Missile'])
 if key not in ('acid','plasma','phase','needle','hydra','cannon'):assert row['SrcDamage']=='0' and row['CollideType']=='0' and not row['pSrvHitFunc']
for p in (R/'data/hd/vfx/sc2').glob('*.particles'):
 sim=Sim(p);sim.seek(.4);assert sim.state().layers
 assert not sim.stats['errors'] and not sim.stats['stub_calls'] and not sim.stats['unknown_ext'];print('PASS simulation',p.name)
for name,record in json.loads((R/'build/sc2_fx/overlay/sc2-model-records.json').read_text()).items():
 p=R/name.replace('.model','_lod0.model');meshes,sk=load_meshes(p.read_bytes());assert meshes and all(np.isfinite(m.pos).all() for m in meshes)
 actual=lod.records((R/'data/hd/model_lod_desc.bin').read_bytes(),name);assert np.allclose(actual['bounds'],record['bounds'],atol=1e-5)
for unit,key in [('sentry','sentry_core'),('archon','archon'),('swarmhost_burrowed','burrow'),('lurker_burrowed','burrow')]:
 j=json.loads((R/f'data/hd/character/enemy/{unit}_test.json').read_text());assert sum(e['name']=='sc2_permanent_'+key for e in j['entities'])==1
print('PASS FX bindings, inert visual missiles, native meshes/LOD bounds and attached effects')

# Beam donor placement must never pitch the already Y-up geometry.
from hdkit.formats import d2r_mesh as mesh
for letter in 'abcdefghijklmnopqrst':
 _,tree=mesh.load_model(R/f'data/hd/vfx/sc2/solid_beam_{letter}_lod0.model')
 for model in tree['Models']:
  tr=model['InitialPlacement'];assert tr.flags==0 and np.allclose(tr.orientation,[0,0,0,1]) and np.allclose(tr.position,[0,0,0])
assert reg['workshop_sc_firewall']=='ground_fire_big'
print('PASS beam placements are identity and firewall uses the native ground-fire definition')

seal=json.loads((R/'data/hd/overlays/common/workshop_sc_guardian_shield.json').read_text())
assert len(seal['entities'])==1
assert 'willowisp' not in str(seal) and 'solid_sigil' not in str(seal)
sentry=json.loads((R/'data/hd/character/enemy/sentry_test.json').read_text())
assert sum(e['name']=='sc2_native_fanatic' for e in sentry['entities'])==1
print('PASS native Fanaticism directly attached once, no seal or willowisp emitters in aura')
