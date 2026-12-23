"""Private event for The Shattered Orbit. Run after the Throne and Purge generators.

    python -B src/workshop/sc2_leagues/titan_data.py DATA OUT [--verify] [--complete]

DATA is the existing data directory. OUT is either DATA or a sparse overlay.
Build separately from each install to preserve its unrelated records. A complete
check also requires the independent titan.ds1, HD environment and actor export.
"""
import argparse
import csv
import hashlib
import json
from pathlib import Path
import struct
import sys
import tempfile

from council_loot import ART, BEAM, EXCEL, GROUND, ITEMS, NAMES, dump, load, one, save, tip, upsert
from throne_loot import unique
from throne_spells import ATLAS, WORDS, current

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent))
import evolution_items as essence

TITLE = 'The Shattered Orbit'
BOSS = 'Thanos, the Mad Titan'
ORB = 'Wto'
CHARM = 'WsTitanGlove'
TC = 'Ws Titan Reward'
SNAP = 'Infinity Snap'
KEY = 'ws_titan_snap'
SLOT = 416
ICON = 20
MONSTERS = 'hd/character/monsters.json'
MONSTER_WORDS = 'local/lng/strings/monsters.json'
UNITS = ('ws_titan', 'ws_titan_echo')
# Keep a single art source for the live atlas and the sparse overlay.
ICON_DIR = HERE / 'titan_icons'
OLD_PAIR = {
    # The unoccupied frames and our own initial test pair are both safe to update.
    '.sprite': ('3a9411e8a6128eb69424d13197d04549e755359a5a1fe21c8ebebd4e7a7551f1',
                'e4a1da5f5ba1d083240d6551396bf4d9213e72572379501e0d59113d7ec06721'),
    '.lowend.sprite': ('a66edaaf31cfb058eef2eff3ecbb1f010c7c36384df0be82f05c66dc1518b1dc',
                       'b8f024c8e2eab893c6ef05b15ac5c2a58b73da7e72612f512f7d276f55011750'),
}
# The three saved tree rolls use channel 13 (outgoing), 15 (incoming, shared
# with the Crown) and 0 (normal cooldown recovery). The DLL shows their rolls.
POWERS = [
    ('ws-tree', 13, 20, 13), ('move2', 10, 17, ''), ('ws-tree', 7, 13, 15),
    ('hp%', 10, 17, ''), ('ws-tree', 7, 10, 0), ('allskills', 2, 2, ''),
    ('oskill', 1, 1, SNAP),
]
# Six ordinary picks plus the separate offset +1 F9 roll. The fallback keeps
# the Mythical chance at one in three at every /players setting.
LOOT = [
    ('Ws Titan Mythical', 1, [('Ws Mythical Pool', 1), ('Act 5 (H) Equip C', 2)]),
    (TC, -6, [(CHARM, 1), ('Ws Titan Mythical', 1), ('Ws Throne Runes', 1),
              ('Ws Throne Orbs', 1), ('Ws Goblin Crafting Materials', 2)]),
    ('Ws Evolution ev7', -1, [('ev7', 1)]),
]
TEXTS = {
    NAMES: [
        (62329, ORB, 'Infinity Orb', 'Infinity Orb'),
        (62330, 'WsOrbitHelp',
         tip('Transmute alone in Harrogath (Act V).', 'Open a portal to the Shattered Orbit.',
             'Only Purge can wound Thanos.', 'Bring The Scourge and bind Purge.', 'Defeat him within 180 seconds.'),
         tip('Allein in Harrogath (Akt V) umwandeln.', 'Öffnet ein Portal zur Splitterbahn.',
             'Nur Läuterung verwundet Thanos.', 'Tragt The Scourge und belegt eine', 'Taste mit Läuterung. Zeitlimit 180 Sek.')),
        (62331, 'WsOrbit', TITLE, 'Die Splitterbahn'),
        (62332, CHARM, 'The Infinity Gauntlet', 'Der Infinity-Handschuh'),
    ],
    # Use the same on-hover name so only the visual tells reveal the echo.
    MONSTER_WORDS: [(62333, 'WsOrbitLord', BOSS, 'Thanos, der verrückte Titan')],
    WORDS: [
        (62334, 'WsSnap', SNAP, SNAP),
        (62335, 'WsSnapSheet', 'Infinity Snap (25 yards)', 'Infinity Snap (25 Meter)'),
        (62336, 'WsSnapShort',
         'Kill half the normal enemies within\n25 yards at random.\nCooldown 60 seconds',
         'Tötet zufällig die Hälfte aller\nnormalen Gegner im Umkreis von\n25 Metern. Abklingzeit 60 Sekunden'),
        (62337, 'WsSnapLong',
         'Kill half the normal enemies within\n25 yards at random.\nElites and bosses are unaffected.\nCooldown 60 seconds',
         'Tötet zufällig die Hälfte aller\nnormalen Gegner im Umkreis von\n25 Metern. Elitegegner und Bosse\nsind immun. Abklingzeit 60 Sekunden'),
    ],
}


