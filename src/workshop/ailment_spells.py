"""Generate the spell allowlist, native skill tooltips and optional player audit.

Run after class, evolution and item skill generators:
    python -B src/workshop/ailment_spells.py . --audit ../Zauberstatus.md
    python -B src/workshop/ailment_spells.py . --check

The public skill ID is authoritative. Never infer eligibility solely from the
animation, damage type, missile name, cast speed or a weapon's added damage.
"""
import argparse
import csv
import json
from pathlib import Path


CLASSES = {
    'ama': 'Amazon', 'sor': 'Sorceress', 'nec': 'Necromancer', 'pal': 'Paladin',
    'bar': 'Barbarian', 'dru': 'Druid', 'ass': 'Assassin', 'war': 'Warlock',
    '': 'Oskills',
}
KINDS = ('fire', 'ltng', 'cold', 'mag', 'pois', '')
STATUS = ('Ignited', 'Shocked', 'Frostbite', 'Destabilized', 'Decaying', 'Fractured')

# One roll type per spell. Mixed physical/fire casts use the skill's EType.
# Reference rates per hit before the single-shot and area spell adjustment.
# Poison Volley is the direct poison spell in slot 83, not a corpse spell or a
# weapon attack. Its legacy SrcDam column is not an eligibility predicate.
REFERENCE_CHANCES = (
    {41: 12, 47: 10, 51: 3, 56: 25, 74: 12, 225: 4, 229: 10, 234: 4,
     244: 4, 251: 8, 380: 12, 394: 7, 398: 8, 401: 12, 481: 10, 482: 3, 483: 25},
    {38: 4, 42: 6, 48: 8, 53: 6},
    {45: 10, 55: 8, 59: 4, 64: 2, 230: 6, 245: 5, 253: 4, 476: 20},
    {67: 4, 84: 8, 93: 12, 101: 8, 112: 6, 121: 8, 384: 6, 395: 8,
     399: 4, 402: 6, 475: 4},
    {83: 6, 92: 8},
    {130: 6, 154: 8, 240: 8},
)
# Six or more independent shots or repeated impacts in a developed base
# spell. A single wave, wall or chain counts as one cast pattern. Items
# and evolutions do not change the rate used by the base skill tooltip.
BARRAGES = frozenset({
    38, 59, 64,      # Charged Bolt, Blizzard, Frozen Orb
    67, 121, 130,    # Teeth, Fist of the Heavens, Howl
    225, 234, 240, 244,  # Firestorm, Fissure, Storm Seeds, Volcano
    253, 399, 475, 481,  # Ice Barrage, Miasma Chain, Starfall, Hellflare
})
CHANCES = tuple({sid: rate if sid in BARRAGES else 2 * rate
                 for sid, rate in group.items()} for group in REFERENCE_CHANCES)
SPELLS = {sid: (kind, chance) for kind, group in enumerate(CHANCES)
          for sid, chance in group.items()}

