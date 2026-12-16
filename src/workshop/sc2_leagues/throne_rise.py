"""Build two private intro clips from the installed WC3 actor. No source rig required.
python -B throne_rise.py DATA OUT
Requires the same hdkit, NumPy and SciPy as throne_map.py. Geometry is in HD units,
Y up, +Z down the stairs. The fixed actor is 11 units forward on both world axes.
"""
import argparse
import math
import os
from pathlib import Path
import sys

import numpy as np
from scipy.spatial.transform import Rotation
from throne_intro import RISING, RISE_CLIPS, RISE_TICKS, RISE_RATE

REPO = Path(__file__).resolve().parents[3]
ENEMY = Path('hd/character/enemy')
DONOR = ENEMY / 'wc3_lichking_test'
CLIPS = Path('animation/combined.animations')
FORWARD = 11*math.sqrt(2.)
SCALE = .68
DAIS = 6.90 * SCALE
SEAT = 9.29 * SCALE
FPS = 30


def ease(v):
    a = min(1., max(0., v))
    return a*a*(3-2*a)


def rot(x=0., y=0., z=0.):
    return Rotation.from_euler('xyz', [x, y, z]).as_matrix()


def unit(v):
    return v / np.linalg.norm(v)


def align(a, b):
    a, b = unit(a), unit(b)
    cross = np.cross(a, b)
    s = np.linalg.norm(cross)
    return Rotation.from_rotvec(cross * (math.atan2(s, np.dot(a, b))/s)).as_matrix() if s > 1e-8 else np.eye(3)


# Six alternating contacts. The front edge of step i is (19.5-1.7*i)*SCALE.
# Contact at index 0 is the two planted feet in front of the cushion.
CONTACTS = [(0.80, DAIS), (3.43, 6.16*SCALE), (5.74, 4.80*SCALE),
            (8.05, 3.44*SCALE), (10.37, 2.08*SCALE), (12.95, .72*SCALE),
            (FORWARD+.52, 0.)]


def foot(step, side, rest):
    # Right foot strikes on even beats, left on odd. Ease into each plant.
    i = max(0, min(5, int(step)))
    k = step - i
    swing = (i % 2 == (side < 0))
    a = max(0, i - int(swing))
    b = i+1 if swing else i
    z, h = CONTACTS[a]
    z1, h1 = CONTACTS[b]
    toe = math.sin(math.pi*k)**2 if swing else 0.
    v = ease(k)
    lead = .16 if side < 0 else -.10
    return np.array([side*1.12, rest[1]+h+(h1-h)*v+.84*toe,
                     z+(z1-z)*v+lead*((1-v)*(a==0)+v*(b==0))-FORWARD])