def rows(path):
    # Some monster and TC tables contain non-UTF8 comments. Inspect identifiers
    # only, while upsert() preserves every unrelated byte, including comments.
    return list(csv.DictReader(path.read_text(encoding='utf-8-sig', errors='replace').splitlines(),
                               delimiter='\t'))


def excel(src, out):
    def table(name):
        return rows(src / (name+'.txt'))

    def put(name, col, records, serial=None):
        path = src / (name+'.txt')
        target = out / path.name
        if serial:
            old = rows(path)
            last = max(int(r[serial]) for r in old if (r[serial] or '').isdigit())
            for key, _, fields in records:
                n = fields[serial]
                if any(r[col] == key or r[serial] == str(n) for r in old):
                    assert one(old, serial, str(n))[col] == key, (name, n)
                else:
                    assert last+1 == n, (name, n, last)
                    last = n
        upsert(target if target.exists() else path, target, col, records)

    for name, col, num, fields in [
        ('levels', 'Id', '175', dict(Name=TITLE, Portal=1, Position=1, LevelName='WsOrbit',
                                     LevelEntry='WsOrbit', LevelWarp='WsOrbit')),
        ('lvlprest', 'Def', '1114', dict(Name=TITLE, File1='Workshop/titan.ds1', Scan=1)),
    ]:
        old = one(table(name), col, num)
        assert old['Name'] in ('Workshop Sanctum Reserve', TITLE), old['Name']
        put(name, col, [(num, num, fields)])

    # titan_combat.h runs the ranged brain, including distance and facing.
    # TH has an A2 gauntlet animation but no native Vampire SC missile slots.
    # Leave the native brain off so it cannot override a telegraphed spell.
    donor = 'ws_frozen_king'
    base = one(table('monstats'), 'Id', donor)
    actors, models = [], []
    for i, unit in enumerate(UNITS):
        settings = {'*hcIdx': 1880+i, 'BaseId': unit, 'MonStatsEx': unit, 'AI': '',
                    'NameStr': 'WsOrbitLord', 'lUndead': '', 'isMelee': '', 'Crit': 0,
                    'Velocity': 3, 'Run': 4, 'DamageRegen': 0}
        if not i:
            # Double the base speed once. Both the spawn bonus and echoes stay as before.
            settings.update(Velocity=6, Run=8, rangedtype=1)
        for col in base:
            if col.startswith('TreasureClass'):
                settings[col] = '' if i else TC
            if col.startswith(('aip', 'aidel')):
                settings[col] = ''
            if col.startswith(('ToBlock', 'Drain', 'A1MinD', 'A1MaxD', 'A2MinD', 'A2MaxD',
                               'A1TH', 'A2TH')) or (i and col.startswith('Exp')):
                settings[col] = 0
        actors.append((unit, donor, settings))
        models.append((unit, donor, {'*hcIdx': 897+i, 'corpseSel': 0, 'revive': 0,
                                     'restore': 0, 'deadCol': 0, 'mGH': 0, 'mKB': 0}))
    put('monstats', 'Id', actors, '*hcIdx')
    put('monstats2', 'Id', models, '*hcIdx')

    # The unique oskill's parameter is a nine-bit skill id. Never renumber
    # class skills or grow the save width. The donor has no table consumers.
    skills = table('skills')
    assert skills[SLOT]['skill'] in ('Goatman Stun', SNAP) and skills[SLOT]['*Id'] == str(SLOT)
    assert not any(c['IconCel'] in (str(ICON), str(ICON+1)) and c['skilldesc'] != KEY
                   and c['SkillPage'] in ('', '0') for c in table('skilldesc'))
    for stat in ('item_nonclassskill', 'item_nonclassskill_display'):
        spec = one(table('itemstatcost'), 'Stat', stat)
        assert all(SLOT < 1 << int(spec[c]) for c in ('Save Param Bits', 'Send Param Bits'))
    put('skills', '*Id', [(str(SLOT), None, dict(
        skill=SNAP, skilldesc=KEY, srvdofunc=18, aurastate=KEY, auralencalc=1,
        stsound='sorceress_cast_lightning', castoverlay='light_cast_1', range='none',
        anim='SC', seqtrans='SC', monanim='xx', reqlevel=1, maxlvl=1, restrict=1,
        localdelay=1500, globaldelay=0, leftskill=1, rightskill=1, interrupt=1, InGame=1,
        startmana=0, minmana=0, manashift=8, mana=0, lvlmana=0, HitShift=8, SrcDam=0))])
    put('states', 'state', [(KEY, 'ws_hungers', {'*ID': 395, 'skill': SNAP})], '*ID')
    put('skilldesc', 'skilldesc', [(KEY, None, {'IconCel': ICON, 'str name': 'WsSnap',
        'str alt': 'WsSnapSheet', 'str short': 'WsSnapShort', 'str long': 'WsSnapLong'})])

    for name, codefield in [('misc', 'code'), ('weapons', 'code'), ('armor', 'code'), ('itemtypes', 'Code')]:
        for m in table(name):
            if (m[codefield] or '').lower() == ORB.lower():
                assert name == 'misc' and m['spelldescstr'] == 'WsOrbitHelp'
    save(out/'misc.txt', essence.misc(src))
    put('misc', 'code', [(ORB, 'Wcb', dict(name='Infinity Orb', cost=1000000, namestr=ORB,
        normcode=ORB, ubercode=ORB, ultracode=ORB, NightmareUpgrade=ORB, HellUpgrade=ORB,
        spelldescstr='WsOrbitHelp', belt=0))])
    put('cubemain', 'description', [('Workshop Shattered Orbit Portal', 'Workshop Throne Portal',
                                     {'input 1': ORB, 'output': 'Red Portal,lvl=175,qty=1'})])
    put('uniqueitems', 'index', [unique(CHARM, 'WsHiveHeart', 1586, 'ws_titan_glove', 99,
                                        POWERS, carry1=1116)], '*ID')
    records = []
    for name, picks, pool in LOOT:
        fields = {'Picks': picks, 'NoDrop': 0}
        if picks != -1:
            fields['Rare'] = 800
        for n, (item, weight) in enumerate(pool, 1):
            fields[f'Item{n}'] = item
            fields[f'Prob{n}'] = weight
        records.append((name, None, fields))
    put('treasureclassex', 'Treasure Class', records)


