"""Generate or check the Skill Evolution essences (including legacy codes).

python -B src/workshop/evolution_items.py ROOT [--out STAGE] [--verify]
ROOT is the checkout or ReimaginedWorkshop.mpq. The optional sparse output
is rooted at STAGE/data. The combat plugin owns drops, the F9 panel claims.
"""
import argparse
import csv
import json
import struct
from pathlib import Path


EXCEL = ('global/excel', 'global/excel/base')
NAMES = 'local/lng/strings/item-names.json'
REGISTRY = 'hd/items/items.json'
HELP = 'WsEvolutionEssenceHelp'
# Five unlocks. Keep ev4/ev5 for pre-Council saves and preserve the ev6 slot.
# Code, English name, German name, native text color, existing Workshop art.
ESSENCES = (
    ('ev1', 'Essence of Zeratul', 'Essenz von Zeratul', '9', 'protoss3'),
    ('ev2', 'Essence of Kerrigan', 'Essenz von Kerrigan', ';', 'zerg3'),
    ('ev3', 'Essence of the Frozen Council', 'Essenz des Frostigen Rates', '1', 'beyond2'),
    ('ev4', "Essence of Anub'arak", "Essenz von Anub'arak", '2', 'breach3'),
    ('ev5', "Essence of Kel'Thuzad", "Essenz von Kel'Thuzad", '3', 'night2'),
    ('ev6', 'Essence of the Lich King', 'Essenz des Lichkönigs', '4', 'night3'),
    ('ev7', 'Essence of Thanos', 'Essenz von Thanos', '8', 'beyond3'),
)
CODES = {row[0] for row in ESSENCES}
ITEM_FIELDS = ('code', 'namestr', 'normcode', 'ubercode', 'ultracode',
               'NightmareUpgrade', 'HellUpgrade')


def require(ok, message):
    if not ok:
        raise ValueError(message)


def table(path):
    return list(csv.DictReader(path.read_text(encoding='utf-8-sig').splitlines(), delimiter='\t'))


def misc(folder):
    for file in ('weapons', 'armor'):
        rows = table(folder / (file + '.txt'))
        require(not CODES.intersection(r['code'].lower() for r in rows), f'Code collision in {file}')
    types = table(folder / 'itemtypes.txt')
    require(not CODES.intersection(r['Code'].lower() for r in types), 'Code collision in itemtypes')
    kind, = (r for r in types if r['Code'] == 'wtrl')
    require(kind['Normal'] == '1' and kind['TreasureClass'] == '0', 'Unexpected seal type')

    path = folder / 'misc.txt'
    raw = path.read_bytes()
    lines = raw.splitlines(keepends=True)
    newline = b'\r\n' if lines[0].endswith(b'\r\n') else b'\n'
    header = lines[0].decode('utf-8-sig').rstrip('\r\n').split('\t')
    rows = table(path)
    # This normal Council fragment cannot be right-clicked, stacked or
    # purchased. Keep its non-equippable type and its legacy item sprite.
    donor, = (r for r in rows if r['code'] == 'Wcd')
    require(donor['type'] == 'wtrl' and donor['invwidth'] == donor['invheight'] == '1'
            and donor['spawnable'] == donor['spelldesc'] == '1', 'Unexpected seal donor')
    for field in ('useable', 'stackable', 'AdvancedStashStackable', 'unique', 'belt',
                  'PermStoreItem', 'multibuy', 'AkaraMin', 'AkaraMax', 'quest'):
        require(donor.get(field) in (None, '', '0'), f'Unexpected seal flag {field}')
    for code, name, *_ in ESSENCES:
        row = dict(donor, name=name, spelldescstr=HELP, dropsound='item_rare')
        row.update(dict.fromkeys(ITEM_FIELDS, code))
        record = '\t'.join(row[k] for k in header).encode('utf-8') + newline
        indices = [i for i, old in enumerate(rows) if old['code'].lower() == code]
        if indices:
            i, = indices
            require(rows[i]['code'] == code and rows[i]['spelldescstr'] == HELP,
                    f'Occupied misc code {code}')
            lines[i + 1] = record
        else:
            require(lines[-1].endswith(b'\n'), 'Expected complete misc row')
            lines.append(record)
    return b''.join(lines)


