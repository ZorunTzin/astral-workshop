"""Check the imported undead spells independently of the optional Cold Plains test."""
import argparse
import json
from pathlib import Path
import re
from prepare_runtime import rows, REPO
from prototype_data import UNDEAD


def verify(root, blood_moor=False):
    data = root / 'data'
    hd = data / 'hd'
    mapping = json.loads((hd / 'missiles/missiles.json').read_bytes())
    actors = json.loads((hd / 'character/monsters.json').read_bytes())
    bindings = (REPO / 'src/workshop/wc3/native_bindings.h').read_text()
    ids = {k: int(v) for k, v in re.findall(r'constexpr int (\w+)=(\d+);', bindings)}
    cases = [
        ('NativeFrostNova', 'FrostMissile', 'cold', 'winters_pulse', ('lich', 'lichking')),
        ('NativePoisonNova', 'PoisonMissile', 'pois', 'blightburst', ('abomination',)),
        ('NativeImpale', 'ImpaleMissile', '', 'sc2_spines', ('cryptlord',)),
    ]
    for pre in ('', 'base'):
        folder = data / 'global/excel' / pre
        missiles = rows(folder / 'missiles.txt')
        skills = rows(folder / 'skills.txt')
        assert all(int(r['*ID']) == i for i, r in enumerate(missiles))
        for key, shot, element, asset, units in cases:
            skill, = (r for r in skills if r['*Id'] == str(ids[key]))
            m = missiles[ids[shot]]
            assert m['Missile'] == skill['srvmissilea'] and m['Skill'] == skill['skill']
            assert skill['EType'] == element and m['ClientSend'] == '0'
            assert m['CollideType'] == '3' and m['NextHit'] == '1' and m['NextDelay'] == '4'
            assert m['Range'] == '45' and m['Vel'] == '12'
            name = mapping[m['Missile']]
            path = 'hd/missiles/' + name + '.json'
            effect = json.loads((data / path).read_bytes())
            assert name == effect['name']
            components = [c for e in effect['entities'] for c in e['components']]
            if element:
                assert skill['cltmissilea'] == m['Missile'] and int(m['Accel']) == 0
                assert not any(c['type'] == 'UnitSourceSkillFilterComponent' for c in components)
                particle, = (c['filename'] for c in components if c['type'] == 'VfxDefinitionComponent')
                assert '/' + asset + '/' in particle and (root / particle).is_file()
                assert {'path': particle} in effect['dependencies']['particles']
            else:
                assert not any('bone' in v.lower() for row in (skill, m) for v in row.values())
                assert not skill['cltdofunc'] and not m['CltSubMissile1'] and not m['ExplosionMissile']
                assert name == asset == mapping['workshop_sc_spines']
                spikes, = (r for r in missiles if r['Missile'] == 'workshop_sc_spines')
                assert spikes['Vel'] in ('', '0') and spikes['CollideType'] in ('', '0') and not spikes['Skill']
                assert (hd / 'vfx/sc2/solid_spines_lod0.model').is_file()
            for unit in units:
                actor = actors['wc3_' + unit + '_test']
                a = json.loads((hd / 'character/enemy' / (actor + '.json')).read_bytes())
                assert {'path': 'data/' + path} in a['dependencies']['json']
                preload, = (c for c in a['entities'][0]['components'] if c.get('name') == 'workshop_wc3_native_preload')
                assert 'data/' + path in {m['filename'] for m in preload['missiles']}
        if blood_moor:
            expected = {u + '_test' for u in UNDEAD}
            level, = (r for r in rows(folder / 'levels.txt') if r['Id'] == '2')
            for group in ('mon', 'nmon', 'umon'):
                assert {v for k, v in level.items() if v and re.fullmatch(group + r'\d+', k)} == expected
            assert int(level['NumMon']) == len(expected)
    print('PASS WC3 private missile bindings, collisions, HD models, particles and preloads', root)


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('--root', type=Path, required=True)
    parser.add_argument('--blood-moor', action='store_true')
    args = parser.parse_args()
    verify(args.root, args.blood_moor)
