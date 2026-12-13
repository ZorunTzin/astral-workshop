from pathlib import Path
import sys,csv,struct,json
def apply(root,out):
 for pre in ('global/excel','global/excel/base'):
  folder=root/pre
  dest=out/pre
  dest.mkdir(exist_ok=True,parents=True)
  def patch(fn,key,changes):
   lines=(folder/fn).read_bytes().splitlines(keepends=True)
   cols=lines[0].decode('utf-8-sig').strip().split('\t')
   done=set()
   for i,line in enumerate(lines):
    vals=line.rstrip(b'\r\n').split(b'\t')
    if len(vals)<=cols.index(key):continue
    name=vals[cols.index(key)].decode('utf8')
    if name not in changes:continue
    assert name not in done
    done.add(name)
    for k,(old,new) in changes[name].items():
     j=cols.index(k)
     assert vals[j] in (old.encode(),new.encode()),(name,k,vals[j])
     vals[j]=new.encode()
    lines[i]=b'\t'.join(vals)+line[len(line.rstrip(b'\r\n')):]
   assert done==set(changes),set(changes)-done
   (dest/fn).write_bytes(b''.join(lines))
  names='zealot adept stalker sentry hightemplar darktemplar archon immortal colossus disruptor'.split()
  troops=[n+'_test' for n in names]+['ws_sc2_'+n for n in names if n!='colossus']
  patch('monstats.txt','Id',{n:{k:('4','6') for k in ('Velocity','Run')} for n in troops})
  patch('missiles.txt','Missile',{'workshop_sc_'+n:{k:('8','10') if n=='echo' else ('16','21') for k in ('Vel','MaxVel')} for n in ['phase','plasma','cannon','echo']})
def verify(out):
 for pre in ('global/excel','global/excel/base'):
  def read(fn):return list(csv.DictReader((out/pre/fn).open(encoding='utf-8-sig'),delimiter='\t'))
  levels=read('levels.txt');presets=read('lvlprest.txt')
  assert [int(r['Id']) for r in levels if r['Id'].isdigit()]==list(range(175 if any(row['LevelName']=='WsHive' for row in levels) else 174))
  hive=any(r['LevelName']=='WsHive' for r in levels)
  for lid in (('173','174') if hive else ('172','173')):
   lev=next(r for r in levels if r['Id']==lid)
   p,=[r for r in presets if r['LevelId']==lid]
   assert lev['Act']=='4' and all(lev[k+s]==p[k]=='32' for k in ('SizeX','SizeY') for s in ('','(N)','(H)'))
   assert p['File1']=='Workshop/siege-sanctum.ds1'
  assert levels[-3 if hive else -2]['Portal']=='1' and levels[-1]['Portal']=='0'
 raw=(out/'global/tiles/workshop/siege-sanctum.ds1').read_bytes()
 assert struct.unpack_from('<3I',raw)==(18,32,32)
 for layer in (0,1,2):
  tiles=struct.unpack_from('<1089I',raw,32+4356*layer)
  assert all(bool(tiles[i*33+j])==(layer==2) for i in range(1,32) for j in range(1,32))
 assert json.loads((out/'hd/env/preset/workshop/siege-sanctum.json').read_bytes())['entities']
 print('PASS',out,'19 troop records, 4 projectiles, level tables, arena interior')
if __name__=='__main__':
 root,out=map(Path,sys.argv[1:])
 apply(root,out);verify(out)
