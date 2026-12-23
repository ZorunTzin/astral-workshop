"""Verify evolution_catalog.h against a checkout or installed .mpq root."""
import argparse
import csv
import json
import re
from collections import Counter
from pathlib import Path


CLASSES = ('ama', 'sor', 'nec', 'pal', 'bar', 'dru', 'ass', 'war')
COUNTS = (21, 15, 18, 9, 14, 13, 19, 12)
# Explicit opt-ins beyond regular attacks. Check each cast route against the
# native tables instead of opening the catalog to every buff, pet or curse.
# Skill ID -> (server handler, summon, caster state, target state)
SPECIAL_CASTS = {
    54: (27, '', '', ''),
    62: (144, 'hydra1', '', ''),
    68: (18, '', 'bonearmor', ''),
    78: (60, 'bonewall', '', ''),
    88: (62, 'bonewall', '', ''),
    86: (59, '', '', 'attract'),
    81: (61, '', '', 'confuse'),
    **{sid: (30, '', '', state) for sid, state in {
        66: 'amplifydamage', 76: 'fmmp_soul_harvest_mark', 77: 'weaken',
        82: 'lifetap', 87: 'decrepify', 91: 'lowerresist'}.items()},
    **{sid: (45, summon, '', '') for sid, summon in {
        256: 'workshop_gravity_trap', 261: 'chargeboltsentry', 262: 'wakeofdestruction',
        264: 'snowlashsentry', 266: 'workshop_atmg_sentry', 271: 'lightningsentry',
        272: 'flameburstsentry', 273: 'glacialburstsentry'}.items()},
}
# Missile, damage skill, server hit and damage, client flight and hit.
# Empty cells in missiles.txt are zero. Bonus shots use explicit publication.
PAYLOADS = {
    'Magic': (27, 6, 0, 0, 1, 0),
    'Fire': (62, 47, 1, 0, 1, 1),
    'Ice': (261, 64, 13, 0, 1, 14),
    'Spear': (192, 84, 0, 0, 18, 24),
    'Spark': (90, 48, 0, 0, 1, 10),
    'Poison': (118, 92, 0, 0, 1, 0),
    'Quake': (1025, 137, 0, 0, 1, 0),
    'Thunder': (98, 601, 0, 0, 8, 0),
    'Flame': (58, 593, 0, 0, 1, 0),
    'Bone': (114, 67, 0, 0, 1, 0),
    'Spike': (96, 55, 13, 0, 1, 14),
    'Holy': (55, 101, 7, 15, 1, 9),
    'Hammer': (92, 112, 0, 5, 1, 0),
}


def check(ok, *context):
    if not ok:
        raise ValueError(' '.join(map(str, context)))


def catalog(path):
    text = path.read_text(encoding='utf-8-sig')
    bolts = re.search(r'enum class Bolt\s*\{([^}]+)\}', text).group(1)
    check([b.strip() for b in bolts.split(',')] == list(PAYLOADS)+['None'], 'Bolt enum changed')
    entries = re.findall(r'\{(\d+),(\d+),"([^"]+)",".*?",".*?",Pattern::(\w+),Bolt::(\w+),(\d+)(?:,(\d+))?\}', text)
    ids = {int(row[0]) for row in entries}
    classes = [int(row[1]) for row in entries]
    check(len(ids) == len(entries) == text.count('Pattern::') == sum(COUNTS), 'Missing or duplicate skills')
    check(SPECIAL_CASTS.keys() <= ids, 'Missing opt-ins', SPECIAL_CASTS.keys() - ids)
    check(classes == sorted(classes) and Counter(classes) == dict(enumerate(COUNTS)), 'Class order/count')
    check({r[4] for r in entries} <= PAYLOADS.keys() | {'None'}, 'Unknown payload')
    check({int(r[0]) for r in entries if r[3]=='PerArrow'}=={26}, 'Strafe must trigger per projectile')
    from evolution_tuning import changes
    check({int(r[0]) for r in entries if r[3]=='Native'}==set(changes)-{26}, 'Native evolution list')
    check({int(r[0]) for r in entries if r[3] == 'Galaxy'} == {64}, 'Galaxy must use Frozen Orb')
    check(next(r[3] for r in entries if r[0]=='384')=='Native', 'Eldritch Blast uses its own leech')
    for sid, _, name, pattern, _, count, pct in entries:
        check(25 <= int(pct or 100) <= 200, name, 'invalid damage multiplier')
        if pattern == 'Converge':
            check(int(count) >= 4 and int(count) % 2 == 0, name, 'uneven convergence')
        if sid == '64':
            check(not pct, 'Frozen Orb uses its own native damage path')
    return entries


