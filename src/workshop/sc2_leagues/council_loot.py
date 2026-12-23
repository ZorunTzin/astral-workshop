"""Create a sparse data overlay for The Frozen Approach. No live or save edits.

python -B council_loot.py DATA OUT
python -B council_loot.py DATA OUT --verify
"""
import argparse
import csv
import json
from pathlib import Path
import struct
import zlib

EXCEL = ('global/excel', 'global/excel/base')
ITEMS = 'hd/items'
GROUND = 'hd/items/misc/uniquecharm'
ART = 'hd/global/ui/items/misc/uniquecharm'
NAMES = 'local/lng/strings/item-names.json'
CODES = ('Wcb', 'Wcd', 'Wca', 'Wcl', 'Wck')
ASSETS = ('orb', 'blood', 'chitin', 'frost', 'key', 'scourge')
TCS = ('Ws Council Knight', 'Ws Council Crypt', 'Ws Council Lich', 'Ws Council Charm')
UID = 'WsCouncilScourge'
PURGE = 'Purge'  # The matching skill and missile are registered by purge_data.py.
PURGE_SLOT = 507
# Use the existing, saved drop-only marker (also used on Annihilus). Its
# reroll restrictions apply to equipment, not charms. The exact unique key
# keeps the upgrade off every other small charm, including the Crown.
PROPS = [('all-stats', '', 3, 5), ('hp', '', 10, 20), ('res-all', '', 3, 5),
         ('dmg-undead', '', 10, 15), ('oskill', PURGE, 1, 1), ('droponly', '', 1, 1)]
PURGE_UPGRADE = ('Workshop The Scourge - unlock Purge', None, {
    'enabled': 1, 'min diff': 0, 'version': 100, 'numinputs': 2,
    'input 1': UID, 'input 2': 'tsc', 'output': 'useitem', 'ilvl': 100,
    # As in forging, op 18 checks the first item's unlayered stat for equality.
    'op': 18, 'param': 442, 'value': 0,
    'mod 1': 'oskill', 'mod 1 param': PURGE_SLOT, 'mod 1 chance': 100, 'mod 1 min': 1, 'mod 1 max': 1,
    'mod 2': 'droponly', 'mod 2 chance': 100, 'mod 2 min': 1, 'mod 2 max': 1,
})
BEAM = 'data/hd/vfx/particles/overlays/object/horadric_light/fx_horadric_light.particles'
# Native label colors and existing red, green, blue and gold floor auras.
# Only the three guaranteed parts and the unique reward are boss drops.
DROPS = {
    'Wcd': ('1', 'league_orb2', GROUND+'/workshop_league_beyond0.json'),
    'Wca': ('2', 'league_orb1', GROUND+'/workshop_league_breach0.json'),
    'Wcl': ('3', 'goblin_glow6', 'hd/overlays/common/wsgoblinglow6.json'),
    UID: ('4', 'goblin_glow0', 'hd/overlays/common/wsgoblinglow0.json'),
}

# Spell descriptions display from bottom to top in D2R.
def tip(*lines):
    return '\n'.join(reversed(lines))


LABELS = {
    'Wcb': ('Portal to the Frozen Approach', 'Portal zum gefrorenen Pass'),
    'WsCouncilEntry': (
        tip('A bell tolls beneath the ice.',
            'At its call, the dead march north.',
            'Three keepers guard the road',
            'to the Frozen Throne.',
            'Transmute alone in Harrogath (Act V).',
            'Follow the road to the red portal.'),
        tip('Unter dem Eis läutet eine Glocke.',
            'Die Toten folgen ihr nach Norden.',
            'Drei Wächter hüten den Weg',
            'zum Frostthron.',
            'Allein in Harrogath (Akt V) umwandeln.',
            'Folgt dem Weg zum roten Portal.')),
    'Wcd': ("Death Knight's Bloodstone", 'Blutstein des Todesritters'),
    'Wca': ("Anub'Arak's Carapace", "Anub'Araks Panzer"),
    'Wcl': ("Kel'Thuzad's Frost Shard", "Kel'Thuzads Frostsplitter"),
    'WsCouncilBlood': (
        tip('Frozen Throne Key  (1/3)', 'Transmute with the Carapace', 'and the Frost Shard.'),
        tip('Schlüssel zum Frostthron  (1/3)', 'Mit Panzer und Frostsplitter', 'im Würfel umwandeln.')),
    'WsCouncilShell': (
        tip('Frozen Throne Key  (2/3)', 'Transmute with the Bloodstone', 'and the Frost Shard.'),
        tip('Schlüssel zum Frostthron  (2/3)', 'Mit Blutstein und Frostsplitter', 'im Würfel umwandeln.')),
    'WsCouncilShard': (
        tip('Frozen Throne Key  (3/3)', 'Transmute with the Bloodstone', 'and the Carapace.'),
        tip('Schlüssel zum Frostthron  (3/3)', 'Mit Blutstein und Panzer', 'im Würfel umwandeln.')),
    'Wck': ('Frozen Throne Key', 'Schlüssel zum Frostthron'),
    'WsCouncilKey': (
        tip('The Council has fallen.', 'The Frozen Throne awaits.', 'Transmute alone in Harrogath (Act V).'),
        tip('Der Rat ist gefallen.', 'Der Frostthron erwartet Euch.', 'Allein in Harrogath (Akt V) umwandeln.')),
    UID: ('The Scourge', 'The Scourge'),
}
HELPS = ('WsCouncilEntry', 'WsCouncilBlood', 'WsCouncilShell', 'WsCouncilShard', 'WsCouncilKey')


