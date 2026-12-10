"""Pinned inventory plugins and a data-only workaround for Loader 1.4.0."""
from pathlib import Path
import csv
import hashlib
import io
import json
import shutil

SOURCE = Path(__file__).parent / 'upstream/inventory-plugins'
TABLE = 'data/global/excel/d2rloader/charm-inv/charminvstart.txt'
PLUGINS = ('Inventory Deposit.dll', 'd2rl-charm-inv.dll', 'd2rl-charm-inv.mpq')
HEADER = ['class', 'code', 'uniqueOrSet', 'count', 'quality', 'x', 'y']

def validate():
    metadata = json.loads((SOURCE / 'PROVENANCE.json').read_text())
    for name, digest in metadata['files'].items():
        if hashlib.sha256((SOURCE / name).read_bytes()).hexdigest() != digest:
            raise ValueError('Inventory plugin input changed: ' + name)
    raw = (SOURCE / 'charminvstart.txt').read_bytes()
    rows = list(csv.reader(io.StringIO(raw.decode('ascii')), delimiter='\t'))
    if not raw.endswith(b'\n') or rows != [HEADER, ['ama', '', '', '0', '0', '0', '0']]:
        raise ValueError('Unexpected CharmInv compatibility row')
    # The plugin normalizes count=0 to 1. An EMPTY CODE is what makes this
    # record inert: pinned 1.1.0 rejects it before recording a starting item.
    return raw

def install(root, data_root=None):
    root = Path(root)
    data_root = Path(data_root) if data_root is not None else root
    raw = validate()
    page_sync = Path(__file__).parent / 'charm-page-sync'
    sync_manifest = json.loads((page_sync / 'PROVENANCE.json').read_text())
    for name, digest in sync_manifest['files'].items():
        if hashlib.sha256((page_sync / name).read_bytes()).hexdigest() != digest:
            raise ValueError('Custom-page sync input changed: ' + name)
    table = data_root / TABLE
    if table.exists() and table.read_bytes() not in (raw, ('\t'.join(HEADER)+'\n').encode()):
        raise ValueError('Preserve customized CharmInv starting items: ' + str(table))
    table.parent.mkdir(parents=True, exist_ok=True)
    table.write_bytes(raw)
    workshop = SOURCE.parent / 'inventory-deposit-workshop'
    manifest = json.loads((workshop / 'PROVENANCE.json').read_text())
    for rel, digest in manifest['files'].items():
        if hashlib.sha256((workshop / rel).read_bytes()).hexdigest() != digest:
            raise ValueError('Workshop Deposit input changed: ' + rel)
    for name in PLUGINS:
        target = root / 'd2rloader/plugins' / name
        target.parent.mkdir(parents=True, exist_ok=True)
        origin = workshop if name == "Inventory Deposit.dll" else SOURCE
        shutil.copy2(origin / name, target)
    sync_name = 'd2rl-workshop-charm-page-sync.dll'
    shutil.copy2(page_sync / sync_name, root / 'd2rloader/plugins' / sync_name)
    for name in ('inventory-deposit.toml', 'charm-inv.toml'):
        target = root / 'd2rloader/config' / name
        target.parent.mkdir(parents=True, exist_ok=True)
        if not target.exists():
            shutil.copy2(SOURCE / name, target)
    target = root / 'd2rloader/licenses/Inventory-Deposit-LICENSE.txt'
    target.parent.mkdir(parents=True, exist_ok=True)
    shutil.copy2(SOURCE / target.name, target)
    return [TABLE]

if __name__ == '__main__':
    import sys
    print(install(sys.argv[1]))
