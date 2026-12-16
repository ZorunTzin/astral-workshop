"""Build the Council monster/skill overlay. Run before council_map, for each data tree.

python -B council_models.py <.../data> <new sparse output> [--scripts .../sc2_leagues] [--kit .../d2rAI-toolkit]
Requires the existing Workshop asset checkout and hdkit. Never writes to the input.
"""
from pathlib import Path
import argparse, json, os, sys

UNITS = [
    # internal id, English name, German name, base stats, skin, reward
    ('ws_necropolis', 'Necropolis', 'Nekropole', 'ws_obelisk', None, ''),
    ('ws_spiritspire', 'Spirit Tower', 'Geisterturm', 'ws_obelisk', None, ''),
    ('ws_slaughter', 'Slaughterhouse', 'Schlachthaus', 'ws_obelisk', None, ''),
    ('ws_council_dk', 'Death Knight', 'Todesritter', 'wc3_deathknight_test', 'wc3_deathknight_test', 'Ws Council Knight'),
    ('ws_council_anub', "Anub'Arak", "Anub'Arak", 'wc3_cryptlord_test', 'wc3_cryptlord_test', 'Ws Council Crypt'),
    ('ws_council_lich', "Kel'Thuzad", "Kel'Thuzad", 'wc3_lich_test', 'wc3_lich_test', 'Ws Council Lich'),
    ('ws_pact_ghoul', 'Pact Ghoul', 'Paktghul', 'wc3_ghoul_test', 'wc3_ghoul_test', ''),
]
BOLT = 'Workshop Council Ice Bolt'
MISSILE = 'ws_council_icebolt'
FIRST_STRING = 62045  # 62015 was the highest installed string, leave room for the item overlay.


def dump(p, data):
    p.parent.mkdir(parents=True, exist_ok=True)
    p.write_bytes(json.dumps(data, ensure_ascii=False, separators=(',', ':')).encode())


class Table:
    """Preserve unrelated rows verbatim, including data whose encoding is not UTF-8."""
    def __init__(self, path):
        self.lines = path.read_bytes().splitlines(keepends=True)
        self.cols = self.lines[0].decode('utf-8-sig').rstrip('\r\n').split('\t')
        self.rows = {line.split(b'\t')[0]: i for i, line in enumerate(self.lines)}

    def __getitem__(self, name):
        fields = self.lines[self.rows[name.encode()]].decode().rstrip('\r\n').split('\t')
        return dict(zip(self.cols, fields + [''] * (len(self.cols)-len(fields))))

    def put(self, row, id_field=None):
        assert set(row)==set(self.cols), set(row)^set(self.cols)
        key = row[self.cols[0]].encode()
        if id_field:
            existing = self.rows.get(key)
            if existing is None:
                last = max(int(x.split(b'\t')[self.cols.index(id_field)]) for x in self.lines
                           if x.split(b'\t')[self.cols.index(id_field)].isdigit())
                assert last+1 == int(row[id_field]), (last, key)
            else:
                assert self[key.decode()][id_field] == str(row[id_field]), key
        raw = '\t'.join(str(row[k]) for k in self.cols).encode()+b'\r\n'
        if key in self.rows:
            self.lines[self.rows[key]] = raw
        else:
            if not self.lines[-1].endswith(b'\n'):
                self.lines[-1] += b'\r\n'
            self.rows[key] = len(self.lines)
            self.lines.append(raw)

    def save(self, path):
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(b''.join(self.lines))


