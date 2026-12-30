"""Rebuild or verify the 8 temporary PvE state rows in both Workshop tables."""
from pathlib import Path
import argparse

ROWS = [
    ('ignited', 'burning', '', (255,100,34)),
    ('shocked', 'holyshockfront', 'holyshockback', (104,173,255)),
    ('frostbite', 'shiverarmor', '', (111,227,255)),
    ('destabilized', 'psychicward', '', (207,124,255)),
    ('decaying', 'rabiesplague', '', (124,212,53)),
    ('fractured', 'dust', '', None),
    ('superconduct', 'convictionfront', 'convictionback', None),
    ('soul_rot', 'death_mark', '', None),
]

def generate(folder):
    path=folder/'states.txt'
    data=path.read_bytes()
    overlays={r.split(b'\t')[0].decode('ascii') for r in (folder/'overlay.txt').read_bytes().splitlines()}
    eol=b'\r\n' if b'\r\n' in data else b'\n'
    lines=data.splitlines()
    columns=lines[0].decode('utf-8-sig').split('\t')
    existing={int(c[1]):c[0] for c in (r.split(b'\t') for r in lines[1:]) if len(c)>1 and c[1].isdigit()}
    assert existing[395]==b'ws_titan_snap'
    new=[]
    for i,(tag,front,back,rgb) in enumerate(ROWS,396):
        key='ws_'+tag
        assert front in overlays and (not back or back in overlays)
        assert i not in existing or existing[i]==key.encode(), (path,i)
        row={'state':key,'*ID':i,'overlay1':front,'overlay2':back,'*eol':0}
        if rgb:row.update(dict(zip(('light-r','light-g','light-b'),rgb)),colorpri=89)
        new.append('\t'.join(str(row.get(c,'')) for c in columns).encode())
    kept=[r for r in lines if not any(r.startswith(row.split(b'\t')[0]+b'\t') for row in new)]
    assert kept[-1].startswith(b'ws_titan_snap\t395\t'), 'Review any subsequent states before rebuilding'
    return path,eol.join(kept+new)+eol

if __name__=='__main__':
    args=argparse.ArgumentParser()
    args.add_argument('root',type=Path)
    args.add_argument('--check',action='store_true')
    ns=args.parse_args()
    base=ns.root/'data/global/excel'
    outputs=[generate(folder) for folder in (base,base/'base')]
    for path,blob in outputs:
        if not ns.check:path.write_bytes(blob)
        assert path.read_bytes()==blob,path
    print('PASS 8 ungrouped spell states, stable IDs 396-403, all native overlays and both Excel copies.')
