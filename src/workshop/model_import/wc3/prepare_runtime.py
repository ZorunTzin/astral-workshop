"""Generate private state rows and C++ IDs from an already prepared WC3 test root."""
from pathlib import Path
import argparse,csv,io
REPO=Path(__file__).resolve().parents[4]
NAMES={'Ghoul':'ghoul','CryptFiend':'cryptfiend','Abomination':'abomination','Necromancer':'necromancer','Skeleton':'skeleton','Mage':'skeletonmage','Beetle':'scarab','Infernal':'infernal','DeathKnight':'deathknight','Lich':'lich','LichKing':'lichking','CryptLord':'cryptlord','Malganis':'dreadlord','Varimathras':'varimathras','Tichondrius':'tichondrius','Archimonde':'archimonde','Mannoroth':'mannoroth','DoomGuard':'doomguard','Felguard':'felguard','Felhound':'felhound','Succubus':'succubus'}
STATES={'SlowState':'wc3_slow','DecrepifyState':'wc3_decrepify','LowerResistState':'wc3_lowerresist','FrostArmorState':'wc3_frostarmor','UnholyState':'wc3_unholy','CarapaceState':'wc3_carapace','SleepState':'wc3_sleep'}
DONORS={'DecrepifyState':'decrepify','LowerResistState':'lowerresist','FrostArmorState':'frozenarmor','UnholyState':'stamina','CarapaceState':'thorns','SleepState':'stunned'}
def rows(p):return list(csv.DictReader(p.open(encoding='utf-8-sig',newline=''),delimiter='\t'))
def encoded(rs):
 b=io.StringIO(newline='');w=csv.DictWriter(b,rs[0].keys(),delimiter='\t',lineterminator='\r\n');w.writeheader();w.writerows(rs);return b.getvalue().encode()
def prepare(root):
 stateids=None
 for pre in ['', 'base/']:
  p=root/('data/global/excel/'+pre+'states.txt');rs=rows(p);ids={};by={x['state']:x for x in rs}
  for constant,name in STATES.items():
   row=next((x for x in rs if x['state']==name),None)
   if row is None:
    row={k:'' for k in rs[0]};row.update(state=name,**{'*ID':str(len(rs)),'*eol':'0'});rs.append(row)
   ids[constant]=rs.index(row);assert int(row['*ID'])==ids[constant]
   donor=by.get(DONORS.get(constant,''))
   if donor:
    row.update(donor);row.update(state=name,**{'*ID':str(ids[constant]),'group':'','canstack':'1','remhit':'1' if constant=='SleepState' else ''})
  if stateids is not None:assert ids==stateids,'Base/live state IDs differ'
  stateids=ids;p.write_bytes(encoded(rs))
 ids={x['Id']:int(x['*hcIdx']) for x in rows(root/'data/global/excel/monstats.txt') if x['*hcIdx'].isdigit()}
 text='#pragma once\nnamespace WC3 {\n'+''.join(f'inline constexpr int {n}={ids["wc3_"+key+"_test"]};\n' for n,key in NAMES.items())
 text+='inline constexpr int Classes[]={'+','.join(NAMES)+'};\n'
 text+=''.join(f'inline constexpr int {n}={v};\n' for n,v in stateids.items())+'}\n'
 p=REPO/'src/workshop/wc3/bindings.h';p.parent.mkdir(exist_ok=True);p.write_text(text)
 print('Prepared 21 monster bindings and seven independent effect states')
if __name__=='__main__':
 p=argparse.ArgumentParser();p.add_argument('--root',type=Path,required=True);prepare(p.parse_args().root)
