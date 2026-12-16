"""Verify data and linked animations. Accept a complete tree or [base tree, sparse overlay]."""
from pathlib import Path
import sys,os,json
from council_models import UNITS, BOLT, MISSILE, FIRST_STRING, Table
import numpy as np
repo=Path(os.environ.get('WORKSHOP_REPO','B:/Github/reimagined-workshop'))
sys.path.append(os.environ.get('WORKSHOP_HDKIT',str(repo/'build/ultralisk/tools/d2rAI-toolkit')))
from hdkit.formats import d2r_mesh as mesh, model_lod_desc as lod, d2r_texture as tx
from hdkit.view.gr2 import Skeleton, sample_curve


def verify(base,overlay):
    def path(rel):
        return overlay/rel if (overlay/rel).is_file() else base/rel
    def load(rel):return json.loads(path(rel).read_bytes())
    for directory in ['global/excel/','global/excel/base/']:
        stats,ex,spells,missiles=[Table(path(directory+s+'.txt')) for s in ('monstats','monstats2','skills','missiles')]
        assert stats['wc3_lich_test']['AI']=='ThornHulk'
        for i,(name,_,_,_,skin,tc) in enumerate(UNITS):
            row=stats[name]
            assert row['*hcIdx']==str(1859+i) and row['MonStatsEx']==ex[name]['Id']==name
            assert row['lUndead']=='1' and row['killable']=='1'
            assert {v for k,v in row.items() if k.startswith('TreasureClass')}=={tc}
            assert row['NameStr']=='WsCouncil'+str(i)
            if not skin:assert row['AI']=='Idle' and row['Velocity'] in ['','0']
            if i==6:
                assert all(row[k]=='0' for k in ('Exp','Exp(N)','Exp(H)'))
            if tc:
                assert row['boss']=='1'
                for k in ('maxHP','MaxHP(N)','MaxHP(H)'):
                    assert row[k]==stats['ws_blades'][k]
        lich=stats['ws_council_lich']
        assert lich['AI']==stats['vampire1']['AI']=='Vampire'
        assert lich['Skill1']==lich['Skill4']==BOLT
        assert lich['Sk1mode']==lich['Sk4mode']=='SC' and ex[lich['Id']]['mSC']=='1'
        assert all(lich['aip5'+suffix]=='1' for suffix in ('','(N)','(H)'))
        assert not lich['Skill2'] and not lich['Skill3']
        bolt,projectile=spells[BOLT],missiles[MISSILE]
        assert bolt['*Id']=='730' and projectile['*ID']=='1176'
        assert bolt['srvmissilea']==bolt['cltmissilea']==projectile['Missile']
        assert projectile['Skill']==BOLT and projectile['CollideKill']=='1'
        assert bolt['HitShift']=='8' and bolt['EType']=='cold' and bolt['calc1']=='1'
        assert (bolt['EMin'],bolt['EMax'])==('4800','5200')
        assert missiles['icebolt']['Skill']=='Workshop Sorceress Legacy Ice Bolt'
    alts=load('hd/missiles/missiles.json')
    assert alts[MISSILE]==alts['icebolt']
    names=load('local/lng/strings/monsters.json')
    registry=load('hd/character/monsters.json')
    levels=load('hd/model_lod_desc.json')
    data=path('hd/model_lod_desc.bin').read_bytes()
    textures=load('hd/texture_desc_cache.json')
    for i,(name,en,de,_,skin,_) in enumerate(UNITS):
        item,=[obj for obj in names if obj['id']==FIRST_STRING+i]
        assert item['Key']=='WsCouncil'+str(i) and item['enUS']==en and item['deDE']==de
        asset=registry[name]
        assert asset==(registry[skin] if skin else name)
        folder='hd/character/enemy/'+asset
        actor=load(folder+'.json')
        state=load(folder+'/'+asset+'_state_machine.json')
        clips={clip['name'] for clip in state['animations']}
        assert {'neutral','attack1','dead','death'}<=clips
        if i==5:assert 'cast' in clips
        if skin:continue
        model='data/'+folder+'/torso.model'
        assert model in levels
        rec=lod.records(data,model)
        assert rec['lods'][0]['meshes'][0]['bones']==2
        assert actor['dependencies']['models'][0]['path']==model
        sk=Skeleton(mesh.load_model(path(folder+'/skeleton/'+asset+'.skeleton'))[1]['Skeletons'][0])
        assert sk.bind_error()<1e-4 and sk.names==['root','sac']
        me,=mesh.load_model(path(folder+'/torso_lod0.model'))[1]['Meshes']
        assert len(me['BoneBindings'])==2
        assert len(me['PrimaryTopology']['Indices16'])>3000
        anim=mesh.load_model(path(folder+'/animation/combined.animations'))[1]['Animations']
        assert {a['Name'] for a in anim}==clips
        idle,=[a for a in anim if a['Name']=='neutral']
        track=idle['TrackGroups'][0]['TransformTracks'][1]
        assert track['Name']=='sac'
        values=[sample_curve(track['PositionCurve'],f*idle['Duration'],3) for f in [0,.25,.75,1]]
        assert np.allclose(values[0],values[-1],atol=1e-4)
        if name=='ws_slaughter':
            curve=track['OrientationCurve']
            for u in np.linspace(0,1,17):
                expected=[0.,np.sin(np.pi*u),0.,np.cos(np.pi*u)]
                assert np.allclose(sample_curve(curve,u*idle['Duration'],4),expected,atol=.0002)
            assert np.allclose(values,values[0])
        else:
            assert abs(values[1][1]-values[2][1])>.3
        for tex in actor['dependencies']['textures']:
            assert path(tex['path'][5:]).exists()
    for label,fmt in [('albedo',62),('normal',61),('orm',61)]:
        rel='hd/env/model/workshop/council_'+label+'.texture'
        rec,=[r for r in textures if r['filename']=='data/'+rel]
        f,w,h,mips=tx.read_texture(path(rel))
        assert (f,w,h,len(mips))==(fmt,512,512,6)==(rec['format'],rec['width'],rec['height'],rec['levels'])
        assert all(len(payload)==(w>>i)*(h>>i) for i,payload in enumerate(mips))
    print('PASS Council: 7 monster bindings, 3 animated HD buildings, BC3 mips, Vampire AI and private ice bolt',overlay)


if __name__=='__main__':
    verify(Path(sys.argv[1]),Path(sys.argv[2] if len(sys.argv)>2 else sys.argv[1]))
