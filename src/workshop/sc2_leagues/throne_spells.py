"""Frostmourne spells. Run after the Throne loot and general skill atlas.

The proc is stored on the normal item hit event (10 skill + 6 level bits).
The selectable oskill has only nine skill bits in saves and network messages.
Keep all other IDs and stat widths stable. No DLL skill hooks are required.
"""
import json
import struct
from pathlib import Path

from council_loot import EXCEL, dump, load, one, read, save, upsert


WINTER = 'Eternal Winter'
STORM = 'Permafrost Storm'
STATE = 'ws_eternal_winter'
DESC = 'ws_permafrost'
OLD = 'labtotemaura2'
SLOT = 493
PROC = 732
FIRST = 1178
ICON = 38
WORDS = 'local/lng/strings/skills.json'
REGISTRY = 'hd/missiles/missiles.json'
ATLAS = 'hd/global/ui/spells/submenu/skillicon'
LABELS = {
    'WsEternalWinter': (WINTER, 'Ewiger Winter'),
    'WsWinterShort': ('An icy wave slows enemies and lowers\ntheir cold resistance by 50%.',
                      'Eine Eiswelle verlangsamt Feinde und\nsenkt ihren Kältewiderstand um 50 %.'),
    'WsWinterLong': ('A freezing wave leaves damaging ice.\nFor 2 sec, enemies lose 50% cold resist,\n150% movement speed and 50% attack\nand cast speed.',
                     'Die Welle hinterlässt eisigen Boden.\nFür 2 Sek. verlieren Feinde 50 %\nKältewiderstand, 150 % Lauftempo und\n50 % Angriffs- und Zaubertempo.'),
    'WsWinterSheet': ('Eternal Winter (per tick)', 'Ewiger Winter (pro Treffer)'),
    'WsPermafrost': (STORM, 'Permafroststurm'),
    'WsPermaShort': ('Strike to unleash seeking ice shards.\n50% weapon damage converted to cold.\nEach shard can jump three times.',
                     'Eissplitter suchen nahe Gegner und\nspringen bis zu dreimal weiter.\n50 % Waffenschaden als Kälteschaden.'),
    'WsPermaLong': ('A melee hit releases seeking shards.\nEach shard can jump three times.\n50% weapon damage per hit.\n100% physical damage becomes cold.\nOne extra shard per 25 levels.',
                    'Ein Schlag entfesselt Eissplitter.\nJeder springt bis zu dreimal weiter.\n50 % Waffenschaden pro Treffer.\nPhysischer Schaden wird zu Kälte.\nEin Extrasplitter je 25 Stufen.'),
    'WsPermaSheet': ('Permafrost Storm (per hit)', 'Permafroststurm (pro Treffer)'),
}


def current(src, out, file):
    p = out / file
    return p if p.is_file() else src / file


def definitions():
    # Native Charged Strike uses skill calc1 for branch count. Its start
    # function converts the melee hit via calc4. Every bolt independently
    # uses missile damage function 1, so physical conversion occurs once.
    storm = dict(skill=STORM, skilldesc=DESC, srvstfunc=6, srvdofunc=11, cltdofunc=19,
                 range='h2h', anim='A1', seqtrans='A1', monanim='xx', UseAttackRate=1,
                 itypea1='mele', TargetableOnly=1, SearchEnemyXY=1, AttackNoMana=1,
                 KeepCursorStateOnKill=1, enhanceable=1, interrupt=1, restrict=1,
                 InGame=1, leftskill=1, rightskill=1, reqlevel=30, maxlvl=20,
                 manashift=7, minmana=1, mana=12, lvlmana=1, stsound='sorceress_cast_cold',
                 ToHit=50, LevToHit=10, HitShift=8, SrcDam=64, EType='cold',
                 calc1='1+lvl/25', calc4=100, aurarangecalc=12)
    for side in ('srv', 'clt'):
        for col in 'abc':
            storm[side+'missile'+col] = 'ws_perma_seed'
    winter = dict(skill=WINTER, skilldesc=STATE, srvmissile='ws_winter_eye',
                  cltmissile='ws_winter_eye', ItemEffect=1, ItemCastSound='sorceress_cast_cold',
                  stsound='sorceress_cast_cold', range='none', anim='SC', seqtrans='SC',
                  monanim='xx', enhanceable=1, InGame=1, reqlevel=30, maxlvl=60,
                  aurafilter=3, auratargetstate=STATE, auralencalc=50,
                  EType='cold', HitShift=5, EMin=60, EMax=90)
    for i, (stat, mod) in enumerate([('coldresist', -50), ('velocitypercent', -150),
                                     ('attackrate', -50), ('item_fastercastrate', -50)], 1):
        winter['aurastat'+str(i)] = stat
        winter['aurastatcalc'+str(i)] = mod
    for i in range(1, 6):
        winter['EMinLev'+str(i)] = 60
        winter['EMaxLev'+str(i)] = 90
    return [(str(SLOT), None, storm), (str(PROC), None, winter)]