def strings(src, out):
    files = {f.name: f for f in (src/Path(NAMES).parent).glob('*.json')}
    expected = {(i, key): Path(file).name for file, entries in TEXTS.items() for i, key, *_ in entries}
    ids = {i for i, _ in expected}
    keys = {k.lower() for _, k in expected}
    for path in files.values():
        for r in load(path):
            if r.get('id') in ids or r.get('Key', '').lower() in keys:
                assert expected.get((r['id'], r['Key'])) == path.name, (path, r['Key'])
    for rel, entries in TEXTS.items():
        labels = json.loads(essence.names(src)) if rel == NAMES else load(src/rel)
        for i, key, en, de in entries:
            assert max(map(len, (en+'\n'+de).splitlines())) <= 40, key
            matches = [r for r in labels if r['Key'] == key]
            if matches:
                row, = matches
            else:
                row = dict(id=i, Key=key)
                labels.append(row)
            for loc in labels[0]:
                if loc not in ('id', 'Key'):
                    row[loc] = de if loc == 'deDE' else en
            assert len(row) == 15
        if rel == WORDS:
            raw = json.dumps(labels, ensure_ascii=False, indent=2)+'\n'
            save(out/rel, raw.replace('\n', '\r\n').encode())
        else:
            dump(out/rel, labels)


