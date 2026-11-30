"""Identical native monster-init audio path for Nexus and Nydus buildings."""
from pathlib import Path
import shutil
from combat.port import read,write
HERE=Path(__file__).parent

def install(root):
 root=Path(root);assets=[]
 for name in ('nydus','protoss'):
  rel='data/local/sfx/workshop/sc2/'+name+'_spawn.flac'
  out=root/rel;out.parent.mkdir(parents=True,exist_ok=True)
  shutil.copy2(HERE/'audio'/(name+'_spawn.flac'),out);assets.append(rel)
 for pre in ('','base/'):
  folder=root/('data/global/excel/'+pre)
  h,rows=read(folder/'sounds.txt')
  donor=next(r for r in rows if r['Sound']=='diablo_yell_hd').copy()
  for name in ('nydus','protoss'):
   key='ws_sc2_'+name+'_spawn';r=next((r for r in rows if r['Sound']==key),None)
   if r is None:
    r=donor.copy();r['*Index']=str(max(int(x['*Index']) for x in rows if x['*Index'].isdigit())+1);rows.append(r)
   r.update(Sound=key,Redirect='',Channel='sfx/act-boss_hd',FileName='workshop/sc2/'+name+'_spawn.flac',IsLocal='1',Loop='0',Is2D='0',Tracking='1',HDOptOut='1',**{'Volume Min':'220','Volume Max':'220','Pitch Min':'100','Pitch Max':'100'})
  # Keep the proven Protoss record authoritative: only identity and asset differ.
  protoss=next(r for r in rows if r['Sound']=='ws_sc2_protoss_spawn')
  nydus=next(r for r in rows if r['Sound']=='ws_sc2_nydus_spawn')
  identity={k:nydus[k] for k in ('Sound','*Index','FileName')}
  nydus.update(protoss);nydus.update(identity)
  # Same native spawn path; requested louder Nydus mix.
  nydus.update(**{'Volume Min':'255','Volume Max':'255'})
  write(folder/'sounds.txt',h,rows)
  h,rows=read(folder/'monsounds.txt')
  for building,name in [('pylon',None),('warpgate',None),('nexus','protoss'),('nyduscanal','nydus')]:
   key='ws_sc2_'+building;r=next((r for r in rows if r['Id']==key),None)
   if r is None:r={k:'' for k in h};rows.append(r)
   r.update(Id=key,Init='ws_sc2_'+name+'_spawn' if name else '',EOL='0')
  nexus=next(r for r in rows if r['Id']=='ws_sc2_nexus')
  nydus=next(r for r in rows if r['Id']=='ws_sc2_nyduscanal')
  nydus.update(nexus);nydus.update(Id='ws_sc2_nyduscanal',Init='ws_sc2_nydus_spawn')
  write(folder/'monsounds.txt',h,rows)
  h,rows=read(folder/'monstats.txt')
  for r in rows:
   if r['Id'] in ['ws_sc2_'+n for n in ('pylon','warpgate','nexus','nyduscanal')]:r['MonSound']=r['Id']
  write(folder/'monstats.txt',h,rows)
  h,rows=read(folder/'missiles.txt');ids=[]
  for name in ('protoss','nydus'):
   key='ws_sc2_'+name+'_spawn_audio';r=next((r for r in rows if r['Missile']==key),None)
   if r is None:
    r={k:'' for k in h};r['*ID']=str(max(int(x['*ID']) for x in rows if x['*ID'].isdigit())+1);rows.append(r)
   r.update(Missile=key,pSrvDoFunc='1',pCltDoFunc='1',Vel='0',MaxVel='0',Range='200',LevRange='0',ClientSend='1',CollideType='0',CollideKill='0',ClientCol='0',SrcDamage='0',SrcMissDmg='0',MinDamage='0',MaxDamage='0',EMin='0',EMax='0',CelFile='null',AnimLen='1',AnimSpeed='0',NumDirections='1',TravelSound='',HitSound='',**{'*eol':'0'})
   for field in list(r):
    if field not in h:del r[field]
   ids.append(int(r['*ID']))
  write(folder/'missiles.txt',h,rows)
  # Retain the old private ID to avoid shifting later skills, but disable its alternate trigger.
  h,rows=read(folder/'skills.txt')
  for r in rows:
   if r['skill']=='Workshop Nydus Spawn Sound':
    for key in ('srvdofunc','cltdofunc','srvmissile','cltmissile','dosound'):r[key]=''
  write(folder/'skills.txt',h,rows)
  assets.extend('data/global/excel/'+pre+n+'.txt' for n in ('sounds','monsounds','monstats','missiles','skills'))
 out=root/'workshop/sc2_leagues';out.mkdir(parents=True,exist_ok=True)
 (out/'audio_bindings.h').write_text('#pragma once\nnamespace SC2League { inline constexpr int SpawnAudio[]={'+','.join(map(str,ids))+'}; }\n')
 return assets