def missiles():
    rows, visuals = [], {}

    def add(key, donor, visual, **fields):
        fields.update({'*ID': FIRST+len(rows), 'Red': 65, 'Green': 210, 'Blue': 255})
        rows.append((key, donor, fields))
        visuals[key] = visual

    # A single burst releases 32 rays. Battle Cry's hit function applies all
    # four debuffs at full value via a dedicated non-curse state. Passing
    # waves drop stationary cold patches every third frame for 10 frames.
    add('ws_winter_eye', None, 'frozenorbexplode', pSrvDoFunc=1, pCltDoFunc=1,
        pSrvHitFunc=5, pCltHitFunc=4, sHitPar1=2, cHitPar1=2, Range=1,
        AlwaysExplode=1, ClientCol=1, Size=1, CelFile='null', AnimLen=1,
        animrate=1024, AnimSpeed=16, NumDirections=1, Trans=1,
        HitSubMissile1='ws_winter_wave', CltHitSubMissile1='ws_winter_wave')
    add('ws_winter_wave', 'battlecry', 'workshop_wc3_native_frost_ring',
        pSrvDoFunc=15, pCltDoFunc=19, Param1=3, CltParam1=3, Param2=19, CltParam2=19,
        Vel=15, MaxVel=15, Accel='', Range=41, Size=3, NextHit='', NextDelay='',
        InitSteps=1, ClientCol=1, CelFile='FrostNova', AnimLen=14, NumDirections=16,
        TravelSound='', SubMissile1='ws_winter_ice', CltSubMissile1='ws_winter_ice')
    # Native wall animation rewinds to SubStart-3. Keep the loop inside
    # the five-frame legacy cel, even when playing without HD graphics.
    add('ws_winter_ice', 'scorchveil', 'merc_icewavelingerfrost',
        Range=10, Skill=WINTER, HitClass=48, ResultFlags=4, TravelSound='',
        Light=1, Flicker='', CelFile='IceBlast', AnimLen=5, SubStart=3, SubStop=4, NumDirections=16)

    # A short seed at the target fans out into four homing legs. Do not
    # reuse a single recursive hit missile or inherit passive piercing.
    add('ws_perma_seed', None, 'frozenorb', pSrvDoFunc=1, pCltDoFunc=1,
        pSrvHitFunc=20, pCltHitFunc=25, sHitPar1=12, cHitPar1=12, sHitPar2=1,
        cHitPar2=1, Vel=16, MaxVel=16, Range=4, Size=1, ClientCol=1, Trans=1,
        CelFile='IceOrb', AnimLen=16, animrate=1024, AnimSpeed=16, NumDirections=1,
        AlwaysExplode=1, HitSubMissile1='ws_perma_1', CltHitSubMissile1='ws_perma_1')
    for i in range(1, 5):
        chain = dict(pSrvHitFunc=20, pCltHitFunc=25, sHitPar1=12, cHitPar1=12,
                     sHitPar2=1, cHitPar2=1, AlwaysExplode=1,
                     HitSubMissile1=f'ws_perma_{i+1}', CltHitSubMissile1=f'ws_perma_{i+1}')
        add(f'ws_perma_{i}', 'icebolt', 'glacialspike' if i==4 else 'iceblast',
            Vel=45, MaxVel=45, Range=7, Light=3, InitSteps=1, Activate=1,
            ToHit=1, NextHit='', NextDelay='', Skill=STORM, pSrvDmgFunc=1,
            DmgCalc1=100, EType='cold', HitClass=48, TravelSound='',
            HitSound='impact_cold_1' if i==4 else '', **(chain if i<4 else {}))
    return rows, visuals


