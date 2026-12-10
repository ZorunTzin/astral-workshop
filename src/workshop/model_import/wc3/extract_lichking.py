"""Convert Kwaliti's downloaded Lich King ZIP using the patched MdxProbe."""
import argparse,os,subprocess,zipfile,shutil
from pathlib import Path
R=Path(__file__).resolve().parents[4]
def main():
 p=argparse.ArgumentParser();p.add_argument('--zip',type=Path,required=True);a=p.parse_args()
 target=R/'build/wc3/lich-king-source';target.mkdir(parents=True,exist_ok=True)
 with zipfile.ZipFile(a.zip) as z:
  for member in z.infolist():
   dest=(target/member.filename).resolve();assert dest.is_relative_to(target.resolve()),'Unsafe ZIP member'
  z.extractall(target)
 models=list(target.rglob('LichKing2.mdx'));assert len(models)==1,models
 out=R/'build/wc3/export/wc3_lichking';out.mkdir(parents=True,exist_ok=True)
 probe=os.environ['WC3_MDX_PROBE']
 subprocess.run([probe,os.environ.get('WC3_INSTALL',r'B:\Warcraft III'),'--export1',str(models[0]),str(out.parent),'--name','wc3_lichking','--scale','0.025','--nobake','--noheroglow'],check=True)
 # Match the existing classic import cache convention.
 assets=R/'build/sc2_ground/sc2/assets';(assets/'wc3').mkdir(parents=True,exist_ok=True);(assets/'textures').mkdir(exist_ok=True)
 shutil.copy2(out/'wc3_lichking.m3',assets/'wc3/wc3_lichking.m3')
 for f in out.rglob('*.dds'):shutil.copy2(f,assets/'textures'/f.name)
if __name__=='__main__':main()