def load(path):
    return json.loads(path.read_bytes())


def save(path, data):
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(data)


def dump(path, values):
    save(path, json.dumps(values, ensure_ascii=False, separators=(',', ':')).encode())


def read(path):
    return list(csv.DictReader(path.read_text(encoding='utf-8-sig').splitlines(), delimiter='\t'))


def one(rows, col, key):
    match, = (r for r in rows if r[col] == key)
    return match


def upsert(src, dst, col, entries):
    """Preserve unrelated rows verbatim, including duplicates and expansion markers."""
    lines = src.read_bytes().splitlines(keepends=True)
    keys = lines[0].decode('utf-8-sig').rstrip('\r\n').split('\t')
    idx = keys.index(col)
    for name, template, fields in entries:
        assert not fields.keys() - set(keys), (src, fields.keys() - set(keys))
        def locate(key):
            return [n for n, line in enumerate(lines) if line.split(b'\t')[idx:idx+1] == [key.encode()]]
        vals = [''] * len(keys)
        if template:
            base, = locate(template)
            row = lines[base].decode().rstrip('\r\n').split('\t')
            vals[:len(row)] = row
        vals[idx] = name
        for key, value in fields.items():
            vals[keys.index(key)] = str(value)
        if '*eol' in keys:
            vals[keys.index('*eol')] = '0'
        newline = '\t'.join(vals).encode() + b'\r\n'
        same = locate(name)
        if same:
            n, = same
            lines[n] = newline
        else:
            if not lines[-1].endswith(b'\n'):
                lines[-1] += b'\r\n'
            lines.append(newline)
    save(dst, b''.join(lines))


def excel(src, dst, test_key=False):
    def table(name, col, entries):
        upsert(src / (name+'.txt'), dst / (name+'.txt'), col, entries)

    misc = []
    for i, code in enumerate(CODES):
        fields = dict(name=LABELS[code][0], cost=1000000 if code == 'Wcb' else 1, namestr=code, normcode=code, ubercode=code,
                      ultracode=code, NightmareUpgrade=code, HellUpgrade=code, spelldescstr=HELPS[i])
        if code == 'Wck' and test_key:
            fields.update(AkaraMin=1, AkaraMax=1, AkaraMagicMin=0, AkaraMagicMax=0,
                          PermStoreItem=1, multibuy=1, belt=0)
        elif i:
            fields.update(AkaraMin='', AkaraMax='', AkaraMagicMin='', AkaraMagicMax='',
                          PermStoreItem='', multibuy='', belt=0)
        misc.append((code, 'Wkb', fields))
    table('misc', 'code', misc)
    table('cubemain', 'description', [
        ('Workshop Frozen Approach Portal', 'Workshop Hive Portal',
         {'input 1': CODES[0], 'output': 'Red Portal,lvl=173,qty=1'}),
        ('Workshop Frozen Throne Key', None,
         {'enabled': 1, 'min diff': 0, 'version': 100, 'numinputs': 3,
          'input 1': CODES[1], 'input 2': CODES[2], 'input 3': CODES[3], 'output': CODES[4]}),
        PURGE_UPGRADE,
    ])
    props = {'*ID': 1583, 'code': 'cm1', 'invfile': 'ws_council_scourge', 'lvl req': 85,
             'nolimit': 1, 'lvl': 1}
    for i in range(1, 13):
        prop, param, lo, hi = PROPS[i-1] if i <= len(PROPS) else ('', '', '', '')
        props.update({f'prop{i}': prop, f'min{i}': lo, f'max{i}': hi, f'par{i}': param})
    table('uniqueitems', 'index', [(UID, 'WsHiveHeart', props)])
    # Consecutive, ungrouped TCs matching the caller's boss order. The last kill
    # rolls the fourth TC separately, so a full six-pick table cannot crowd it out.
    tc = [(name, 'Ws Hive Reward', {'Item1': piece})
          for name, piece in zip(TCS[:3], CODES[1:4])]
    tc.append((TCS[3], None, {'Picks': -1, 'NoDrop': 0, 'Item1': UID, 'Prob1': 1}))
    table('treasureclassex', 'Treasure Class', tc)