def bindings(src, out):
    monsters = load(src/MONSTERS)
    for name in UNITS:
        assert monsters.setdefault(name, name) == name
    dump(out/MONSTERS, monsters)
    for key, name, file, donor in [(ORB, 'ws_titan_orb', 'items', 'ws_hive_orb'),
                                    ('ws_titan_glove', 'ws_titan_glove', 'uniques', 'ws_council_scourge')]:
        rel = f'{ITEMS}/{file}.json'
        entries = json.loads(essence.registry(src)) if key == ORB else load(src/rel)
        asset = 'uniquecharm/'+name
        value = {'asset': asset} if key == ORB else dict.fromkeys(('normal', 'uber', 'ultra'), asset)
        existing = [r for r in entries if any(k.lower() == key.lower() for k in r)]
        if existing:
            assert existing == [{key: value}]
        else:
            entries.append({key: value})
        dump(out/rel, entries)
        # Reuse the unique-item gold beam; it vanishes when the charm is picked up.
        ground = (src/GROUND/(donor+'.json')).read_bytes()
        if key != ORB:
            assert any(effect['path'] == BEAM for effect in json.loads(ground)['dependencies']['particles'])
        save(out/GROUND/(name+'.json'), ground)


def icons(src, out):
    for suffix, before in OLD_PAIR.items():
        low = suffix.startswith('.lowend')
        side = 49 if low else 98
        for name, scale in [('ws_titan_orb', 1), ('ws_titan_glove', 2)]:
            art = (ICON_DIR/(name+suffix)).read_bytes()
            assert art[:4] == b'SpA1' and len(art) == 40 + side*side*scale*4
            assert struct.unpack_from('<HH4I', art, 4) == (31, side, side, side*scale, 0, 1)
            assert min(art[43::4]) == 0 and max(art[43::4]) == 255, name
            save(out/ART/(name+suffix), art)
        pair = (ICON_DIR/(KEY+suffix)).read_bytes()
        atlas = bytearray((src/(ATLAS+suffix)).read_bytes())
        cell, height = (66, 65) if low else (132, 130)
        width = 62*cell
        assert pair[:4] == atlas[:4] == b'SpA1'
        assert struct.unpack_from('<HH4I', pair, 4) == (31, cell, cell*2, height, 0, 2)
        assert struct.unpack_from('<HH4I', atlas, 4) == (31, cell, width, height, 0, 62)
        assert len(atlas) == 40+width*height*4 and len(pair) == 40+cell*height*8
        pos = range(40+4*cell*ICON, len(atlas), 4*width)
        old = b''.join(atlas[i:i+8*cell] for i in pos)
        assert old == pair[40:] or hashlib.sha256(old).hexdigest() in before, 'Occupied Snap frames'
        active = inactive = 0
        for y, start in enumerate(pos):
            row = pair[40+y*cell*8:40+(y+1)*cell*8]
            active += sum(row[:4*cell])
            inactive += sum(row[4*cell:])
            atlas[start:start+8*cell] = row
        assert active > inactive > 0
        save(out/(ATLAS+suffix), atlas)