def validate_routes(entries, skills, missiles):
    # Guard the animation fallback, ground aim and cooldown decisions against
    # changes to the runtime tables, including the expansion/base variants.
    folder = Path(__file__).parent / 'combat'
    src = (folder / 'evolution_combat.h').read_text(encoding='utf-8-sig')
    test = (folder / 'evolution_combat_test.cpp').read_text(encoding='utf-8-sig')
    casts = test.split('int,int> spells[] = {')[1].split('};')[0]
    handlers = dict(re.findall(r'\{(\d+),(\d+)\}', casts))
    melee = set(re.findall(r'case (\d+):', src.split('constexpr bool melee(')[1].split('default:')[0]))
    modes = {}
    code = src.split('constexpr unsigned castMode(')[1].split('default:')[0]
    for group, mode in re.findall(r'((?:case \d+:\s*)+)return (\d+);', code):
        modes.update({sid: int(mode) for sid in re.findall(r'case (\d+):', group)})
    by_anim = {'SC': 10, 'A1': 7, 'A2': 8, 'TH': 11, 'S2': 14, 'SQ': 18}
    direct = {sid: mid for mid, sid in re.findall(r'case (\d+):id=(\d+);break;', src)}
    for sid, _, name, *_ in entries:
        if sid in melee or sid == '64':
            continue
        row = skills[sid]
        check(modes.get(sid, 10) == by_anim[row['anim']], name, 'wrong casting mode')
        if row['srvdofunc']:
            check(handlers.get(sid) == row['srvdofunc'], name, 'server handler changed')
        else:
            check(sid in direct and missiles[direct[sid]]['Missile'] == row['srvmissile'], name, 'primary missile')
    aims = re.findall(r'\{(\d+),(\d+),(true|false)\}', src.split('constexpr Aim aims[]=')[1].split('};')[0])
    check(aims and len(direct) == 7, 'missing cast bindings')
    check({('253','896','false'),('388','706','false')} <= set(aims), 'missing directed bonus shots')
    for sid, mid, center in aims:
        row, m = skills[sid], missiles[mid]
        check(m['Missile'] in {row[k] for k in ('srvmissile', 'srvmissilea', 'srvmissileb', 'srvmissilec')},
              sid, mid, 'wrong aim missile')
        check((int(m['Vel'] or 0) == 0) == (center == 'true'), sid, mid, 'aim type changed')
    bite = skills['238']
    check(bite['HitFlags'] == '2' and bite['EType'] == 'pois' and bite['range'] == 'h2h',
          'revisit Rabies hit guard')
    for mid, expected in ((1025, 8), (27, 4), (62, 4), (192, 4), (90, 4), (114, 4)):
        m = missiles[str(mid)]
        check(m['NextHit'] == '1' and int(m['NextDelay']) == expected, mid, 'revisit volley spacing')