# Explicit negative decisions too. A new class skill or item-granted active
# skill should fail the audit until its actual source of damage is reviewed.
EXCLUDED = {
    'Waffenangriff': [
        6, 7, 10, 11, 12, 14, 15, 16, 19, 20, 21, 22, 24, 25, 26, 27, 30, 31, 34, 35,
        49, 73, 96, 97, 106, 107, 111, 116, 126, 134, 136, 137, 139, 140, 141, 143,
        144, 147, 151, 152, 232, 233, 238, 242, 243, 248, 254, 255, 259, 260, 269,
        270, 274, 275, 280, 388, 390, 391, 392, 461, 464, 493, 678, 727,
    ],
    'Passiv': [
        9, 13, 23, 29, 33, 37, 61, 63, 65, 69, 71, 72, 79, 89, 100, 105, 127,
        128, 129, 135, 145, 148, 153, 252, 265, 374, 378, 383, 397,
    ],
    'Beschwörung': [
        32, 44, 62, 70, 75, 78, 80, 85, 88, 90, 94, 95, 110, 133, 222, 226, 227,
        231, 236, 237, 241, 246, 247, 268, 279, 355, 373, 376, 377, 382, 677,
    ],
    'Buff oder Reservierung': [
        8, 17, 18, 28, 40, 46, 50, 52, 57, 58, 60, 68, 103, 109, 117, 131, 138,
        149, 155, 224, 235, 239, 249, 250, 257, 258, 263, 267, 276, 277, 278,
        381, 385, 386, 387, 389, 670, 672, 674, 728,
    ],
    'Formwechsel': [36, 39, 43, 150, 221, 223, 228, 462],
    'Aura': [98, 99, 102, 104, 108, 113, 114, 115, 118, 119, 120, 122, 123, 124, 125],
    'Fluch': [66, 76, 77, 81, 82, 86, 87, 91],
    'Falle': [256, 261, 262, 264, 266, 271, 272, 273],
    'Bewegung': [54, 132, 429],
    'Kein direkter Schaden': [142, 146, 393, 396, 411],
    'Dämonenbefehl': [375, 379],
    'Ausgelöste Explosion': [400],
    'Sofortige Tötung': [416],
    'Fester Purge-Schaden': [507],
    'Begleitender Kältesturm': [731],
}
REASONS = {sid: why for why, ids in EXCLUDED.items() for sid in ids}
TEXT_PREFIX = 'WsSpellBase'
TEXT_START = 62430
# The original six labels keep their IDs. Reuse the same base wording on
# spells whose lingering ground effects have a separate trigger rule.
WALL_SKILLS = {51, 482}
IMPACT_SKILLS = {56, 483, 476, 229, 398}
TEXT_VARIANTS = tuple((kind, None) for kind in range(len(STATUS))) + (
    (0, 'wall'), (0, 'impact'), (2, 'impact'),
)


def tooltip_key(sid):
    kind, _ = SPELLS[sid]
    rule = 'wall' if sid in WALL_SKILLS else 'impact' if sid in IMPACT_SKILLS else None
    return TEXT_PREFIX + str(TEXT_VARIANTS.index((kind, rule)))


PER_TARGET = {
    'enUS': 'every 0.52 s per target', 'deDE': 'je Ziel alle 0,52 s',
    'frFR': 'toutes les 0,52 s par cible', 'esES': 'cada 0,52 s por objetivo',
    'esMX': 'cada 0.52 s por objetivo', 'itIT': 'ogni 0,52 s per bersaglio',
    'ptBR': 'a cada 0,52 s por alvo', 'plPL': 'co 0,52 s na cel',
    'ruRU': 'раз в 0,52 с на цель', 'jaJP': '敵ごとに0.52秒に1回',
    'koKR': '대상마다 0.52초에 한 번', 'zhCN': '每个目标每0.52秒一次',
    'zhTW': '每個目標每0.52秒一次',
}
IMPACT_ONLY = {
    'enUS': 'main hit only', 'deDE': 'nur Haupttreffer',
    'frFR': 'impact principal uniquement', 'esES': 'solo el impacto principal',
    'esMX': 'solo el impacto principal', 'itIT': 'solo colpo principale',
    'ptBR': 'apenas o impacto principal', 'plPL': 'tylko główne trafienie',
    'ruRU': 'только основной удар', 'jaJP': '直撃時のみ', 'koKR': '직접 적중 시에만',
    'zhCN': '仅限直接命中', 'zhTW': '僅限直接命中',
}
SUFFIXES = {'wall': PER_TARGET, 'impact': IMPACT_ONLY}

