"""Movement and private HD spell gestures for the Frozen Throne echoes.

Run after the arena actors and intro tables. The server issues Walk (2)
and Attack2 (5) explicitly. TH has no native SC or RN animation record.
"""
import json
from pathlib import Path


ECHOES = (
    ('ws_echo_knight', 'wc3_deathknight_test', 1871, 888),
    ('ws_echo_crypt', 'wc3_cryptlord_test', 1872, 889),
    ('ws_echo_lich', 'wc3_lich_test', 1873, 890),
)
ENEMY = 'hd/character/enemy/'


def _read(root, out, rel):
    path = out / rel
    return (path if path.is_file() else root / rel).read_bytes()


def _table(raw, extended):
    # Keep unrelated rows and fields raw, including mixed encoding and EOL.
    lines = raw.splitlines(keepends=True)
    columns = lines[0].decode('utf-8-sig').rstrip('\r\n').split('\t')
    if columns[:2] != ['Id', '*hcIdx']:
        raise ValueError('Unexpected monster table format')
    if extended:
        edits = dict(mWL='1', mA2='1')
    else:
        # Double the echoes' base movement once. Their shared WC3 donors
        # and the army soldiers keep their original speeds.
        edits = dict(Velocity='10', Run='14')
        # A2 drives only the gesture. The telegraphed hits belong to the King.
        for suffix in ('', '(N)', '(H)'):
            for key in ('A2MinD', 'A2MaxD', 'A2TH'):
                edits[key + suffix] = '0'
    keys = [line.split(b'\t', 2)[:2] for line in lines]
    for name, _, unit, model in ECHOES:
        key = name.encode()
        idx = str(model if extended else unit).encode()
        i, = [i for i, pair in enumerate(keys) if pair[0] == key or pair[1:] == [idx]]
        if keys[i] != [key, idx]:
            raise ValueError(f'Unexpected monster index for {name}')
        values = lines[i].split(b'\t')
        required = (dict(BaseW='hth', isSel='0', isAtt='0', noSel='1', soft='1',
                         SizeX='0', SizeY='0', mA1='0') if extended else
                    dict(MonStatsEx=name, Code='TH', AI='Idle', killable='0', Skill1='', MissA2=''))
        for k, v in required.items():
            if values[columns.index(k)] != v.encode():
                raise ValueError(f'Unexpected {name} field {k}')
        for k, v in edits.items():
            values[columns.index(k)] = v.encode()
        lines[i] = b'\t'.join(values)
    return b''.join(lines)


def _files(root, out):
    def load(rel):
        return json.loads(_read(root, out, rel))

    def encode(data):
        return json.dumps(data, ensure_ascii=False, separators=(',', ':')).encode()

    result = {}
    for base in ('global/excel', 'global/excel/base'):
        for extended, file in enumerate(('monstats.txt', 'monstats2.txt')):
            path = base + '/' + file
            result[path] = _table(_read(root, out, path), extended)

    links = load('hd/character/monsters.json')
    for name, donor, _, _ in ECHOES:
        actor_path = ENEMY + name + '.json'
        scene = load(actor_path)
        if links[name] != name or scene['name'] != name:
            raise ValueError(f'Unexpected actor registration for {name}')
        old = 'data/' + ENEMY + donor + '/' + donor + '_state_machine.json'
        private = ENEMY + name + '/' + name + '_state_machine.json'
        new = 'data/' + private
        unit, = [c for e in scene['entities'] for c in e['components'] if c['type'] == 'UnitRootComponent']
        if unit['state_machine_filename'] not in (old, new):
            raise ValueError(f'Unexpected state machine for {name}')
        unit['state_machine_filename'] = new
        dep, = [d for d in scene['dependencies']['json'] if d['path'] in (old, new)]
        dep['path'] = new
        result[actor_path] = encode(scene)

        # Never change the shared WC3 clips, original bosses or Council units.
        machine = load(old[5:])
        machine['name'] = name + '_statemachine'
        attack, = [s for s in machine['states'] if s['modeId'] == 5]
        attack.update(animationBindings={'hth': ['cast']}, loopCount=1, audioId='',
                      enterEvents=[], exitEvents=[])
        result[private] = encode(machine)
    return result


def build(root, out):
    root, out = Path(root), Path(out)
    if root.resolve() == out.resolve():
        raise ValueError('Use a separate data output directory')
    for rel, data in _files(root, out).items():
        dest = out / rel
        dest.parent.mkdir(parents=True, exist_ok=True)
        dest.write_bytes(data)


def verify(root, out):
    root, out = Path(root), Path(out)
    for rel, expected in _files(root, out).items():
        actual = _read(root, out, rel)
        if actual != expected:
            raise ValueError(f'Incorrect Frozen Throne echo data in {rel}')
    for file in ('global/animdata.d2', 'global/exanimdata.d2'):
        records = _read(root, out, file).upper()
        if not all(token in records for token in (b'THWLHTH', b'THA2HTH')):
            raise ValueError(f'Missing native TH movement or attack in {file}')
    for name, donor, _, _ in ECHOES:
        original = json.loads(_read(root, out, ENEMY + donor + '.json'))
        scene = json.loads(_read(root, out, ENEMY + name + '.json'))
        deps = original['dependencies']
        old = 'data/' + ENEMY + donor + '/' + donor + '_state_machine.json'
        private = ENEMY + name + '/' + name + '_state_machine.json'
        ref, = [d for d in deps['json'] if d['path'] == old]
        ref['path'] = 'data/' + private
        if scene['dependencies'] != deps:
            raise ValueError(f'Unexpected dependencies for {name}')
        state = json.loads(_read(root, out, private))
        clips = {a['name']: a['filename'] for a in state['animations']}
        paths = {d['path'] for d in state['dependencies']['animations']}
        folder = ENEMY + donor + '/animation/'
        pack = _read(root, out, folder + 'combined.animations')
        for clip in ('walk', 'walk2', 'run', 'cast'):
            if (clips[clip] != 'data/' + folder + clip + '.animation' or clips[clip] not in paths
                    or b'\0' + clip.encode() + b'\0' not in pack):
                raise ValueError(f'Missing {clip} clip for {name}')
    print('PASS Frozen Throne echoes 1871-1873, native Walk, private Cast on A2')