def validate(folder, entries, names, hd):
    def table(name, key):
        with (folder / (name + '.txt')).open(encoding='utf-8-sig', newline='') as f:
            return {r[key]: r for r in csv.DictReader(f, delimiter='\t')}

    skills, desc = table('skills', '*Id'), table('skilldesc', 'skilldesc')
    states, missiles = table('states', 'state'), table('missiles', '*ID')
    validate_routes(entries, skills, missiles)
    positions = set()
    for sid, cls, name, pattern, bolt, count, pct in entries:
        s = skills[sid]
        d = desc[s['skilldesc']]
        check(s['charclass'] == CLASSES[int(cls)] and names[d['str name']] == name,
              sid, name, 'class or name mismatch', names[d['str name']])
        valid_count=(bolt=='None' and count=='0' and not pct) if pattern=='Native' else bolt in PAYLOADS and 1<=int(count)<=16
        check(s['InGame'] == s['rightskill'] == '1' and valid_count,
              sid, name, 'not playable or invalid projectile count')
        pos = (cls, d['SkillPage'], d['SkillRow'], d['SkillColumn'])
        check(all(pos) and pos not in positions, name, 'bad tree position', pos)
        positions.add(pos)
        for field in ('passive', 'passivestate', 'aura', 'TargetPet', 'TargetAlly'):
            check(s[field] in ('', '0'), name, 'forbidden skill flag', field)
        special = SPECIAL_CASTS.get(int(sid))
        if special:
            actual = (int(s['srvdofunc']), s['summon'], s['aurastate'], s['auratargetstate'])
            check(actual == special, sid, name, 'cast binding changed', actual)
            if special[0] == 45:
                check(s['pettype'] == 'assassintrap', name, 'expected a sentry')
            continue
        for field in ('summon', 'pettype', 'summode'):
            check(s[field] in ('', '0'), name, 'forbidden skill flag', field)
        for field in ('aurastate', 'auratargetstate'):
            check(not s[field] or states[s[field]]['curse'] != '1', name, 'curse state')
        # Handler 18 is also used for timed buffs. These five direct attacks
        # are implemented in the Workshop plugin. Charge-up states are valid.
        fn = s['srvdofunc']
        check(fn not in ('23', '30', '116') and (fn != '18' or int(sid) in {19, 230, 240, 275, 678}),
              name, 'buff, curse or transformation')
        check(fn != '157' or s['auratargetstate'] == 'sigildeath', name, 'non-damaging sigil')
        # Static Field, Corpse Explosion, Smite and the two kicks get their
        # damage from native handlers instead of a normal skill damage column.
        check(int(sid) in {42, 74, 97, 255, 260} or
              any(s[k] not in ('', '0') for k in ('MaxDam', 'EMax', 'SrcDam', 'srvmissile', 'srvmissilea')),
              name, 'no attack or missile')

    for bolt, (mid, sid, *handlers) in PAYLOADS.items():
        m, s = missiles[str(mid)], skills[str(sid)]
        check(m['Skill'] == s['skill'] and s['InGame'] == '1' and
              (int(s['EMax'] or 0) > 0 or int(s['SrcDam'] or 0) > 0), bolt, 'damage binding')
        # Poison Nova now has two flight times. Its unevolved range is 30.
        reach=m['Range']
        if bolt=='Poison':
            check(reach=="(30)+15*skill('Workshop Evo 92'.clc4)",bolt,'flight time')
            reach='30'
        check(m['pSrvDoFunc'] == '1' and m['CollideType'] == '3' and
              min(int(reach),int(m['Vel']),int(m['Size'])) > 0, bolt, 'not a direct projectile')
        fields = ('pSrvHitFunc', 'pSrvDmgFunc', 'pCltDoFunc', 'pCltHitFunc')
        check([int(m[k] or 0) for k in fields] == handlers, bolt, 'native handlers changed')
        check(m['ClientSend'] != '1', bolt, 'client publication changed')
        check(hd.get(m['Missile']) not in (None, '', 'null'), bolt, 'missing HD visual')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('root', type=Path)
    parser.add_argument('--catalog', type=Path, default=Path(__file__).with_name('evolution_catalog.h'))
    args = parser.parse_args()
    data = args.root / 'data'
    entries = catalog(args.catalog)
    names = {r['Key']: r.get('enUS') for f in (data / 'local/lng/strings').glob('*.json')
             for r in json.loads(f.read_bytes()) if 'Key' in r}
    hd = json.loads((data / 'hd/missiles/missiles.json').read_bytes())
    for rel in ('global/excel', 'global/excel/base'):
        validate(data / rel, entries, names, hd)
    print(f'PASS. {len(entries)} class skills across eight classes, 13 damage and HD missile bindings, both Excel trees.')