# Format 36 supplies exactly one integer. Keep the percent escape in each
# locale and identify the unmodified base chance separately from gear bonuses.
LOCALES = {
    'enUS': ('%d%% base chance to {0}', ('Ignite', 'Shock', 'inflict Frostbite',
             'Destabilize', 'inflict Decay', 'Fracture')),
    'deDE': ('%d %% Grundchance auf {0}', ('Entzünden', 'Schock', 'Frostbrand',
             'Destabilisierung', 'Verfall', 'Bruch')),
    'frFR': ('%d %% de chance de base de {0}', ('brûler', 'électrocuter', 'causer des engelures',
             'déstabiliser', 'décomposer', 'fracturer')),
    'esES': ('%d %% de probabilidad base de {0}', ('incendiar', 'electrocutar', 'causar congelación',
             'desestabilizar', 'causar deterioro', 'fracturar')),
    'esMX': ('%d %% de probabilidad base de {0}', ('incendiar', 'electrocutar', 'causar congelación',
             'desestabilizar', 'causar deterioro', 'fracturar')),
    'itIT': ('%d%% di probabilità base di {0}', ('incendiare', 'folgorare', 'assiderare',
             'destabilizzare', 'causare decadimento', 'fratturare')),
    'ptBR': ('%d%% de chance base de {0}', ('incendiar', 'eletrocutar', 'causar queimadura de frio',
             'desestabilizar', 'causar decomposição', 'fraturar')),
    'plPL': ('%d%% bazowej szansy na {0}', ('podpalenie', 'porażenie', 'odmrożenie',
             'destabilizację', 'rozkład', 'złamanie')),
    'ruRU': ('Базовый шанс {0} %d%%', ('поджога', 'шока', 'обморожения',
             'дестабилизации', 'разложения', 'перелома')),
    'jaJP': ('{0}の基本発生率 %d%%', ('発火', '感電', '凍傷', '不安定化', '腐敗', '骨折')),
    'koKR': ('{0} 기본 확률 %d%%', ('점화', '감전', '동상', '불안정화', '부패', '골절')),
    'zhCN': ('{0}基础几率 %d%%', ('点燃', '感电', '冻伤', '失稳', '腐朽', '骨折')),
    'zhTW': ('{0}基礎機率 %d%%', ('點燃', '感電', '凍傷', '失穩', '腐朽', '骨折')),
}


def require(condition, *message):
    if not condition:
        raise ValueError(' '.join(map(str, message)))


def read_table(path):
    with path.open(encoding='utf-8-sig', newline='') as f:
        return list(csv.DictReader(f, delimiter='\t', quoting=csv.QUOTE_NONE))


def audit_skills(excel, skills):
    player = {i for i, s in skills.items() if s['charclass']}
    lookup = {name.casefold(): i for i, s in skills.items() for name in (s['skill'], str(i))}
    for name in ('uniqueitems', 'sets', 'setitems', 'runes', 'cubemain', 'magicprefix', 'magicsuffix'):
        for row in read_table(excel / (name + '.txt')):
            cells = list(row.values())
            for kind, key in zip(cells, cells[1:]):
                if kind in ('oskill', 'charged') and key:
                    require(key.casefold() in lookup, 'unknown item skill', name, key)
                    player.add(lookup[key.casefold()])
    require(len(SPELLS) == sum(map(len, CHANCES)), 'duplicate spell')
    require(BARRAGES <= SPELLS.keys(), 'unknown barrage', sorted(BARRAGES - SPELLS.keys()))
    require(len(REASONS) == sum(map(len, EXCLUDED.values())), 'duplicate exclusion')
    require(not SPELLS.keys() & REASONS.keys(), 'conflicting classifications')
    delta = player ^ (SPELLS.keys() | REASONS.keys())
    require(not delta, 'review changed player skills', sorted(delta))
    for sid, (kind, chance) in SPELLS.items():
        s = skills[sid]
        require(s['EType'] == KINDS[kind] and 0 < chance <= 50, 'element or chance', sid)
        require(s['InGame'] == '1' and s['rightskill'] == '1' and s['skilldesc'], 'unusable', sid)
        require(s['anim'] in ('SC', 'S2', 'SQ') and s['srvdofunc'] not in ('23', '30', '45', '157'),
                'attack, curse, trap or sigil', sid)
        for field in ('summon', 'pettype', 'passive', 'aura', 'aurastate', 'requiresweapon', 'SrcDam'):
            if field == 'SrcDam' and sid == 83:
                require(s['srvmissilea'] == 'poison_shot', 'Poison Volley changed')
            elif field == 'pettype' and sid == 380:
                # Blood Boil costs the demon life. The player casts the blast.
                require(s['pettype'] == 'demon' and s['requirespettype'] == '1', 'Blood Boil changed')
            elif field == 'aurastate' and sid == 384:
                # This state drives the cast's delayed hits on hexed enemies.
                require(s['aurastate'] == 'eldritchblastperiodic', 'Eldritch Blast changed')
            else:
                require(s[field] in ('', '0'), sid, 'unexpected', field)


