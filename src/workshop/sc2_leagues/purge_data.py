"""Generate The Scourge's selectable Purge skill after council_loot.py.

python -B purge_data.py DATA OUT [--verify]

Only the native projectile and its visuals live here. The runtime applies
the fixed burn on contact, including against otherwise invulnerable targets.
"""
import argparse
import hashlib
import struct
import json
from pathlib import Path

from council_loot import (EXCEL, PROPS, PURGE, PURGE_SLOT as SLOT, PURGE_UPGRADE, UID,
                          dump, load, one, read, save, upsert)
from throne_spells import ATLAS, REGISTRY, WORDS, current


# Native oskills only have 9 parameter bits. The Maghda aura was retired
# in dec10_fixes.py. Reuse its slot without moving any other saved skills.
MISSILE = 1187
KEY = 'ws_purge'
SKILL = dict(skill=PURGE, skilldesc=KEY, srvmissile=KEY, cltmissile=KEY,
             stsound='paladin_holybolt_cast', castoverlay='cast_undead',
             range='none', anim='SC', seqtrans='SC', monanim='xx',
             reqlevel=1, maxlvl=1, restrict=1, localdelay=125, globaldelay=0,
             leftskill=1, rightskill=1, interrupt=1, InGame=1,
             startmana=0, minmana=0, manashift=8, mana=0, lvlmana=0,
             HitShift=8, SrcDam=0)

# Standard straight shot, no piercing, healing, multishot, splash or weapon
# damage. Use Holy Bolt's presentation only, including its legacy animation.
SHOT = {'*ID': MISSILE, 'Skill': PURGE, 'pSrvDoFunc': 1, 'pCltDoFunc': 1,
        'Vel': 8, 'MaxVel': 8, 'Range': 100, 'InitSteps': 1, 'Activate': 0,
        'CollideType': 3, 'CollideKill': 1, 'LastCollide': 1, 'ClientCol': 1,
        'Size': 1, 'NoMultiShot': 1, 'SrcDamage': 0, 'ResultFlags': 4,
        'Light': 7, 'Red': 255, 'Green': 218, 'Blue': 138, 'Trans': 1,
        'CelFile': 'HolyBoltMissile', 'LoopAnim': 1, 'animrate': 1024,
        'AnimLen': 16, 'AnimSpeed': 16, 'NumDirections': 1,
        'TravelSound': 'paladin_holybolt_1', 'HitSound': 'paladin_holybolt_impact_1'}
# Paired active/disabled art. Page-based skills use class-specific atlases.
# Keep the general atlas at 62 frames (8,184 pixels in HD).
ICON = 16
ORIGINAL = {
    '.sprite': '06e0d2501c4099ef646e06aece3068f72d037f887d1a4d223ed126f4c13b750f',
    '.lowend.sprite': '10472e23d5ce5bcbe1fc4b4e39dc53c4557e18a463edb660ad4e4b6526aabe49',
}


def icons(src, out, verify):
    for suffix, old_hash in ORIGINAL.items():
        name = ATLAS + suffix
        raw = bytearray(current(src, out, name).read_bytes())
        art = Path(__file__).with_name('purge_icon' + suffix).read_bytes()
        v, cell, width, height, _, count = struct.unpack_from('<HH4I', raw, 4)
        assert raw[:4] == art[:4] == b'SpA1' and v == 31 and count == 62 and width == cell*count
        assert (cell, height) == ((132, 130) if suffix == '.sprite' else (66, 65))
        assert struct.unpack_from('<HH4I', art, 4) == (31, cell, 2*cell, height, 0, 2)
        assert len(raw) == 40 + 4*width*height and len(art) == 40 + 8*cell*height
        offsets = range(40 + ICON*cell*4, len(raw), width*4)
        pair = cell*8
        actual = b''.join(raw[i:i+pair] for i in offsets)
        if actual == art[40:]:
            continue
        if verify or hashlib.sha256(actual).hexdigest() != old_hash:
            raise ValueError(f'Unexpected Purge frames in {name}')
        for y, start in enumerate(offsets):
            raw[start:start+pair] = art[40+y*pair:40+(y+1)*pair]
        save(out/name, raw)


DESC = {'IconCel': ICON, 'str name': 'WsPurge', 'str alt': 'WsPurge',
        'str short': 'WsPurgeDesc', 'str long': 'WsPurgeDesc'}
