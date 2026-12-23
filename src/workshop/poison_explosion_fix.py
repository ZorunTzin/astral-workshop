"""Use the existing poison volley with the cast path of the weapon-based Quake."""
import argparse
import csv
import json
from pathlib import Path


# Leave damage, Pierce, hit chance, proc budget, mana and F9 count untouched.
# The two start handlers are ammunition checks. Client and server must agree.
CAST = {
    'srvstfunc': '', 'cltstfunc': '', 'ItemCltCheckStart': '',
    'itypea1': '', 'itypea2': '', 'itypea3': '',
    'anim': 'SC', 'seqtrans': 'SC', 'range': 'none', 'UseAttackRate': '',
}
# Keep the table identifiers stable for saves, synergies and chance-to-cast items.
# Each locale provides the skill name, shared short/long description and suffix.
LABELS = {
    'enUS': ('Poison Volley', 'hurl a volley of poison spikes', 'of Poison Volley'),
    'deDE': ('Giftsalve', 'Schleudert eine Salve aus Giftstacheln.', 'der Giftsalve'),
    'zhTW': ('毒刺齊射', '射出一波毒刺。', '毒刺齊射之'),
    'esES': ('Salva venenosa', 'Lanza una salva de púas venenosas.', 'de Salva venenosa'),
    'esMX': ('Salva venenosa', 'Lanza una salva de púas venenosas.', 'de salva venenosa'),
    'frFR': ('Salve empoisonnée', 'Lance une salve de pointes empoisonnées.', 'de salve empoisonnée'),
    'itIT': ('Salva Velenosa', 'Scaglia una raffica di aculei velenosi.', 'della Salva Velenosa'),
    'koKR': ('맹독 가시 일제 사격', '맹독 가시를 한꺼번에 발사합니다.', '맹독 가시 일제 사격의'),
    'plPL': ('Trująca Salwa', 'Miota salwę trujących kolców.', 'Trującej Salwy'),
    'jaJP': ('ポイズン・ボレー', '毒の棘を一斉に放つ。', 'ポイズン・ボレーの'),
    'ptBR': ('Salva Venenosa', 'Lança uma saraivada de espinhos venenosos.', 'da Salva Venenosa'),
    'ruRU': ('Ядовитый залп', 'Выпускает залп ядовитых шипов.', 'ядовитого залпа'),
    'zhCN': ('毒刺齐射', '射出一波毒刺。', '毒刺齐射之'),
}


def verify(row, **expected):
    for k, v in expected.items():
        if row[k] != v:
            raise ValueError(f'Poison Volley: {k}={row[k]!r}, expected {v!r}')


def read_one(path, field, key):
    with path.open(encoding='utf-8-sig', newline='') as stream:
        row, = (r for r in csv.DictReader(stream, delimiter='\t') if r[field] == key)
    return row


def table(folder):
    path = folder / 'skills.txt'
    lines = path.read_bytes().splitlines(keepends=True)
    head = lines[0].decode('utf-8-sig').rstrip('\r\n').split('\t')
    index, = (i for i, line in enumerate(lines) if line.startswith(b'Poison Explosion\t'))
    body = lines[index].rstrip(b'\r\n')
    row = dict(zip(head, body.decode('utf-8').split('\t'), strict=True))
    verify(row, **{'*Id': '83'}, charclass='nec', skilldesc='poison explosion',
           srvdofunc='8', cltdofunc='17', SrcDam='128', EType='pois',
           srvmissilea='poison_shot', srvmissileb='poison_shot',
           cltmissilea='poison_shot', cltmissileb='poison_shot',
           calc1="(1+min(((lvl-1)/par5),4))+3*skill('Workshop Evo 83'.clc4)", Param5='6')
    verify(read_one(folder / 'missiles.txt', '*ID', '786'), Missile='poison_shot',
           Skill='Poison Explosion', pSrvDmgFunc='1', dParam1='50')
    # Display the actual count from calc1 (1–5 base, 4–8 evolved).
    verify(read_one(folder / 'skilldesc.txt', 'skilldesc', row['skilldesc']),
           desccalca5='clc1', **{'str long': 'skillld83'})
    row.update(CAST)
    lines[index] = '\t'.join(row[k] for k in head).encode() + lines[index][len(body):]
    return path, b''.join(lines)


def labels(path, fields, indent):
    data = path.read_bytes()
    rows = json.loads(data)
    for key, column in fields.items():
        row, = (r for r in rows if r['Key'] == key)
        row.update({locale: values[column] for locale, values in LABELS.items()})
    newline = '\r\n' if b'\r\n' in data else '\n'
    text = json.dumps(rows, indent=indent, ensure_ascii=False).replace('\n', newline)
    if data.endswith(b'\n'):
        text += newline
    return path, text.encode('utf-8-sig' if data.startswith(b'\xef\xbb\xbf') else 'utf-8')


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('root', type=Path)
    parser.add_argument('--check', action='store_true')
    args = parser.parse_args()
    data = args.root / 'data'
    excel = data / 'global/excel'
    strings = data / 'local/lng/strings'
    skills = {'skillname83': 0, 'skillan83': 0, 'skillsd83': 1, 'skillld83': 1}
    for path, target in [table(excel), table(excel / 'base'),
                         labels(strings / 'skills.json', skills, 2),
                         labels(strings / 'item-nameaffixes.json', {'of Poison Explosion': 2}, 4)]:
        if path.read_bytes() != target:
            if args.check:
                raise ValueError(f'Poison Volley not up to date in {path}')
            path.write_bytes(target)
    print('PASS: Poison Volley cast, weapon scaling, F9 projectile count and localized descriptions.')


if __name__ == '__main__':
    main()