def keyframe(sk, stand, seconds, wait):
    """Pose at the original authoring time. Playback speed is set by the knots."""
    i = lambda name: sk.idx['sc2_'+name]
    t = 0. if wait else seconds
    if t >= 3:
        return stand.copy()
    breath = math.sin(math.tau*seconds/3.) if wait else 0.
    rise = ease((t-.18)/.86)
    sitting = 1.-rise
    lean = ease((t-.08)/.37)*(1.-ease((t-.45)/.55))
    weight = 1.-ease((t-2.67)/.33)
    step = min(6., max(0., (t-1.)/.30))
    stride = math.sin(step*math.pi)*weight
    gait = ease(step)*weight
    # Keep the inner pelvis animated. D2R discards translation on top-level root.
    pelvis = i('Root')
    W = stand.copy()
    rest = stand[:, :3, 3]
    hips = W[pelvis, :3, 3]
    hips[:] = [0., SEAT+.59, -1.60-FORWARD]
    hips[1] += (DAIS+4.68-hips[1])*rise - .12*lean
    hips[2] += 2.32*ease((t-.095)/.80)
    feet = {s:foot(step,s,rest[i(n+'foot')]) for s,n in ((-1,'R'),(1,'L'))}
    hips[2] += np.interp(step, np.arange(7), [.72,2.14,4.59,6.90,9.21,11.66,FORWARD])-.72
    hips[1] -= np.interp(step,np.arange(7),[0.,.77,1.67,2.61,3.54,4.40,4.85])
    hips[1] += .22*stride**2
    hips[0] = -.12*stride
    hips[:] = hips*weight+rest[pelvis]*(1-weight)
    yaw = -.56*weight+.105*stride
    W[pelvis,:3,:3] = rot(y=yaw)@stand[pelvis,:3,:3]
    # The boot planted on the lower tread constrains pelvic height.
    legs = []
    for s, side in ((-1,'R'),(1,'L')):
        h,k,f = [i(side+n) for n in ('hip','knee','foot')]
        A, B = rest[k]-rest[h], rest[f]-rest[k]
        a,b = np.linalg.norm(A), np.linalg.norm(B)
        offset = rot(y=yaw)@(rest[h]-rest[pelvis])
        target = feet[s]*weight+rest[f]*(1-weight)
        dx,_,dz = hips+offset-target
        limit = math.sqrt(max(.01, (a+b-.018)**2-dx**2-dz**2))
        hips[1] = min(hips[1],target[1]-offset[1]+limit)
        legs.append((s,h,k,f,A,B,a,b,offset,target))
    for s,h,k,f,A,B,a,b,offset,target in legs:
        hip = hips+offset
        axis = unit(target-hip)
        length = np.linalg.norm(target-hip)
        along = .5*(length+(a*a-b*b)/length)
        old = unit(A-unit(A+B)*np.dot(A,unit(A+B)))
        pole = np.array([s*(.12+.14*sitting),0,1.])*weight+old*(1.-weight)
        joint = hip+axis*along+unit(pole-axis*np.dot(axis,pole))*math.sqrt(max(0.,a*a-along*along))
        for bone,pos,R in ((h,hip,align(A,joint-hip)),(k,joint,align(B,target-joint)),
                           (f,target,rot(y=(-.68 if s>0 else -.04)*weight))):
            W[bone,:3,3] = pos
            W[bone,:3,:3] = R@stand[bone,:3,:3]
    # Pitch over the knees first, lift the head, then swing cape and shoulders
    # in counterphase with the feet. Keep the grip anchored to the wrist.
    pitch = .046*sitting+.44*lean+.062*gait+.015*breath
    turn = -.52*weight-.096*stride
    arm = .81*sitting+.13*lean+.016*breath
    controls = {
        'Stomach':rot(pitch,turn,.02*stride),
        'Chest':rot(.84*pitch,turn,.032*stride),
        'Head':rot(.22*(1-ease(t/.45))+.036*breath,-.11*weight,.018*stride),
        'RShoulder':rot(-.67*arm+.15*stride,turn*(1-.75*sitting),.17*arm),
        'Lshoulder':rot(-.64*arm-.19*stride,turn*(1-.75*sitting),.13*arm),
        'Relbow':rot(-1.92*arm+.15*stride,turn*(1-sitting)+.1*arm,.04*arm),
        'Lelbow':rot(-2.01*arm-.19*stride,turn*(1-sitting),.01*arm),
        'Rhand':rot(-.72*arm,turn*(1-sitting)),
        'Weapon':rot(.078*sitting-.18*lean,-.49*weight,-.06*stride),
        'TTabard':rot(-1.44*sitting-.23*lean-.19*gait,.25*yaw),
        'MTabard':rot(-.22*sitting-.18*gait+.12*stride,yaw),
        'TCape':rot(.04*sitting+.27*lean+.31*gait,turn),
        'BCape':rot(.07*sitting+.28*gait+.11*stride,turn),
    }
    fixed = {b for leg in legs for b in leg[1:4]}
    for j,parent in enumerate(sk.parent):
        if parent<0 or j==pelvis or j in fixed:
            continue
        W[j] = W[parent]@np.linalg.solve(stand[parent],stand[j])
        name = sk.names[j].removeprefix('sc2_')
        if name in controls:
            W[j,:3,:3] = controls[name]@stand[j,:3,:3]
    return W


def encode(animation, sk, times, frames, dm, playback=1.):
    # Clone the existing Format 1 float knot/control layout, skeleton and names.
    local = frames.copy()
    for j,parent in enumerate(sk.parent):
        if parent>=0:
            local[:,j] = np.linalg.solve(frames[:,parent],frames[:,j])
    animation['Duration'] = float(times[-1])
    animation['TimeStep'] = playback/FPS
    for track in animation['TrackGroups'][0]['TransformTracks']:
        M = local[:,sk.idx[track['Name']]]
        u,_,v = np.linalg.svd(M[:,:3,:3])
        basis = u@v
        assert np.all(np.linalg.det(basis)>0)
        q = Rotation.from_matrix(basis).as_quat()
        for k in range(1,len(q)):
            if q[k-1]@q[k]<0:
                q[k] *= -1
        for key,data in [('PositionCurve',M[:,:3,3]), ('OrientationCurve',q),
                         ('ScaleShearCurve',basis.transpose(0,2,1)@M[:,:3,:3])]:
            c = track[key]['CurveData'].obj
            assert c['CurveDataHeader_DaK32fC32f']['Degree']==1
            real = c['Knots'][0].td
            for dest,values in (('Knots',times),('Controls',data.ravel())):
                c[dest] = [dm.Obj(real,{'Real32':float(x)}) for x in values]