# Some handlers choose adjacent rows by index instead of spelling them all
# out in SubMissile. Also include the private burn tick for Conflagration.
EXTRA = {
    41: ('workshop_conflagration_tick',),
    48: ('nova1', 'nova2'),
    53: ('chainlightning2',),
    59: ('blizzard2', 'blizzard3', 'blizzard4'),
    74: ('corpseexplosion',),
    121: ('handofgod',),
    234: ('erruption crack 2',),
    395: ('miasmaboltdot',),
    475: ('wsmyth_blizzard2', 'wsmyth_blizzard3', 'wsmyth_blizzard4'),
}


def missile_mapping(skills, rows):
    missiles = {r['Missile'].casefold(): r for r in rows if r['Missile']}
    links = ('SubMissile1', 'SubMissile2', 'SubMissile3', 'HitSubMissile1',
             'HitSubMissile2', 'HitSubMissile3', 'HitSubMissile4')
    owners = {}
    for sid in SPELLS:
        todo = [skills[sid]['srvmissile' + suffix] for suffix in ('', 'a', 'b', 'c')]
        todo.extend(EXTRA.get(sid, ()))
        seen = set()
        while todo:
            name = todo.pop().casefold()
            if not name or name in seen:
                continue
            seen.add(name)
            row = missiles[name]
            todo.extend(row[k] for k in links)
            # ExplosionMissile is visual and often shared with weapon attacks.
            if not any(row[k] for k in ('pSrvDoFunc', 'pSrvHitFunc', 'pSrvDmgFunc')):
                continue  # e.g. the purely client-side blood splashes from Corpse Explosion
            owners.setdefault(int(row['*ID']), set()).add(sid)
        if not seen:
            require(sid in (42, 230, 240, 380), 'no spell projectile', sid)
    # meteorfire is also used by Flame Wave. It needs parent provenance.
    overlap = {mid: ids for mid, ids in owners.items() if len(ids) > 1}
    require(overlap == {240: {56, 398}}, 'review shared missiles', overlap)
    unique = {mid: next(iter(ids)) for mid, ids in owners.items() if len(ids) == 1}
    roots = {}
    for sid in SPELLS:
        if not skills[sid]['srvdofunc']:
            primary = skills[sid]['srvmissile'].casefold()
            require(primary in missiles, 'missing direct cast missile', sid)
            mid = int(missiles[primary]['*ID'])
            require(unique.get(mid) == sid, 'ambiguous direct cast missile', sid, mid)
            roots[sid] = mid
    return unique, roots


def header(mapping, roots, names):
    out = ['#pragma once', '// Generated by src/workshop/ailment_spells.py. Edit the generator.',
           'namespace Ailments {', 'struct Spell { int id, kind, chance; };',
           'inline constexpr Spell Spells[] = {']
    for sid, (kind, chance) in sorted(SPELLS.items()):
        out.append(f'    {{{sid}, {kind}, {chance}}}, // {names[sid]}')
    out.extend(['};', '''inline constexpr const Spell* spell(int id) noexcept {
    int lo = 0, hi = sizeof(Spells) / sizeof(*Spells);
    while (lo < hi) {
        const int mid = (lo + hi) / 2;
        if (Spells[mid].id == id) return &Spells[mid];
        if (Spells[mid].id < id) lo = mid + 1;
        else hi = mid;
    }
    return nullptr;
}
// Only a candidate for a verified player cast. Item procs and weapon
// evolutions can spawn identical missiles and must be filtered separately.
inline constexpr int missileSkill(int missileId) noexcept {
    switch (missileId) {'''])
    for sid in sorted(set(mapping.values())):
        cases = ' '.join(f'case {mid}:' for mid in sorted(mapping) if mapping[mid] == sid)
        out.append(f'    {cases} return {sid}; // {names[sid]}')
    out.extend(['    default: return -1;', '    }', '}',
                '// Only these spells bypass the server cast function. Never',
                '// infer a fresh player cast from a delayed child missile.',
                'inline constexpr bool directRoot(int skill, int missile) noexcept {',
                '    switch (skill) {'])
    for sid, mid in sorted(roots.items()):
        out.append(f'    case {sid}: return missile == {mid}; // {names[sid]}')
    out.extend(['    default: return false;', '    }', '}', '} // namespace Ailments', ''])
    return '\n'.join(out)


