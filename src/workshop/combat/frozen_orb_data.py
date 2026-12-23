"""Install or verify Frozen Galaxy without changing the saved skill.

python -B frozen_orb_data.py ROOT [--out STAGE] [--verify]
ROOT is the checkout or ReimaginedWorkshop.mpq. With --out, emit only the
four affected files under STAGE/data and read unchanged tables from ROOT.
"""
import argparse
import csv
import json
from pathlib import Path
from textwrap import wrap


EXCEL = ('global/excel', 'global/excel/base')
STRINGS = 'local/lng/strings/skills.json'
REGISTRY = 'hd/missiles/missiles.json'
CORE = 'ws_frozen_orb_core'
LEGACY_SHARD = 'ws_frozen_orb_shard'
HINTS = {
    'enUS': 'Skill Evolution', 'deDE': 'Fertigkeitsentwicklung',
    'esES': 'Evolución de habilidad', 'esMX': 'Evolución de habilidad',
    'frFR': 'Évolution de compétence', 'itIT': 'Evoluzione abilità',
    'plPL': 'Ewolucja umiejętności', 'ptBR': 'Evolução de habilidade',
    'ruRU': 'Эволюция умения', 'zhTW': '技能進化', 'zhCN': '技能进化',
    'koKR': '기술 진화', 'jaJP': 'スキル進化',
}


def require(condition, message):
    if not condition:
        raise ValueError(message)


def encode_json(original, obj, **kwargs):
    text = json.dumps(obj, ensure_ascii=False, **kwargs)
    if original.endswith(b'\n'):
        text += '\n'
    if b'\r\n' in original:
        text = text.replace('\n', '\r\n')
    return text.encode('utf-8')


def tooltip(original):
    entries = json.loads(original)
    row, = (r for r in entries if r['Key'] == 'skillld64')
    require(row['id'] == 4631 and row.keys() - {'id', 'Key'} == HINTS.keys(),
            'Unexpected Frozen Orb localization keys')
    for locale, label in HINTS.items():
        hint = '[F9] ' + label
        # Both short and long descriptions resolve to skillld64. Preserve the
        # localized text, wrapping long existing lines at word boundaries.
        body = row[locale].removesuffix('\n' + hint)
        require(body and '[F9]' not in body, f'Unexpected hint for {locale}')
        lines = body.splitlines()
        if any(len(line) > 40 for line in lines):
            # Reflow the whole paragraph so the old breaks cannot leave
            # a single word stranded on a line above the new hint.
            choices = (wrap(' '.join(lines), width, break_long_words=False,
                            break_on_hyphens=False) for width in range(25, 41))
            lines = min(choices, key=lambda x: (len(x), max(map(len, x)) - min(map(len, x))))
        row[locale] = '\n'.join([*lines, hint])
        require(max(map(len, row[locale].splitlines())) <= 40, locale)
    return encode_json(original, entries, indent=2)


def registry(original):
    aliases = json.loads(original)
    require(aliases['frozenorb'] == 'ice_orb', 'Unexpected Frozen Orb HD alias')
    # Old installs may retain an unreferenced HD prefab on disk. Remove
    # only its old binding, leaving user files and the native orb alone.
    if LEGACY_SHARD in aliases:
        require(aliases.pop(LEGACY_SHARD) == LEGACY_SHARD, 'Conflicting legacy shard binding')
    require(LEGACY_SHARD not in aliases.values(), 'Legacy shard is still referenced')
    aliases[CORE] = aliases['frozenorb']
    return encode_json(original, aliases, separators=(',', ':'))