def unit_data(root, out):
    for rel in ('global/excel', 'global/excel/base'):
        data = root/rel
        stats, ext, skills, bolts = [Table(data/(file+'.txt')) for file in ('monstats','monstats2','skills','missiles')]
        ghoul_lord = stats['vampire1']
        assert ghoul_lord['NameStr']=='GhoulLord' and ghoul_lord['AI']=='Vampire'
        # Cast a single missile. An independent native skill avoids shared spell scaling,
        # class synergies, changes to player Ice Bolt or edits to WC3's legacy spell.
        spell = skills['Workshop Sorceress Legacy Ice Bolt']
        spell.update(skill=BOLT, **{'*Id':730}, skilldesc='', charclass='', leftskill='', rightskill='',
                     srvdofunc='8', cltdofunc='17', srvmissilea=MISSILE, cltmissilea=MISSILE,
                     cltmissileb='', calc1='1', calc2='0', monanim='SC', anim='SC',
                     EMin='4800', EMax='5200', HitShift='8', EDmgSymPerCalc='', ELen='25',
                     ItemEffect='', ItemCastSound='', InTown='', enhanceable='')
        for k in spell:
            if k.startswith(('EMinLev','EMaxLev','ELevLen')):
                spell[k]='0'
        skills.put(spell,'*Id')
        bolt = bolts['icebolt']
        bolt.update(Missile=MISSILE, **{'*ID':1176}, Skill=BOLT, Vel=13, MaxVel=13, Range=45)
        bolts.put(bolt,'*ID')
        for index,(name,_,_,donor,skin,tc) in enumerate(UNITS):
            unit = stats[donor]
            building = skin is None
            ex = ext[unit['MonStatsEx']]
            unit.update(Id=name, **{'*hcIdx':1859+index}, BaseId=name, MonStatsEx=name,
                        NameStr='WsCouncil'+str(index), MinGrp=1, MaxGrp=1, CannotDesecrate=1,
                        CannotHerald=1, lUndead=1, hUndead='', boss=1 if tc else '',
                        DamageRegen=0, neverCount=1, MonType='')
            ex.update(Id=name)
            for k in unit:
                if k.startswith('TreasureClass'):
                    unit[k]=tc
                if k.startswith('Exp') and not tc:
                    unit[k]='0'
                if k.startswith(('ResDm','ResCo','ResFi','ResLi','ResMa','ResPo')):
                    unit[k]='0'
            for diff in ['', '(N)', '(H)']:
                unit['Level'+diff]='120'
                # The runtime sets actual HP after creation. Avoid base HP overflow
                # at high player counts and respect its final damage reduction.
                for field in ('minHP','maxHP'):
                    k=(field.capitalize().replace('hp','HP') if diff else field)+diff
                    unit[k]=stats['ws_blades'][k]
            if building:
                unit.update(MonSound='zombie', UMonSound='zombieunique')
                ex.update(pixHeight=(156,185,142)[index], htWidth=(146,100,147)[index],
                          htHeight=(138,169,131)[index], htLeft=(-73,-50,-73)[index],
                          htTop=(-126,-157,-119)[index])
            elif index==5:
                # The Ghoul Lord brain picks skills 1 and 4 for a ranged cast.
                # Bit 1 enables this pair. Do not copy its Firewall/Meteor flags.
                unit.update(AI=ghoul_lord['AI'], Code=ghoul_lord['Code'], isMelee='',
                            rangedtype=ghoul_lord['rangedtype'], Velocity=7, Run=7,
                            Skill1=BOLT, Skill4=BOLT, Sk1lvl=1, Sk4lvl=1, Sk1mode='SC', Sk4mode='SC')
                ex=ext['vampire1']
                ex.update(Id=name)
                for k,v in ghoul_lord.items():
                    if k.startswith('ai'):
                        unit[k]=v
                for diff in ['', '(N)', '(H)']:
                    unit['aip2'+diff]=45
                    unit['aip3'+diff]=32
                    unit['aip4'+diff]=0
                    unit['aip5'+diff]=1
            stats.put(unit,'*hcIdx')
            ext.put(ex)
        for table,name in zip((stats,ext,skills,bolts),('monstats','monstats2','skills','missiles')):
            table.save(out/rel/(name+'.txt'))

    rel = 'local/lng/strings/monsters.json'
    names = json.loads((root/rel).read_bytes())
    all_names = [x for f in (root/rel).parent.glob('*.json') for x in json.loads(f.read_bytes()) if 'id' in x]
    monsters = json.loads((root/'hd/character/monsters.json').read_bytes())
    for i,(name,english,german,_,skin,_) in enumerate(UNITS):
        key='WsCouncil'+str(i)
        assert not any(x['id']==FIRST_STRING+i and x['Key']!=key for x in all_names)
        names=[x for x in names if x['Key']!=key]
        item={lang:(german if lang=='deDE' else english) for lang in names[0]}
        item.update(Key=key,id=FIRST_STRING+i)
        names.append(item)
        if skin:
            monsters[name]=monsters[skin]
            assert (root/'hd/character/enemy'/(monsters[name]+'.json')).is_file()
    dump(out/rel,names)
    dump(out/'hd/character/monsters.json',monsters)
    rel='hd/missiles/missiles.json'
    effects=json.loads((root/rel).read_bytes())
    effects[MISSILE]=effects['icebolt']
    dump(out/rel,effects)


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('root',type=Path)
    parser.add_argument('out',type=Path)
    parser.add_argument('--scripts',type=Path)
    parser.add_argument('--kit',type=Path)
    parser.add_argument('--tables-only',action='store_true')
    args=parser.parse_args()
    root,out=args.root,args.out
    assert root.resolve()!=out.resolve()
    repo=Path(os.environ.get('WORKSHOP_REPO','B:/Github/reimagined-workshop'))
    scripts=args.scripts or repo/'src/workshop/sc2_leagues'
    kit=args.kit or Path(os.environ.get('WORKSHOP_HDKIT',repo/'build/ultralisk/tools/d2rAI-toolkit'))
    sys.path.extend([str(scripts),str(kit)])
    unit_data(root,out)
    if not args.tables_only:
        from council_sculpt import sculpt
        sculpt(root,out,[item[0] for item in UNITS[:3]])
    print('Council model overlay:',out)


if __name__=='__main__':
    main()
