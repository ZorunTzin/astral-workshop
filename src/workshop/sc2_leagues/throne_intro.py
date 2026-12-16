"""Frozen Throne intro actors. Run after throne_map.tables and actors.

python -B throne_intro.py DATA OUT
python -B throne_intro.py DATA OUT --verify --bundles

OUT is a sparse data directory. The two combined.animations packs are built
separately. Never copy the combat King's animation pack into an intro slot.
"""
import argparse
import copy
import json
import struct
from pathlib import Path


KING = 'ws_frozen_king'
ACTORS = (('ws_throne_wait', 1878, 895), ('ws_throne_rise', 1879, 896))
ENEMY = 'hd/character/enemy/'
REGISTRY = 'hd/character/monsters.json'
EXCEL = ('global/excel', 'global/excel/base')
CLIPS = {0: 'death', 1: 'neutral', 12: 'dead'}
RISING = 'ws_throne_rise'
RISE_CLIPS = {**CLIPS, 5: 'attack2'}
RISE_RATE = 16  # STAT_ATTACKRATE (68), set on the private actor by the server.
RISE_TICKS = 128


def verify_rate(data):
    # AnimData: 256 buckets keyed by the upper-case COF byte sum. Validate
    # the exact native mode and its cadence without touching the common token.
    code = b'THA2HTH\0'
    offset = 0
    for _ in range(sum(code) & 255):
        offset += 4 + 160*struct.unpack_from('<I', data, offset)[0]
    count, = struct.unpack_from('<I', data, offset)
    records = [struct.unpack_from('<8sII', data, offset+4+160*i) for i in range(count)]
    _, length, speed = next((r for r in records if r[0] == code), (None, 0, 0))
    if (length,speed) != (16,200) or length*256 != (speed*RISE_RATE//100)*RISE_TICKS:
        raise ValueError('Frozen Throne intro requires THA2HTH with a 128-tick playback window')


def source(root, out, rel):
    return out / rel if (out / rel).is_file() else root / rel


def table(raw, extended):
    # Keep every other row byte-for-byte, including legacy non-UTF8 content.
    lines = raw.splitlines(keepends=True)
    cols = lines[0].decode('utf-8-sig').rstrip('\r\n').split('\t')
    if cols[:2] != ['Id', '*hcIdx']:
        raise ValueError(f'Unexpected monster columns {cols[:2]}')
    keys = [line.rstrip(b'\r\n').split(b'\t', 2)[:2] for line in lines]

    def donor(name):
        i, = [i for i, key in enumerate(keys) if key[0] == name.encode()]
        return dict(zip(cols, lines[i].decode().rstrip('\r\n').split('\t'), strict=True))

    king = donor(KING)
    if king['*hcIdx'] != ('884' if extended else '1867'):
        raise ValueError('Missing combat King at the expected index')
    for name, unit_id, model_id in ACTORS:
        idx = model_id if extended else unit_id
        # A new row must extend the numeric range. Older monstats2 entries
        # alias existing IDs, so check only the private IDs for collisions.
        pair = [name.encode(), str(idx).encode()]
        matches = [i for i, k in enumerate(keys)
                   if k[0] == pair[0] or k[1:2] == pair[1:]]
        if matches and (len(matches) != 1 or keys[matches[0]] != pair):
            raise ValueError(f'Conflicting {name} or monster index {idx}')
        if not matches and max(int(k[1]) for k in keys if len(k) > 1 and k[1].isdigit()) + 1 != idx:
            raise ValueError(f'Unexpected next monster index for {name}')
        if extended:
            row = king.copy()
            row.update(SizeX=0, SizeY=0, spawnCol=0, soft=1, inert=1,
                       objCol=0, deadCol=0, restore=0, noMap=1, noOvly=1,
                       noGfxHitTest=1, isSel=0, isAtt=0, alSel=0, shiftSel=0,
                       noSel=1, corpseSel=0, revive=0, Shadow=0)
            for mode in 'DT NU WL GH A1 A2 BL SC S1 S2 S3 S4 DD KB SQ RN'.split():
                row['m' + mode] = int(mode in ('NU', 'DT', 'DD'))
            if name == RISING:
                # isAtt controls whether this actor CAN BE attacked. Keep it
                # untargetable. A2 is a stationary mode with eight directions.
                row.update(inert=0, mA2=1, dA2=8, A2mv=0)
        else:
            row = donor('ws_ice_pillar')
            row.update(BaseId=name, MonStatsEx=name, NameStr=king['NameStr'],
                       Code=king['Code'], AI='Idle', Align=2, Velocity=0, Run=0,
                       Rarity=0, isSpawn=0, threat=0, killable=0, neverCount=1,
                       petIgnore=1, noAura=1, zoo=0, MonSound='', UMonSound='')
            for k in row:
                if k.startswith(('TreasureClass', 'Skill', 'Miss', 'aip', 'A1', 'A2')):
                    row[k] = ''
                if k.startswith('Exp'):
                    row[k] = 0
            if name == RISING:
                # Native Idle would periodically force NU, interrupting A2.
                row.update(isMelee=1, AI='')
                for suffix in ('', '(N)', '(H)'):
                    for field in ('A2MinD', 'A2MaxD', 'A2TH'):
                        row[field + suffix] = 0
        row.update(Id=name, **{'*hcIdx': idx})
        line = '\t'.join(str(row[k]) for k in cols).encode() + b'\r\n'
        if matches:
            lines[matches[0]] = line
        else:
            if not lines[-1].endswith(b'\n'):
                lines[-1] += b'\r\n'
            lines.append(line)
            keys.append(pair)
    return b''.join(lines)


def actor(king, machine, name, following):
    unit = copy.deepcopy(king)
    unit['name'] = name
    root, = [e for e in unit['entities'] if e['name'] == 'entity_root']
    components = root['components']
    components[:] = [c for c in components if c['type'] not in
                     ('DefinitionPreloadComponent', 'MoveAnimationSelectComponent')]
    obj, = [c for c in components if c['type'] == 'UnitRootComponent']
    folder = 'data/' + ENEMY + name + '/'
    state_path = folder + name + '_state_machine.json'
    # The rig faces local +Z. Positive 45 degrees around Y faces +X,+Z.
    obj.update(state_machine_filename=state_path, doNotInheritRotation=True,
               rotationOverride=dict(x=0., y=.3826834324, z=0., w=.9238795325),
               onCreateEventName='', animations=[])
    # Only preload the next actor. No recursive preload back to the intro,
    # no combat missiles or skill events on the passive actors themselves.
    preload = 'data/' + ENEMY + following + '.json'
    components.append(dict(type='DefinitionPreloadComponent', name=name + '_preload',
                           missiles=[], overlays=[], minions=[dict(type='UnitDefinitionListEntry',
                           name=name + '_next', filename=preload)]))
    unit['dependencies'].update(json=[dict(path=state_path), dict(path=preload)], animations=[])

    state = copy.deepcopy(machine)
    state['name'] = name + '_statemachine'
    clips = RISE_CLIPS if name == RISING else CLIPS
    state['animations'] = [dict(type='AnimationItem', name=clip,
                           filename=folder + 'animation/' + clip + '.animation')
                           for clip in clips.values()]
    state['dependencies']['animations'] = [dict(path=item['filename']) for item in state['animations']]
    # Keep the donor's dense state IDs (including Dead at index 12).
    # Neutral always sits, even when the engine starts it mid-loop. The
    # already visible actor receives one explicit A2 when the player approaches.
    assert [s['stateId'] for s in state['states']] == list(range(len(state['states'])))
    for s in state['states']:
        mode = s['modeId'] if s['modeId'] in clips else 1
        s.update(audioId='', enterEvents=[], exitEvents=[], enableVfxAttributes=False,
                 loopCount=int(mode in (0,5)), animationBindings={'hth': [clips[mode]]})
    for t in state['transitions']:
        for link in t['settings']:
            if link['to'] in (0, 12):
                link['crossfadeSeconds'] = 0.
            elif name == RISING and link['to'] == 5:
                link['crossfadeSeconds'] = .04
    return unit, state


def files(root, out):
    def read(rel):
        return source(root, out, rel).read_bytes()

    def encode(data):
        return json.dumps(data, ensure_ascii=False, separators=(',', ':')).encode()

    result = {}
    for base in EXCEL:
        for extended, file in enumerate(('monstats.txt', 'monstats2.txt')):
            rel = base + '/' + file
            result[rel] = table(read(rel), extended)

    raw = read(REGISTRY)
    links = json.loads(raw)
    if links[KING] != KING:
        raise ValueError('Expected private King actor registration')
    king = json.loads(read(ENEMY + KING + '.json'))
    obj, = [c for e in king['entities'] for c in e['components'] if c['type'] == 'UnitRootComponent']
    machine = json.loads(read(obj['state_machine_filename'].removeprefix('data/')))
    for (name, _, _), following in zip(ACTORS, (ACTORS[1][0], KING)):
        if name in links and links[name] != name:
            raise ValueError(f'Conflicting registration for {name}')
        if name not in links:
            end = raw.rindex(b'}')
            raw = raw[:end] + b',' + encode({name: name})[1:-1] + raw[end:]
        unit, state = actor(king, machine, name, following)
        result[ENEMY + name + '.json'] = encode(unit)
        result[ENEMY + name + '/' + name + '_state_machine.json'] = encode(state)
    result[REGISTRY] = raw
    return result


def build(root, out):
    root, out = Path(root), Path(out)
    if root.resolve() == out.resolve():
        raise ValueError('Use a separate, sparse staging directory')
    for rel, data in files(root, out).items():
        path = out / rel
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(data)


def verify(root, out, bundles=False):
    root, out = Path(root), Path(out)
    for rel in ('global/animdata.d2', 'global/exanimdata.d2'):
        verify_rate(source(root, out, rel).read_bytes())
    for rel, expected in files(root, out).items():
        actual = source(root, out, rel).read_bytes()
        if actual != expected:
            raise ValueError(f'Incorrect intro records or links in {rel}')
    for name, _, _ in ACTORS:
        unit = json.loads(source(root, out, ENEMY + name + '.json').read_bytes())
        for group in ('models', 'skeletons', 'textures', 'json'):
            for dep in unit['dependencies'][group]:
                rel = dep['path'].removeprefix('data/')
                if group == 'models':
                    rel = rel.removesuffix('.model') + '_lod0.model'
                if not source(root, out, rel).is_file():
                    raise FileNotFoundError(rel)
        if bundles:
            path = source(root, out, ENEMY + name + '/animation/combined.animations')
            pack = path.read_bytes()
            clips = RISE_CLIPS if name == RISING else CLIPS
            if len(pack) < 1000 or not all(b'\0' + k.encode() + b'\0' in pack for k in clips.values()):
                raise ValueError(f'Missing intro animation clips in {path}')
    print('PASS Frozen Throne intro actors 1878/1879, models 895/896' +
          (' and animation bundles' if bundles else ' (bundles checked separately)'))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('data', type=Path)
    parser.add_argument('out', type=Path)
    parser.add_argument('--verify', action='store_true')
    parser.add_argument('--bundles', action='store_true')
    args = parser.parse_args()
    if not args.verify:
        build(args.data, args.out)
    verify(args.data, args.out, args.bundles)