def tables(src, out):
    def put(name, col, records):
        file = name+'.txt'
        path = current(src, out, file)
        if name != 'skilldesc':
            idx = '*Id' if name == 'skills' else '*ID'
            existing = read(path)
            for key, _, fields in records:
                num = int(key if idx==col else fields[idx])
                if num < len(existing):
                    target = existing[num]
                    assert target[idx] == str(num)
                    if name=='skills':
                        assert target['skill'] in ({OLD, STORM} if num == SLOT else {WINTER})
                    else:
                        assert target[col] == key
                else:
                    assert num == len(existing)
                    existing.append({})
        upsert(path, out/file, col, records)

    put('skills', '*Id', definitions())
    put('states', 'state', [(STATE, None, {'*ID':394, 'colorpri':90, 'colorshift':108,
        'light-r':75, 'light-g':202, 'light-b':255, 'rcred':1})])
    put('missiles', 'Missile', missiles()[0])
    put('skilldesc', 'skilldesc', [
        (DESC, None, {'str name':'WsPermafrost', 'str short':'WsPermaShort',
         'str long':'WsPermaLong', 'str alt':'WsPermaSheet', 'IconCel':ICON,
         'descdam':7, 'ddam calc1':'0-50', 'ddam calc2':0, 'descatt':1,
         'descline1':36, 'desctexta1':'StrSkill3', 'desccalca1':'usmc', 'desccalcb1':256,
         'descline2':74, 'desctexta2':'StrSkill22', 'desccalca2':'toht'}),
        (STATE, None, {'str name':'WsEternalWinter', 'str short':'WsWinterShort',
         'str long':'WsWinterLong', 'str alt':'WsWinterSheet', 'IconCel':ICON, 'descdam':5})])


def glyph():
    # Original spell emblem. Faceted ice fans around a triple fork, with a
    # diagonal slipstream to keep it distinct from the stationary crown aura.
    import numpy as np
    from council_art import Forge, X, Y, polygon, black, bronze, ngon, mottle
    f = Forge()
    f.alpha[:] = 1
    dx, dy = X-42, Y-48
    r = np.hypot(dx, dy)
    a = np.arctan2(dy, dx)
    light = np.exp(-r*r/2500)*(.8 + .11*mottle + .22*np.cos(5*a+r/6))
    f.rgb[:] = np.stack([9+12*light,7+50*light,29+113*light], axis=-1)
    for s in (-1, 1):
        for j in range(4):
            curve = Y-(50+s*(19+2*j)*np.sin(.041*X+j*.12)+.13*X+j)
            power = np.exp(-np.abs(curve)*.85)*np.exp(-((X-50)/40)**2)
            f.rgb += power[...,None]*np.array([65,196,255])
    for x, y, w, h in ((29,18,8,28),(78,55,10,31),(54,31,16,43)):
        base=(x-h*.63, y+h)
        left=(x-h*.45-w, y+h*.39)
        right=(x-h*.23+w*.6, y+h*.65)
        ridge=(x-h*.32, y+h*.58)
        tip=(x+h*.61,y-h*.52)
        f.glow(x,y+h*.34,w*1.65,(0,107,225),.95)
        for p,q,col in ((left,tip,(207,249,255)),(tip,right,(51,206,255)),
                        (right,base,(17,84,153)),(base,left,(48,148,220))):
            mask=polygon(p,q,ridge)
            f.put(mask>0, (1+.04*mottle[...,None])*np.array(col))
            f.emboss(polygon(p,q,(ridge[0]*.15+p[0]*.85,ridge[1]*.15+p[1]*.85)),(198,248,255),.55)
        f.glint(*tip,13)
        f.glow(*ridge,w*.55,(196,254,255),.8)
    f.glow(33,72,16,(33,162,255),1)
    f.glint(33,72,22)
    for x,y,z in [(17,78,6),(71,9,10),(58,57,9),(85,31,8),(66,73,4),(43,64,5)]:
        f.glint(x,y,z)
    for t,col in [(1,black),(2,bronze),(2.8,(46,62,90))]:
        f.emboss((np.minimum.reduce([X,Y,100-X,100-Y])<t).astype('uint8'),col,.56)
    for x in (4,96):
        for y in (4,96):
            f.emboss(ngon(x,y,4.9,4),(222,162,70),1.2)
            f.gem(x,y,1.4,1.4,(62,223,255))
    return f


def apply(src, out):
    src, out = Path(src), Path(out)
    for rel in EXCEL:
        tables(src/rel, out/rel)
    reg = load(current(src, out, REGISTRY))
    for k, donor in missiles()[1].items():
        reg[k] = reg[donor]
    dump(out/REGISTRY, reg)
    words = load(current(src, out, WORDS))
    for idx, (key, pair) in enumerate(LABELS.items(), 62140):
        same = [w for w in words if w['Key']==key or w['id']==idx]
        if same:
            row, = same
            assert row['Key']==key and row['id']==idx
        else:
            row = {'id':idx, 'Key':key}
            words.append(row)
        for locale in words[0]:
            if locale not in ('id','Key'):
                row[locale] = pair[locale=='deDE']
    raw = json.dumps(words, ensure_ascii=False, indent=2)+'\n'
    save(out/WORDS, raw.replace('\n','\r\n').encode())
    import cv2
    import numpy as np
    art = glyph()
    for suffix in ('.sprite','.lowend.sprite'):
        rel = ATLAS+suffix
        raw = bytearray(current(src, out, rel).read_bytes())
        v, fw, w, h, _, cnt = struct.unpack_from('<HH4I', raw, 4)
        assert v==31 and cnt==62 and w==fw*cnt
        image = cv2.resize(art.output(392),(fw,h),interpolation=cv2.INTER_AREA)
        atlas = np.frombuffer(raw, np.uint8, offset=40).reshape(h,w,4)
        for frame,strength in ((ICON,1),(ICON+1,.58)):
            slot = atlas[:,fw*frame:fw*(frame+1)]
            slot[:]=image
            slot[:,:,:3]=slot[:,:,:3]*strength
        save(out/rel, raw)