def build(root, out):
    root, out = Path(root), Path(out)
    kit = os.environ.get('WORKSHOP_HDKIT',root.parent/'build/ultralisk/tools/d2rAI-toolkit')
    sys.path.insert(0,str(kit))
    from hdkit.formats import d2r_mesh as mesh, d2r_model as dm
    from hdkit.view import gr2
    src = root/DONOR
    _,data = mesh.load_model(src/'skeleton/wc3_lichking_test.skeleton')
    sk = gr2.Skeleton(data['Skeletons'][0])
    donor = gr2.load_clips((src/CLIPS).read_bytes(),sk)['neutral']
    stand = gr2.pose_at(sk,donor,0).worlds
    hidden = stand.copy()
    hidden[sk.idx['sc2_Root']:,1,3] -= 96.
    authored = np.arange(3*FPS+1)/FPS
    seated = np.stack([keyframe(sk,stand,t,True) for t in authored])
    # The client's A2 clock advances at the replicated attack rate. Author in
    # native THA2HTH time (16 * 256 / 200 / 25 seconds), not in wall time.
    # One real second rising, four descending, three spare ticks at the foot.
    playback = RISE_RATE/100.
    times = authored.copy()
    times[FPS+1:] = 1. + 2.*(authored[FPS+1:]-1.)
    times = np.append(times,RISE_TICKS/25.)*playback
    motion = np.stack([keyframe(sk,stand,t,False) for t in authored]+[stand])
    for name in ('ws_throne_wait',RISING):
        g, tree = mesh.load_model(src/CLIPS)
        if name == RISING:
            # Do not stream unrelated donor actions on the first arena load.
            tree['Animations'] = [a for a in tree['Animations'] if a['Name'] in RISE_CLIPS.values()]
            tree['TrackGroups'] = [g for a in tree['Animations'] for g in a['TrackGroups']]
        for anim in tree['Animations']:
            if anim['Name']=='neutral':
                encode(anim,sk,authored,seated,dm)
            elif name == RISING and anim['Name']=='attack2':
                encode(anim,sk,times,motion,dm,playback)
            elif anim['Name'] in ('death','dead'):
                encode(anim,sk,[0.,1.],np.stack([hidden,hidden]),dm)
        path = out/ENEMY/name/CLIPS
        path.parent.mkdir(parents=True,exist_ok=True)
        mesh.write_model(g,tree,path)
        clips = gr2.load_clips(path.read_bytes(),sk)
        for t,expected in zip(authored,seated):
            pose = gr2.pose_at(sk,clips['neutral'],t)
            assert np.allclose(pose.worlds,expected,atol=2e-4), (name,t)
        assert np.allclose(seated[-1],seated[0]) and np.allclose(seated[0],motion[0])
        if name == RISING:
            assert set(clips)==set(RISE_CLIPS.values())
            attack = clips['attack2']
            assert np.isclose(attack.duration,16*256/200/25)
            assert np.isclose(attack.duration/playback,RISE_TICKS/25.)
            for t,expected in zip(times,motion):
                assert np.allclose(gr2.pose_at(sk,attack,t).worlds,expected,atol=2e-4), (name,t)
            # Also check between authored keys at the actual server cadence.
            # The pelvis must travel continuously from cushion to stair foot.
            pelvis = sk.idx['sc2_Root']
            path3d = np.stack([gr2.pose_at(sk,attack,tick/25.*playback).worlds[pelvis,:3,3]
                               for tick in range(126)])
            assert np.linalg.norm(np.diff(path3d,axis=0),axis=1).max() < .5
            assert path3d[25,1] > path3d[0,1]+2. and path3d[-1,2]-path3d[25,2] > 14.
            steps = np.diff(path3d[25::25,2])
            assert len(steps) == 4 and np.all(steps > 1.), steps
            assert np.allclose(path3d[-1],stand[pelvis,:3,3],atol=2e-4)
            print('A2 seconds',round(attack.duration,4),'rate',RISE_RATE,
                  'forward travel each walking second',steps.round(2))
        for key in ('dead','death'):
            assert gr2.pose_at(sk,clips[key],.5).worlds[sk.idx['sc2_Head'],1,3]<-60.
        print(name,len(sk.names),'bones, seated idle',clips['neutral'].duration,'seconds',
              f'and A2 {RISE_TICKS} ticks' if name==RISING else '')


if __name__=='__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('data',nargs='?',type=Path,default=REPO/'data')
    parser.add_argument('out',nargs='?',type=Path,default=REPO/'build/throne-rise/data')
    args = parser.parse_args()
    build(args.data,args.out)
