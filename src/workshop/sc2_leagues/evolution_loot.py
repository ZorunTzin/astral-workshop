"""Append the seven private evolution rewards in both Excel variants.

python -B evolution_loot.py ROOT [--out STAGE] [--verify]
ROOT contains data/. --out is a sparse overlay. Verification reads staged
tables first, then ROOT, and also checks the item records from misc.txt.
"""
import argparse
import csv
from pathlib import Path
import re


BOSSES = (
    ('ws_regent', 'Ws Regent Reward', 'ev1'),
    ('ws_blades', 'Ws Hive Reward', 'ev2'),
    ('ws_council_dk', 'Ws Council Knight', 'ev3'),
    ('ws_council_anub', 'Ws Council Crypt', 'ev4'),
    ('ws_council_lich', 'Ws Council Lich', 'ev5'),
    ('ws_frozen_king', 'Ws Throne Reward', 'ev6'),
    ('ws_titan', 'Ws Titan Reward', 'ev7'),
)


def require(condition, message):
    if not condition:
        raise ValueError(message)


def catalog(src, overlay, name):
    path = overlay / name if (overlay / name).is_file() else src / name
    with path.open(encoding='latin1', newline='') as f:
        return list(csv.DictReader(f, delimiter='\t'))


def build(src, overlay, verify):
    path = overlay / 'treasureclassex.txt'
    original = (path if verify and path.is_file() else src / path.name).read_bytes()
    newline = b'\r\n' if b'\r\n' in original else b'\n'
    header, *rows = original.decode('latin1').splitlines()
    fields = header.split('\t')
    names = [row.split('\t', 1)[0] for row in rows]
    require(fields[0] == 'Treasure Class' and fields[-1] == '*eol', header)
    header_cpp = Path(__file__).with_suffix('.h').read_text(encoding='utf-8')
    offsets = re.search(r'Offsets\[\] = \{([0-9, ]+)\}', header_cpp)
    require(offsets, 'Missing evolution_loot.h offsets')
    distances = list(map(int, offsets[1].split(',')))
    monsters = catalog(src, overlay, 'monstats.txt')
    items = catalog(src, overlay, 'misc.txt') if verify else []
    appended = []
    for (boss, reward, code), delta in zip(BOSSES, distances, strict=True):
        actor, = (r for r in monsters if r['Id'] == boss)
        tcs = [v for k, v in actor.items() if k and k.startswith('TreasureClass')]
        require(tcs and set(tcs) == {reward}, (boss, tcs))
        require(names.count(reward) == 1, reward)
        if verify:
            item, = (r for r in items if r['code'] == code)
            require(item['spawnable'] == '1' and item['type'] == 'wtrl', code)
        name = f'Ws Evolution {code}'
        values = {'Treasure Class': name, 'Picks': '-1', 'NoDrop': '0',
                  'Item1': code, 'Prob1': '1', '*eol': '0'}
        row = '\t'.join(values.get(k, '') for k in fields)
        if name not in names and not verify:
            names.append(name)
            rows.append(row)
            appended.append(row)
        require(names.count(name) == 1, name)
        index = names.index(name)
        require(index == names.index(reward) + delta, f'{reward} -> {name} offset')
        require(rows[index] == row, f'{name} must always select just {code}')
        require(sum(code in r.split('\t') for r in rows) == 1, f'{code} in other TCs')
    if appended:
        # Preserve every byte of the original rows, including the 6-pick
        # rewards and the Council's separate final charm.
        original += b'' if original.endswith(b'\n') else newline
        original += newline.join(s.encode('ascii') for s in appended) + newline
    return path, original


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('root', type=Path)
    parser.add_argument('--out', type=Path)
    parser.add_argument('--verify', action='store_true')
    args = parser.parse_args()
    tables = [build(args.root / rel, (args.out or args.root) / rel, args.verify)
              for rel in ('data/global/excel', 'data/global/excel/base')]
    if not args.verify:
        for path, data in tables:
            path.parent.mkdir(parents=True, exist_ok=True)
            if not path.exists() or path.read_bytes() != data:
                path.write_bytes(data)
    print('PASS: seven private boss rewards and relative offsets in both Excel variants.')


if __name__ == '__main__':
    main()