def update_desc(path, skills, labels):
    rows = read_table(path)
    require(all(None not in r and None not in r.values() for r in rows), path, 'malformed row')
    desc = {r['skilldesc']: r for r in rows}
    names = {sid: labels[desc[skills[sid]['skilldesc']]['str name']] for sid in SPELLS.keys() | REASONS.keys()}
    # Remove our own lines before recomputing. No other line may be replaced.
    fields = ('line', 'texta', 'textb', 'calca', 'calcb')
    for d in rows:
        for j in range(1, 6):
            if d[f'dsc2texta{j}'].startswith(TEXT_PREFIX):
                for field in fields:
                    d[f'dsc2{field}{j}'] = ''
    for sid, (kind, chance) in SPELLS.items():
        d = desc[skills[sid]['skilldesc']]
        if sid == 475:
            # This clone of Blizzard inherits a duplicate cold line, although
            # Starfall and all four impact missiles deal only magic damage.
            require(d['desctexta1'] in ('StrSkill4', 'StrSkill39') and d['desctexta2'] in ('StrSkill6', ''),
                    'review changed Starfall tooltip')
            d['desctexta1'] = 'StrSkill39'
            for field in fields:
                d['desc' + field + '2'] = ''
        j = next((i for i in range(1, 6) if not any(d[f'dsc2{k}{i}'] for k in fields)), None)
        require(j, 'no free skill description line', sid)
        d[f'dsc2line{j}'] = '36'
        d[f'dsc2texta{j}'] = tooltip_key(sid)
        d[f'dsc2calca{j}'] = str(chance)
    for sid in names:
        d = desc[skills[sid]['skilldesc']]
        matches = [(d[f'dsc2texta{j}'], d[f'dsc2calca{j}']) for j in range(1, 6)
                   if d[f'dsc2texta{j}'].startswith(TEXT_PREFIX)]
        expected = [(tooltip_key(sid), str(SPELLS[sid][1]))] if sid in SPELLS else []
        require(matches == expected, 'wrong tooltip', sid, matches)
    lines = ['\t'.join(rows[0]), *('\t'.join(row.values()) for row in rows)]
    return '\r\n'.join(lines) + '\r\n', names


def update_strings(folder):
    strings = []
    labels = {}
    for path in folder.glob('*.json'):
        entries = json.loads(path.read_bytes())
        labels.update({r['Key']: r['enUS'] for r in entries if 'Key' in r and 'enUS' in r})
        if path.name == 'skills.json':
            strings = entries
        for r in entries:
            index = int(r.get('id', -1)) - TEXT_START
            if 0 <= index < len(TEXT_VARIANTS) or r.get('Key', '').startswith(TEXT_PREFIX):
                require(path.name == 'skills.json' and 0 <= index < len(TEXT_VARIANTS)
                        and r['Key'] == TEXT_PREFIX + str(index),
                        'language ID collision', path, r['id'])
    languages = [k for k in strings[0] if k not in ('id', 'Key')]
    require(set(languages) == LOCALES.keys(), 'review locale coverage')
    for suffix in SUFFIXES.values():
        require(suffix.keys() == LOCALES.keys(), 'review trigger rule translations')
    for index, (kind, rule) in enumerate(TEXT_VARIANTS):
        row = {'id': TEXT_START + index, 'Key': TEXT_PREFIX + str(index)}
        for language in languages:
            template, terms = LOCALES[language]
            row[language] = template.format(terms[kind])
            if rule:
                row[language] += ' (' + SUFFIXES[rule][language] + ')'
            require(row[language].count('%d') == row[language].count('%%') == 1, 'format', language)
        matches = [i for i, r in enumerate(strings) if r['Key'] == row['Key']]
        require(len(matches) <= 1, 'duplicate string', row['Key'])
        if matches:
            strings[matches[0]] = row
        else:
            strings.append(row)
    return (json.dumps(strings, ensure_ascii=False, indent=2) + '\n').replace('\n', '\r\n'), labels