def verify(src, out):
    src, out = Path(src), Path(out)
    registry = load(current(src, out, REGISTRY))
    records, visuals = missiles()
    for key, donor in visuals.items():
        assert registry[key]==registry[donor] and registry[key]!='null'
    for rel in EXCEL:
        def table(name):
            return read(current(src,out,f'{rel}/{name}.txt'))
        sk, desc, ms = table('skills'), table('skilldesc'), table('missiles')
        stats = table('itemstatcost')
        for stat in ('item_nonclassskill', 'item_nonclassskill_display'):
            row = one(stats,'Stat',stat)
            assert SLOT < 1<<min(int(row[k]) for k in ('Save Param Bits','Send Param Bits'))
        assert (PROC<<6 | 60) < 1<<int(one(stats,'Stat','item_skillonhit')['Save Param Bits'])
        for i, _, fields in definitions():
            row = one(sk,'*Id',i)
            assert sk[int(i)]==row and all(row[k]==str(v) for k,v in fields.items())
            assert one(sk,'skill',fields['skill']) == row
            d = one(desc,'skilldesc',row['skilldesc'])
            assert all(d['str '+k] in LABELS for k in ['name','short','long','alt'])
        assert not any(d['IconCel'] in (str(ICON),str(ICON+1)) and d['skilldesc'] not in (DESC,STATE)
                       and d['SkillPage'] in ('','0') for d in desc)
        p = one(desc,'skilldesc',DESC)
        assert p['descdam']=='7' and p['ddam calc1']=='0-50' and int(sk[SLOT]['SrcDam'])*100//128==50
        w = sk[PROC]
        assert [int(w[f'E{x}'])*60//(1<<(8-int(w['HitShift']))) for x in ('Min','Max')]==[450,675]
        state=one(table('states'),'state',STATE)
        assert state['*ID']=='394' and not state['sunder-res-reduce'] and not state['curse']
        for name, _, fields in records:
            row=one(ms,'Missile',name)
            assert ms[fields['*ID']]==row and all(row[k]==str(v) for k,v in fields.items())
            for ref in ('HitSubMissile1','SubMissile1'):
                assert row[ref]==row['Clt'+ref]
                if row[ref]:
                    assert row[ref] in visuals
        assert one(ms,'Missile','ws_winter_wave')['pSrvHitFunc']=='21'
        ice=one(ms,'Missile','ws_winter_ice')
        assert ice['pSrvDoFunc']=='5' and 3<=int(ice['SubStart'])<int(ice['SubStop'])<int(ice['AnimLen'])
        assert not one(ms,'Missile','ws_perma_4')['HitSubMissile1']
    for suffix in ('.sprite','.lowend.sprite'):
        data=current(src,out,ATLAS+suffix).read_bytes()
        v,fw,w,h,_,cnt=struct.unpack_from('<HH4I',data,4)
        assert v==31 and cnt==62 and fw*cnt==w and len(data)==40+w*h*4
        def frame(i):
            return b''.join(data[40+(y*w+i*fw)*4:40+(y*w+i*fw+fw)*4] for y in range(h))
        assert sum(frame(ICON))>sum(frame(ICON+1))>0
        assert len({frame(i) for i in (38,54,56,58,60)})==5
    words=load(current(src,out,WORDS))
    for idx,(key,pair) in enumerate(LABELS.items(),62140):
        row=one(words,'id',idx)
        assert row['Key']==key
        for lang,text in row.items():
            if lang not in ('id','Key'):
                assert text==pair[lang=='deDE'] and max(map(len,text.splitlines()))<=40,(key,lang)
    for folder in {src/Path(WORDS).parent,out/Path(WORDS).parent}:
        for path in folder.glob('*.json'):
            if path.name!='skills.json':
                assert not any(62140<=r.get('id',-1)<62148 for r in load(path)),path
    print('PASS Frostmourne oskill, three jumps, winter debuffs, cold damage, HD bindings and descriptions.')