def missiles(original):
    lines = original.decode('utf-8').splitlines()
    reader = csv.DictReader(lines, delimiter='\t')
    rows = list(reader)
    require(all(row['*ID'] == str(i) for i, row in enumerate(rows)), 'Missile ID gap')
    require(rows[260]['Missile'] == 'frozenorb' and
            rows[1018]['Missile'] == 'fmmp_soul_harvest_orb', 'Unexpected missile donors')
    for idx, ref in ((261, 'SubMissile1'), (262, 'HitSubMissile1')):
        require(rows[260][ref] == rows[260]['Clt' + ref] == rows[idx]['Missile']
                and rows[idx]['Skill'] == 'Frozen Orb', f'Incorrect damage source for {ref}')
    # The core is visual only. The runtime explicitly spawns its eight waves.
    core = dict(rows[1018], Missile=CORE, Range='100', ClientSend='1')
    require(core['Vel'] == core['MaxVel'] == core['CollideType'] == '0'
            and not any(core[k] for k in ('Skill', 'pSrvHitFunc', 'SubMissile1', 'HitSubMissile1')),
            'The core must remain stationary and inert')
    # Earlier pilot builds appended the now retired split orb at 1187.
    # Refuse to shift any later IDs or remove a modified, referenced row.
    retired = [i for i, row in enumerate(rows) if row['Missile'] == LEGACY_SHARD]
    if retired:
        expected = dict(rows[260], Missile=LEGACY_SHARD, Range='13', ClientSend='1',
                        sHitPar1='8', cHitPar1='8', **{'*ID': '1187'})
        require(retired == [1187] and len(rows) == 1188 and rows[-1] == expected
                and rows[1186]['Missile'] == CORE, 'Unexpected legacy shard slot or contents')
        rows.pop()
        lines.pop()
    require(not any(LEGACY_SHARD in row.values() for row in rows), 'Referenced legacy shard')

    idx = 1186
    require(idx <= len(rows) and all(i == idx or row['Missile'] != CORE
            for i, row in enumerate(rows)), 'Unexpected Frozen Galaxy slot')
    core['*ID'] = str(idx)
    line = '\t'.join(core[k] for k in reader.fieldnames)
    if idx == len(rows):
        lines.append(line)
    else:
        require(rows[idx]['Missile'] == CORE, f'Missile slot {idx} occupied')
        lines[idx + 1] = line
    newline = '\r\n' if b'\r\n' in original else '\n'
    return (newline.join(lines) + newline).encode('utf-8')


def check_skill(folder):
    def one(name, key, value):
        with (folder / (name + '.txt')).open(encoding='utf-8-sig', newline='') as f:
            row, = (r for r in csv.DictReader(f, delimiter='\t') if r[key] == value)
            return row
    skill = one('skills', '*Id', '64')
    require(skill['skill'] == 'Frozen Orb' and skill['srvmissile'] == skill['cltmissilea']
            == 'frozenorb', 'Unexpected base skill')
    desc = one('skilldesc', 'skilldesc', skill['skilldesc'])
    require(desc['str short'] == desc['str long'] == 'skillld64' and
            desc['str alt'] == 'skillan64' and desc['descdam'] == '5' and
            (desc['desccalca3'], desc['desccalcb3']) == ('enma', 'exma')
            and desc['dsc2calca1'] == skill['localdelay'], 'Incorrect skill or sheet display')
    require(skill['EDmgSymPerCalc'] == "(skill('Ice Bolt'.blvl)+skill('Frost Nova'.blvl))*par8",
            'Unexpected cold damage synergy')
    # One level 1 bolt with 10 hard points in each synergy, before mastery.
    bonus = 100 + 20 * int(skill['Param8'])
    damage = [int(skill[k]) * bonus // (100 << (8 - int(skill['HitShift'])))
              for k in ('EMin', 'EMax')]
    require(damage == [32, 36], 'Frozen Orb bolt scaling changed')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('root', type=Path)
    parser.add_argument('--out', type=Path)
    parser.add_argument('--verify', action='store_true')
    args = parser.parse_args()
    src = args.root / 'data'
    out = args.out / 'data' if args.out else src
    files = {STRINGS: tooltip((src / STRINGS).read_bytes()),
             REGISTRY: registry((src / REGISTRY).read_bytes())}
    for rel in EXCEL:
        check_skill(src / rel)
        path = rel + '/missiles.txt'
        files[path] = missiles((src / path).read_bytes())
    for path, data in files.items():
        target = out / path
        if not args.verify and (not target.is_file() or target.read_bytes() != data):
            target.parent.mkdir(parents=True, exist_ok=True)
            target.write_bytes(data)
        require(target.read_bytes().replace(b'\r\n', b'\n') == data.replace(b'\r\n', b'\n'),
                f'Outdated Frozen Orb data in {target}')
    print('Frozen Galaxy OK. Both missile tables, HD binding, 13 locales and skill damage verified.')


if __name__ == '__main__':
    main()
