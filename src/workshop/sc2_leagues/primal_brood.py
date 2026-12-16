"""After swarm_data and council_models, run primal_brood.py <data> <sparse output>."""
import json
import sys
from pathlib import Path
from council_models import Table, dump

PET = 'ws_sc2_zergling_pet'
BROOD = 'ws_primal_zergling'
TEXT = {
    'deDE': ('Zergling. Abklingzeit 30 Sekunden.',
             'Zergling. Gegner ignorieren ihn.\nAbklingzeit 30 Sekunden.'),
    'enUS': ('a Zergling. Cooldown 30 seconds.',
             'a Zergling that enemies ignore.\nCooldown 30 seconds.'),
}


def build(root, out):
    assert root.resolve() != out.resolve()
    for rel in ('global/excel', 'global/excel/base'):
        stats, ext, skills = [Table(root/rel/(name+'.txt')) for name in ('monstats','monstats2','skills')]
        unit = stats[PET]
        assert unit['*hcIdx'] == '1827' and unit['MonStatsEx'] == 'workshop_sc_zergling'
        model = ext[unit['MonStatsEx']]
        # The regular pet and hostile Zerglings still need the original flags.
        unit.update(Id=BROOD, BaseId=BROOD, NextInClass='', MonStatsEx=BROOD, threat='0',
                    **{'*hcIdx': '1866'})
        stats.put(unit, '*hcIdx')
        model.update(Id=BROOD, isAtt='0', isSel='0', alSel='0', shiftSel='0',
                     corpseSel='0', noSel='1', **{'*hcIdx': '883'})
        ext.put(model, '*hcIdx')
        skill = skills['Workshop Primal Brood']
        assert skill['*Id'] == '729' and skill['summon'] in (PET, BROOD)
        assert skills['Summon Zerglings']['summon'] == PET
        skill['summon'] = BROOD
        skills.put(skill, '*Id')
        for table, name in ((stats,'monstats'), (ext,'monstats2'), (skills,'skills')):
            table.save(out/rel/(name+'.txt'))

    rel = 'hd/character/monsters.json'
    models = json.loads((root/rel).read_bytes())
    models[BROOD] = models[PET]
    dump(out/rel, models)
    rel = 'local/lng/strings/item-names.json'
    strings = json.loads((root/rel).read_bytes())
    for key in ('WsAscShort', 'WsAscLong'):
        row, = [r for r in strings if r['Key'] == key]
        for lang in row.keys() - {'id','Key'}:
            old, new = TEXT.get(lang, TEXT['enUS'])
            row[lang] = row[lang].replace(old, new)
            assert new in row[lang] and max(map(len, row[lang].splitlines())) <= 40
    dump(out/rel, strings)


if __name__ == '__main__':
    build(*map(Path, sys.argv[1:]))
