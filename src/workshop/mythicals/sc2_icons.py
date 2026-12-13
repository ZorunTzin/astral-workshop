"""Private Zergling pet portrait and appended Druid oskill frames."""
from pathlib import Path
import struct
from PIL import Image,ImageEnhance
HERE=Path(__file__).parent

def install(root):
 root=Path(root);assets=[]
 with Image.open(HERE.parent/'sc2_leagues/item-art/summon-zergling.png') as source:art=source.convert('RGBA')
 for p in list((root/'data/hd/global/ui/spells/druid').glob('*.sprite'))+list((root/'data/hd/global/ui/spells/submenu').glob('*.sprite')):
  base=54 if p.parent.name=='submenu' else 60
  raw=p.read_bytes();version,fw,w,h,_,count=struct.unpack_from('<HH4I',raw,4)
  assert version==31 and count in (base,62) and len(raw)==40+w*h*4
  stride=w//count;nw=stride*62;head=bytearray(raw[:40]);struct.pack_into('<I',head,8,nw);struct.pack_into('<I',head,20,62)
  if struct.unpack_from('<I',head,32)[0]:struct.pack_into('<I',head,32,nw*h*4)
  pixels=bytearray(nw*h*4)
  for y in range(h):pixels[y*nw*4:y*nw*4+base*stride*4]=raw[40+y*w*4:40+y*w*4+base*stride*4]
  if count==62 and base==54:
   # Preserve the classless Void Step frames on subsequent summon builds.
   for y in range(h):
    start=(y*nw+58*stride)*4
    pixels[start:start+2*stride*4]=raw[40+start:40+start+2*stride*4]
  normal=art.resize((fw,h),Image.Resampling.LANCZOS)
  for f,img in enumerate((normal,ImageEnhance.Brightness(normal).enhance(.55)),60):
   data=img.tobytes()
   for y in range(h):start=(y*nw+f*stride)*4;pixels[start:start+fw*4]=data[y*fw*4:(y+1)*fw*4]
  for y in range(h):assert pixels[y*nw*4:y*nw*4+base*stride*4]==raw[40+y*w*4:40+y*w*4+base*stride*4]
  p.write_bytes(head+pixels);assets.append(p.relative_to(root).as_posix())
 for suffix in ('.sprite','.lowend.sprite'):
  template=(HERE/'icon-templates'/('trapicon'+suffix)).read_bytes();version,fw,w,h,_,count=struct.unpack_from('<HH4I',template,4)
  assert version==31 and count==1 and fw==w and len(template)==40+w*h*4
  p=root/('data/hd/global/ui/hireables/ws_sc2_zergling'+suffix);p.parent.mkdir(parents=True,exist_ok=True);p.write_bytes(template[:40]+art.resize((w,h),Image.Resampling.LANCZOS).tobytes());assets.append(p.relative_to(root).as_posix())
 return assets


