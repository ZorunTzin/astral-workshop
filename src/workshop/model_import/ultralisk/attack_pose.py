"""Combine the original right and left SC2 strikes at the same animation time."""
import copy
import numpy as np

def simultaneous_attack(rig):
    clip = copy.deepcopy(rig['clips']['attack1'])
    right = np.array(clip['matrices'])
    left = np.array(rig['clips']['attack2']['matrices'])
    assert clip['times'] == rig['clips']['attack2']['times']
    roots = {rig['names'].index(n) for n in ('Bone_Shoulder_L', 'Bone_ArmLow_L')}
    selected = set(roots)
    for i, parent in enumerate(rig['parents']):
        if parent in selected:
            selected.add(i)
    # Use local transforms, retaining the common torso and the corrected root.
    for i in selected:
        right[:, i] = left[:, i]
    clip['matrices'] = right.tolist()
    return clip