def check_tables(dst):
    def table(name):
        return rows(dst/(name+'.txt'))

    level = one(table('levels'), 'Id', '175')
    preset = one(table('lvlprest'), 'LevelId', '175')
    assert level['LevelName'] == level['LevelEntry'] == level['LevelWarp'] == 'WsOrbit'
    assert [level[k] for k in ('Layer', 'Act', 'OffsetX', 'OffsetY', 'NumMon')] == ['73', '4', '3675', '2000', '0']
    assert preset['File1'] == 'Workshop/titan.ds1' and preset['Def'] == '1114'
    assert level['Portal'] == level['Position'] == preset['Scan'] == '1'
    for diff in ('', '(N)', '(H)'):
        assert level['MonLvlEx'+diff] == '120'
        assert level['SizeX'+diff] == level['SizeY'+diff] == preset['SizeX'] == preset['SizeY'] == '32'
    for i, unit in enumerate(UNITS):
        actor = one(table('monstats'), '*hcIdx', str(1880+i))
        model = one(table('monstats2'), '*hcIdx', str(897+i))
        assert actor['Id'] == actor['BaseId'] == actor['MonStatsEx'] == model['Id'] == unit
        assert actor['Code'] == 'TH' and actor['boss'] == actor['killable'] == '1' and not actor['AI']
        assert (actor['Velocity'],actor['Run']) == (('3','4') if i else ('6','8'))
        assert actor['rangedtype'] == ('' if i else '1') and not actor['isMelee']
        assert all(model['m'+mode] == '1' for mode in ('A1','A2','NU','WL','DT','DD'))
        assert {v for k, v in actor.items() if k.startswith('TreasureClass')} == {'' if i else TC}
        if i:
            assert all(v == '0' for k,v in actor.items() if k.startswith('Exp'))

    orb = one(table('misc'), 'code', ORB)
    assert orb['cost'] == '1000000'
    assert orb['AkaraMin'] == orb['AkaraMax'] == orb['PermStoreItem'] == '1'
    assert orb['namestr'] == ORB and orb['spelldescstr'] == 'WsOrbitHelp'
    recipe = one(table('cubemain'), 'input 1', ORB)
    assert recipe['enabled'] == recipe['numinputs'] == '1'
    assert recipe['output'] == 'Red Portal,lvl=175,qty=1'
    charm = one(table('uniqueitems'), 'carry1', '1116')
    assert charm['index'] == CHARM and charm['*ID'] == '1586' and charm['code'] == 'cm2'
    assert charm['lvl req'] == '99' and charm['spawnable'] == '0'
    for i, (prop, lo, hi, param) in enumerate(POWERS, 1):
        assert tuple(charm[k+str(i)] for k in ('prop','min','max','par')) == (prop,str(lo),str(hi),str(param))
    snap = one(table('skills'), 'skill', SNAP)
    desc = one(table('skilldesc'), 'skilldesc', KEY)
    assert snap['*Id'] == str(SLOT) and snap['srvdofunc'] == '18' and snap['localdelay'] == str(60*25)
    assert one(table('states'), '*ID', '395')['state'] == snap['skilldesc'] == snap['aurastate'] == KEY
    assert desc['IconCel'] == str(ICON) and desc['str alt'] == 'WsSnapSheet' and not desc['descdam']
    classes = table('treasureclassex')
    index = {r['Treasure Class']: i for i,r in enumerate(classes)}
    for name, picks, pool in LOOT:
        entry = one(classes, 'Treasure Class', name)
        assert int(entry['Picks']) == picks and entry['NoDrop'] == '0'
        for i, (item, odds) in enumerate(pool, 1):
            assert entry[f'Item{i}'] == item and entry[f'Prob{i}'] == str(odds)
            assert item in (CHARM, 'ev7') or index[item] < index[name]
    assert index['Ws Evolution ev7'] == index[TC]+1
    assert sum(CHARM in r.values() for r in classes) == sum('ev7' in r.values() for r in classes) == 1


def complete(src, out):
    ds1 = current(src, out, 'global/tiles/workshop/titan.ds1').read_bytes()
    assert struct.unpack_from('<3I', ds1) == (18, 32, 32)
    landing = 21*33+21
    assert struct.unpack_from('<I', ds1, 32+4*landing)[0] == 0x82100081
    assert struct.unpack_from('<I', ds1, 32+4*(1089+landing))[0] == 10
    assert struct.unpack_from('<I', ds1, 32+4*(2178+landing))[0]
    assert load(current(src, out, 'hd/env/preset/workshop/titan.json'))['entities']
    for name in UNITS:
        actor = load(current(src, out, 'hd/character/enemy/'+name+'.json'))
        assert actor['name'] == name and actor['entities']


def apply(src, out, verify, full):
    # Build and validate the entire diff in a scratch directory before writing.
    with tempfile.TemporaryDirectory(prefix='titan-') as d:
        stage = Path(d)
        for rel in EXCEL:
            excel(src/rel, stage/rel)
            check_tables(stage/rel)
        strings(src, stage)
        bindings(src, stage)
        icons(src, stage)
        if full:
            complete(src, out)
        files = [p for p in stage.rglob('*') if p.is_file()]
        for path in files:
            rel = path.relative_to(stage)
            if verify:
                original = current(src, out, rel)
                if not original.is_file() or original.read_bytes() != path.read_bytes():
                    raise ValueError(f'Unexpected file {original}')
            elif not (out/rel).is_file() or (out/rel).read_bytes() != path.read_bytes():
                save(out/rel, path.read_bytes())
        print('PASS Thanos, Shattered Orbit, Infinity Orb, Infinity Snap, Gauntlet, ev7, both atlases, '
              f'both Excel trees and {len(files)} data files' + (' including actor and DS1 checks.' if full else '.'))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('data', type=Path)
    parser.add_argument('out', type=Path)
    parser.add_argument('--verify', action='store_true')
    parser.add_argument('--complete', action='store_true')
    args = parser.parse_args()
    apply(args.data, args.out, args.verify, args.complete)