def display_name(key, value):
    if key not in DROPS:
        return value
    return '\u00ffc'+DROPS[key][0]+value+'\u00ffc0'


def ground_model(src, key):
    base = src / GROUND / 'ws_hive_orb.json'
    if key not in DROPS:
        return base.read_bytes()
    _, aura, template = DROPS[key]
    ground = load(base)
    glow = load(src / template)
    for kind in ('textures', 'models'):
        for dep in glow['dependencies'][kind]:
            if dep not in ground['dependencies'][kind]:
                ground['dependencies'][kind].append(dep)
    # Attach both effects to this drop, so pickup destroys the beam immediately.
    jewel = load(src / DROPS['Wcd'][2])
    for n, (model, path) in enumerate(((jewel, BEAM),
                                      (glow, f'data/hd/vfx/particles/workshop/{aura}.particles'))):
        entity, = (e for e in model['entities']
                   if any(c.get('filename') == path for c in e['components']))
        name = f'council_drop_{key}_{n}'
        entity.update(name=name, id=zlib.crc32(name.encode()))
        for c in entity['components']:
            if c['type'] == 'VfxDefinitionComponent':
                c.update(name=name+'_vfx', hardKillOnDestroy=True)
        ground['entities'].append(entity)
        ground['dependencies']['particles'].append({'path': path})
    return json.dumps(ground, indent=2).encode()


def assets(src, dst):
    from council_art import sprites
    names = load(src / NAMES)
    for n, (key, (english, german)) in enumerate(LABELS.items(), 62016):
        row = next((x for x in names if x['Key'] == key), None)
        if not row:
            row = {'id': n, 'Key': key}
            names.append(row)
        assert row['id'] == n
        for locale in names[0]:
            if locale not in ('id', 'Key'):
                row[locale] = display_name(key, german if locale == 'deDE' else english)
    dump(dst / NAMES, names)
    items = load(src / ITEMS / 'items.json')
    uniques = load(src / ITEMS / 'uniques.json')
    for i, (kind, pair) in enumerate(zip(ASSETS, sprites())):
        basename = 'ws_council_' + kind
        asset = 'uniquecharm/' + basename
        if i < len(CODES):
            items = [x for x in items if CODES[i] not in x] + [{CODES[i]: {'asset': asset}}]
        else:
            uniques = [x for x in uniques if basename not in x] + [
                {basename: dict(normal=asset, uber=asset, ultra=asset)}]
        save(dst / GROUND / (basename+'.json'), ground_model(src, CODES[i] if i < len(CODES) else UID))
        for suffix, rgba in zip(('.sprite', '.lowend.sprite'), pair):
            raw = (src / ART / ('ws_hive_orb'+suffix)).read_bytes()
            assert len(raw) == 40 + len(rgba)
            save(dst / ART / (basename+suffix), raw[:40] + rgba)
    dump(dst / ITEMS / 'items.json', items)
    dump(dst / ITEMS / 'uniques.json', uniques)