LABELS = {
    'enUS': ('Purge', 'Hurl a slow-moving projectile that\nburns even invulnerable enemies for\n10,000 damage over 2 seconds.\nCooldown 5 seconds'),
    'deDE': ('Läuterung', 'Schleudert ein langsames Geschoss,\ndas selbst unverwundbaren Gegnern\nin 2 Sekunden 10.000 Brandschaden\nzufügt. Abklingzeit 5 Sekunden'),
    'esES': ('Purga', 'Lanza un proyectil lento que quema\nincluso a enemigos invulnerables e\ninflige 10.000 de daño en 2 segundos.\nReutilización de 5 segundos'),
    'esMX': ('Purga', 'Lanza un proyectil lento que quema\nincluso a enemigos invulnerables e\ninflige 10,000 de daño en 2 segundos.\nRecuperación de 5 segundos'),
    'frFR': ('Purge', 'Lance un projectile lent qui brûle\nmême les ennemis invulnérables et\ninflige 10 000 dégâts en 2 secondes.\nRecharge de 5 secondes'),
    'itIT': ('Epurazione', 'Scaglia un proiettile lento che brucia\nanche i nemici invulnerabili e infligge\n10.000 danni in 2 secondi.\nRecupero di 5 secondi'),
    'plPL': ('Oczyszczenie', 'Wystrzeliwujesz powolny pocisk,\nktóry podpala nawet niewrażliwych\nwrogów i zadaje 10 000 obrażeń w 2 s.\nCzas odnowienia 5 s'),
    'ptBR': ('Expurgo', 'Lança um projétil lento que queima\naté inimigos invulneráveis e causa\n10.000 de dano em 2 segundos.\nRecarga de 5 segundos'),
    'ruRU': ('Очищение', 'Медленный снаряд поджигает даже\nнеуязвимых врагов и наносит\n10 000 ед. урона за 2 сек.\nВремя восстановления 5 сек.'),
    'jaJP': ('浄化', '低速の弾を放ち、無敵の敵さえも\n燃やして2秒間で10,000の\nダメージを与える。\nクールダウン5秒'),
    'koKR': ('정화', '느린 투사체를 발사해 무적 상태인\n적까지 불태워 2초에 걸쳐\n10,000의 피해를 줍니다.\n재사용 대기시간 5초'),
    'zhCN': ('净化', '投出缓慢飞行的弹体，灼烧敌人，\n在2秒内造成10,000点伤害，\n对无敌的敌人同样有效。\n冷却时间5秒'),
    'zhTW': ('淨化', '擲出緩慢飛行的投射物，灼燒敵人，\n在2秒內造成10,000點傷害，\n對無敵的敵人同樣有效。\n冷卻時間5秒'),
}
STRINGS = [{'id': 62148+i, 'Key': key, **{lang: pair[i] for lang, pair in LABELS.items()}}
           for i, key in enumerate(('WsPurge', 'WsPurgeDesc'))]