def player_audit(skills, names):
    salvos = sorted(names[i] for i in BARRAGES)
    lines = ['# Statuschancen der Zauber', '',
             'Die Tabelle zeigt die Grundchance vor Boni durch Ausrüstung und Astralbaum. '
             'Nur selbst gewirkte Schadenszauber lösen einen Status aus. '
             'Ein automatisch ausgelöster Zauber zählt auch dann nicht, wenn er hier eine Chance hat.', '',
             'Die Grundchance wurde für ' + str(len(SPELLS) - len(BARRAGES)) + ' Zauber verdoppelt. '
             'Wegen ihrer vielen Geschosse oder Einschläge behalten '
             + ', '.join(salvos[:-1]) + ' und ' + salvos[-1] + ' die bisherige Chance pro Treffer.', '',
             'Fissure heißt in den Spieldaten Eruption. Bei gemischtem Feuer- und physischem Schaden '
             'zählt nur Feuer. Der Schaden eines Zaubers löst höchstens einen Statustyp aus. '
             'Eine Kombo verbraucht beide beteiligten Effekte.', '',
             'Fire Wall und Trang-Oul’s Burning Shroud würfeln je Ziel höchstens einmal alle 0,52 Sekunden '
             '(13 Frames). Bei Meteor, Trang-Oul’s Doomfall, Comet, Molten Boulder und Flame Wave '
             'zählt nur der Haupttreffer. Die zurückbleibenden Bodenflächen lösen keinen Status aus.', '']
    for cls, title in CLASSES.items():
        ids = sorted((i for i in names if skills[i]['charclass'] == cls), key=lambda i: names[i].casefold())
        lines += [f'## {title} ({sum(i in SPELLS for i in ids)} von {len(ids)})',
                  '', '| Skill | Grundchance | Status oder Ausschlussgrund |', '|---|---:|---|']
        for sid in ids:
            info = '— | ' + REASONS[sid] if sid in REASONS else f'{SPELLS[sid][1]} % | {STATUS[SPELLS[sid][0]]}'
            lines.append(f'| {names[sid]} | {info} |')
        lines.append('')
    return '\n'.join(lines)


def generate(root, check=False, audit=None):
    excel = root / 'data/global/excel'
    locale = root / 'data/local/lng/strings'
    texts, labels = update_strings(locale)
    outputs = {locale / 'skills.json': texts}
    for folder in (excel, excel / 'base'):
        skills = {int(s['*Id']): s for s in read_table(folder / 'skills.txt') if s['*Id'].isdigit()}
        audit_skills(folder, skills)
        missiles, roots = missile_mapping(skills, read_table(folder / 'missiles.txt'))
        desc = folder / 'skilldesc.txt'
        outputs[desc], names = update_desc(desc, skills, labels)
        if folder == excel:
            expected = missiles, roots, names
        else:
            require(expected == (missiles, roots, names), 'base and current tables disagree')
    outputs[root / 'src/workshop/combat/ailment_spells.h'] = header(missiles, roots, names)
    if audit:
        outputs[audit] = player_audit(skills, names)
    for path, text in outputs.items():
        data = text.encode('utf-8')
        if path.is_file() and path.read_bytes() == data:
            continue
        require(not check, 'generated file missing or stale', path)
        path.write_bytes(data)
    print(f'{len(names)} reviewed skills, {len(SPELLS)} spells, {len(missiles)} missiles, '
          f'{len(LOCALES)} locales, both Excel trees.')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('root', type=Path)
    parser.add_argument('--check', action='store_true')
    parser.add_argument('--audit', type=Path)
    args = parser.parse_args()
    generate(args.root, args.check, args.audit)