def verify(src, dst, test_key=False):
    for prefix in EXCEL:
        def table(t):
            return read(dst / prefix / (t+'.txt'))
        misc, cube, unique, tc = [table(t) for t in ('misc', 'cubemain', 'uniqueitems', 'treasureclassex')]
        for i, code in enumerate(CODES):
            m = one(misc, 'code', code)
            assert m['spelldescstr'] == HELPS[i] and m['namestr'] == code
            assert m['type'] == 'wtrl' and m['stackable'] == '0' and m['spawnable'] == '1'
            if code == 'Wck' and test_key:
                assert m['cost'] == m['AkaraMin'] == m['AkaraMax'] == m['PermStoreItem'] == m['multibuy'] == '1'
                assert m['AkaraMagicMin'] == m['AkaraMagicMax'] == m['belt'] == '0'
            elif i:
                assert not any(m[c] for c in m if c and c.endswith(('Min', 'Max')) and 'Magic' not in c)
                assert not m['PermStoreItem']
            else:
                assert m['cost'] == '1000000'
                assert m['AkaraMin'] == m['AkaraMax'] == m['PermStoreItem'] == '1'
        assert one(cube, 'input 1', CODES[0])['output'] == 'Red Portal,lvl=173,qty=1'
        craft = one(cube, 'output', CODES[4])
        assert craft['enabled'] == '1' and craft['numinputs'] == '3'
        assert [craft[f'input {i}'] for i in range(1,4)] == list(CODES[1:4])
        upgrade = one(cube, 'description', PURGE_UPGRADE[0])
        assert all(upgrade[k] == str(v) for k, v in PURGE_UPGRADE[2].items())
        # The Throne overlay adds the only valid use of the Council key.
        uses = [row for row in cube if any(CODES[4] == row[f'input {i}'] for i in range(1,8))]
        if uses:
            portal, = uses
            assert portal['input 1'] == CODES[4] and portal['numinputs'] == portal['enabled'] == '1'
            assert portal['output'] == 'Red Portal,lvl=174,qty=1'
        u = one(unique, '*ID', '1583')
        assert u['index'] == UID and u['code'] == 'cm1' and u['lvl'] == u['nolimit'] == '1'
        assert u['invfile'] == 'ws_council_scourge' and u['lvl req'] == '85'
        for i, (name, param, lo, hi) in enumerate(PROPS, 1):
            assert (u[f'prop{i}'], u[f'par{i}'], u[f'min{i}'], u[f'max{i}']) == (
                name, param, str(lo), str(hi))
        assert not any(u[f'prop{i}'] for i in range(len(PROPS)+1,13))
        first = tc.index(one(tc, 'Treasure Class', 'Ws Hive Reward')) + 1
        assert tuple(r['Treasure Class'] for r in tc[first:first+4]) == TCS
        for i, r in enumerate(tc[first:first+4]):
            assert not r['group'] and not r['level']
            assert r['NoDrop'] == '0' and r['Prob1'] == '1'
            assert sum(int(r[f'Prob{j}'] or 0) for j in range(1,11)) == -int(r['Picks'])
            if i < 3:
                assert r['Item1'] == CODES[i+1] and r['Rare'] == '800'
                assert [r[f'Item{j}'] for j in range(2,5)] == [
                    'Ws Goblin Crafting Materials', 'Runes 17', 'Act 5 (H) Equip C']
            else:
                assert r['Item1'] == UID and r['Picks'] == '-1'
    names = load(dst / NAMES)
    for i, key in enumerate(LABELS, 62016):
        found, = [x for x in names if x['Key'] == key or x['id'] == i]
        assert found['Key'] == key and found['id'] == i
        for k, text in found.items():
            if k not in ('Key', 'id'):
                assert max(map(len, text.splitlines())) <= 40, (key, text)
                if key in DROPS:
                    assert text == display_name(key, LABELS[key][k == 'deDE']), (key, k)
    for file in (src / NAMES).parent.glob('*.json'):
        if file.name == 'item-names.json':
            continue
        assert not any(62016 <= row.get('id', -1) <= 62026 for row in load(file))
    for i, kind in enumerate(ASSETS):
        basename = 'ws_council_' + kind
        item = i < len(CODES)
        mapping = load(dst / ITEMS / ('items.json' if item else 'uniques.json'))
        key = CODES[i] if item else basename
        entry, = [e[key] for e in mapping if key in e]
        assert entry['asset' if item else 'normal'] == 'uniquecharm/'+basename
        ground = load(dst / GROUND / (basename+'.json'))
        fx = [c for e in ground['entities'] for c in e['components']
              if c['type'] == 'VfxDefinitionComponent']
        label = key if item else UID
        if label in DROPS:
            path = f'data/hd/vfx/particles/workshop/{DROPS[label][1]}.particles'
            assert [c['filename'] for c in fx] == [BEAM, path]
            assert all(c['hardKillOnDestroy'] for c in fx)
            assert len({e['id'] for e in ground['entities']}) == len(ground['entities'])
            assert all({'path': p} in ground['dependencies']['particles'] for p in (BEAM, path))
            assert (src / path.removeprefix('data/')).is_file()
        else:
            assert not fx
        for suffix, size in (('.sprite', 98), ('.lowend.sprite', 49)):
            raw = (dst / ART / (basename+suffix)).read_bytes()
            assert struct.unpack_from('<HH4I', raw, 4) == (31,size,size,size,0,1)
            assert len(raw) == 40+size*size*4 and 0 in raw[43::4] and 255 in raw[43::4]
    print('PASS Council shop, portal 173, 3 guaranteed parts, key recipe, charm, 4 colored names, beams and auras.')


if __name__ == '__main__':
    arg = argparse.ArgumentParser(description=__doc__)
    arg.add_argument('data', type=Path)
    arg.add_argument('out', type=Path)
    arg.add_argument('--verify', action='store_true')
    arg.add_argument('--test-key', action='store_true', help='Local testing only: Akara stocks Wck for 1 gold.')
    ns = arg.parse_args()
    if not ns.verify:
        assert ns.data.resolve() != ns.out.resolve()
        for prefix in EXCEL:
            excel(ns.data / prefix, ns.out / prefix, ns.test_key)
        assets(ns.data, ns.out)
    verify(ns.data, ns.out, ns.test_key)