def tables(src, out, verify):
    def path(name):
        return current(src, out, name+'.txt')

    for row in read(path('skilldesc')):
        if row['SkillPage'] in ('', '0') and row['skilldesc'] != KEY:
            assert row['IconCel'] not in (str(ICON), str(ICON+1)), row['skilldesc']
    stats = read(path('itemstatcost'))
    for stat in ('item_nonclassskill', 'item_nonclassskill_display'):
        row = one(stats, 'Stat', stat)
        assert all(SLOT < 1 << int(row[field]) for field in ('Save Param Bits', 'Send Param Bits'))
    for row in read(path('monprop')):
        for field, value in row.items():
            if field.startswith('prop') and value == 'aura':
                assert row[field.replace('prop', 'par')] not in (str(SLOT), 'maghdaAura'), row['Id']

    skills = read(path('skills'))
    assert skills[SLOT]['skill'] in ('maghdaAura', PURGE) and skills[SLOT]['*Id'] == str(SLOT)
    shots = read(path('missiles'))
    assert len(shots) == MISSILE or (len(shots) > MISSILE and shots[MISSILE]['Missile'] == KEY)
    charm = one(read(path('uniqueitems')), 'index', UID)
    assert charm['*ID'] == '1583' and charm['code'] == 'cm1'
    assert (charm['prop5'], charm['par5']) in (('', ''), ('oskill', PURGE))
    assert charm['prop6'] in ('', 'droponly')
    marker = one(stats, 'Stat', 'item_drop_only')
    assert marker['*ID'] == str(PURGE_UPGRADE[2]['param']) and int(marker['Save Bits']) > 0
    assert one(read(path('properties')), 'code', 'droponly')['stat1'] == marker['Stat']
    if not verify:
        upsert(path('skills'), out/'skills.txt', '*Id', [(str(SLOT), None, SKILL)])
        upsert(path('missiles'), out/'missiles.txt', 'Missile', [(KEY, None, SHOT)])
        upsert(path('skilldesc'), out/'skilldesc.txt', 'skilldesc', [(KEY, None, DESC)])
        upsert(path('uniqueitems'), out/'uniqueitems.txt', 'index', [
            (UID, UID, dict(prop5='oskill', par5=PURGE, min5=1, max5=1,
                            prop6='droponly', par6='', min6=1, max6=1))])
        upsert(path('cubemain'), out/'cubemain.txt', 'description', [PURGE_UPGRADE])
        return

    for name, col, key, fields in (('skills', '*Id', str(SLOT), SKILL),
                                    ('missiles', 'Missile', KEY, SHOT),
                                    ('skilldesc', 'skilldesc', KEY, DESC)):
        row = one(read(path(name)), col, key)
        expected = {col: key, '*eol': '0', **fields}
        assert all(row[k] == str(v) for k, v in expected.items()), name
        assert not [k for k, v in row.items() if v and k not in expected], name
    assert one(skills, 'skill', PURGE) == skills[SLOT]
    for i, (name, param, lo, hi) in enumerate(PROPS, 1):
        assert tuple(charm[k+str(i)] for k in ('prop', 'par', 'min', 'max')) == (
            name, param, str(lo), str(hi))
    assert not any(charm[f'prop{i}'] == 'oskill' for i in range(6, 13))
    cube = read(path('cubemain'))
    upgrade = one(cube, 'description', PURGE_UPGRADE[0])
    assert all(upgrade[k] == str(v) for k, v in PURGE_UPGRADE[2].items())
    assert upgrade['input 1'] == UID and upgrade['input 2'] == 'tsc' and upgrade['output'] == 'useitem'
    assert upgrade['op'] == '18' and upgrade['value'] == '0'
    assert upgrade['mod 2'] == charm['prop6'] == 'droponly'
    assert upgrade['mod 2 min'] == upgrade['mod 2 max'] == charm['min6'] == charm['max6'] == '1'
    assert [row for row in cube if row['input 1'] == UID and row['input 2'] == 'tsc'] == [upgrade]


def apply(src, out, verify):
    icons(src, out, verify)
    registry = load(current(src, out, REGISTRY))
    assert registry['holybolt'] not in ('', 'null')
    words = load(current(src, out, WORDS))
    for row in STRINGS:
        assert row.keys() == words[0].keys()
        found = [i for i, w in enumerate(words) if w['Key'] == row['Key'] or w['id'] == row['id']]
        if found:
            i, = found
            assert words[i]['Key'] == row['Key'] and words[i]['id'] == row['id']
        else:
            i = len(words)
        if verify:
            assert found and words[i] == row
        else:
            words[i:i+1] = [row]
    for folder in {src/Path(WORDS).parent, out/Path(WORDS).parent}:
        for file in folder.glob('*.json'):
            if file.name != 'skills.json':
                assert not any(s.get('id') in (62148, 62149) or s.get('Key') in ('WsPurge', 'WsPurgeDesc')
                               for s in load(file)), file
    for rel in EXCEL:
        tables(src/rel, out/rel, verify)
    if verify:
        assert registry[KEY] == registry['holybolt']
        print('PASS The Scourge +1 Purge, once-only legacy recipe, dedicated HD + low-end icon pair, 9-bit oskill, 5 s cooldown, one zero-damage bolt, HD and localized text.')
    else:
        registry[KEY] = registry['holybolt']
        dump(out/REGISTRY, registry)
        raw = json.dumps(words, ensure_ascii=False, indent=2)+'\n'
        save(out/WORDS, raw.replace('\n', '\r\n').encode())


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('data', type=Path)
    parser.add_argument('out', type=Path)
    parser.add_argument('--verify', action='store_true')
    ns = parser.parse_args()
    if not ns.verify:
        apply(ns.data, ns.out, False)
    apply(ns.data, ns.out, True)