def encode(entries):
    return json.dumps(entries, ensure_ascii=False, separators=(',', ':')).encode('utf-8')


def names(src):
    rows = json.loads((src / NAMES).read_bytes())
    locales = [k for k in rows[0] if k not in ('id', 'Key')]
    require(len(locales) == 13 and {'enUS', 'deDE'} <= set(locales), 'Missing name locales')
    # D2R displays the last line of a spell description first. Use the actual
    # English panel labels in all locales, including the German tooltip.
    labels = [(code, f'ÿc{color}{en}ÿc0', f'ÿc{color}{de}ÿc0')
              for code, en, de, color, _ in ESSENCES]
    labels.append((HELP,
                   'One point per source, five per hero.\nThe Frozen Council counts as one.\nF9 > Skill Evolution > Claim All\nCarry this essence in your inventory.',
                   'Ein Punkt je Quelle, fünf pro Held.\nDer Frostige Rat zählt als eine Quelle.\nF9 > Skill Evolution > Claim All\nTragt die Essenz im Inventar.'))
    keys = {key.lower() for key, _, _ in labels}
    # 62326 is the shared help text. 62327 already belongs to Strafe.
    ids = (*range(62320, 62326), 62328, 62326)
    for file in (src / NAMES).parent.glob('*.json'):
        if file.name == 'item-names.json':
            continue
        for r in json.loads(file.read_bytes()):
            require(r.get('id') not in ids and r.get('Key', '').lower() not in keys,
                    f'Essence localization conflict in {file}')
    for num, (key, en, de) in zip(ids, labels, strict=True):
        require(max(map(len, (en + '\n' + de).splitlines())) <= 40, key)
        matches = [r for r in rows if r['Key'].lower() == key.lower() or r['id'] == num]
        if matches:
            row, = matches
            require(row['Key'] == key and row['id'] == num, f'Occupied string {key} or {num}')
        else:
            row = {'id': num, 'Key': key}
            rows.append(row)
        row.update({loc: de if loc == 'deDE' else en for loc in locales})
    return encode(rows)


def registry(src):
    rows = json.loads((src / REGISTRY).read_bytes())
    for code, _, _, _, icon in ESSENCES:
        asset = 'uniquecharm/workshop_league_' + icon
        model = json.loads((src / 'hd/items/misc' / (asset + '.json')).read_bytes())
        require(any(p['path'].endswith('/fx_horadric_light.particles')
                    for p in model['dependencies']['particles']), f'No loot beam for {code}')
        for suffix, side in (('.sprite', 98), ('.lowend.sprite', 49)):
            raw = (src / 'hd/global/ui/items/misc' / (asset + suffix)).read_bytes()
            require(struct.unpack_from('<HH4I', raw, 4) == (31, side, side, side, 0, 1)
                    and len(raw) == 40 + side * side * 4, f'Invalid icon {asset}{suffix}')
        matches = [r for r in rows if any(k.lower() == code for k in r)]
        if matches:
            row, = matches
            require(row == {code: {'asset': asset}}, f'Conflicting HD binding for {code}')
        else:
            rows.append({code: {'asset': asset}})
    return encode(rows)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('root', type=Path)
    parser.add_argument('--out', type=Path)
    parser.add_argument('--verify', action='store_true')
    args = parser.parse_args()
    src, dst = args.root / 'data', (args.out or args.root) / 'data'
    require(len(CODES) == len({row[4] for row in ESSENCES}) == 7, 'Seven distinct essences required')
    expected = {f'{rel}/misc.txt': misc(src / rel) for rel in EXCEL}
    expected.update({REGISTRY: registry(src), NAMES: names(src)})
    for rel, data in expected.items():
        target = dst / rel
        if not args.verify and (not target.is_file() or target.read_bytes() != data):
            target.parent.mkdir(parents=True, exist_ok=True)
            target.write_bytes(data)
        actual = target.read_bytes()
        # Live strings may have the same values but a different locale order.
        if rel.endswith('.json'):
            require(json.loads(actual) == json.loads(data), f'Unexpected values in {target}')
        else:
            require(actual == data, f'Unexpected rows in {target}')
    print('PASS. Five rewards, seven supported codes, both item tables, labels, inventory icons and ground beams.')


if __name__ == '__main__':
    main()
