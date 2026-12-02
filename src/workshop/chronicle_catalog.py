"""Expose every defined Unique in the native Chronicle without changing drops or IDs."""
from pathlib import Path
from combat.port import read, write

def install(root):
 root=Path(root);assets=[]
 for folder in ('data/global/excel','data/global/excel/base'):
  path=root/folder/'uniqueitems.txt';headers,rows=read(path)
  catalog=[r for r in rows if r.get('index') and r['index']!='Expansion' and r.get('code')]
  changed=sum(r.get('disableChronicle')!='0' for r in catalog)
  for r in catalog:r['disableChronicle']='0'
  write(path,headers,rows);assets.append(path.relative_to(root).as_posix())
  print(f'Chronicle: {len(catalog)} Unique definitions visible, {changed} flags updated ({folder}).')
 return assets

if __name__=='__main__':
 import sys
 install(sys.argv[1])
