import json
from pathlib import Path
from PIL import Image,ImageDraw,ImageFont
p=Path(__file__).parent
layout=json.loads((p/'layout.json').read_text())
im=Image.new('RGBA',(2600,1800))
for child in layout['children']:
 f=child['fields'];r=f.get('rect',{});x=r.get('x',0)+1300;y=r.get('y',0)+900
 if child['type'] in ('ImageWidget','ButtonWidget'):
  asset=p/'assets'/(f.get('filename','').split('\\')[-1]+'.sprite')
  if asset.exists():
   import struct
   b=asset.read_bytes();_,_,w,total,h,_,frames,*_=struct.unpack('<4sHH8I',b[:40]);a=Image.frombytes('RGBA',(total,h),b[40:]);im.alpha_composite(a.crop((0,0,w,h)),(x,y))
 elif child['type']=='TextBoxWidget':
  s=f['style'];font=ImageFont.truetype('C:/Windows/Fonts/georgia.ttf',s['pointSize']);d=ImageDraw.Draw(im);t=f['text'];box=d.textbbox((0,0),t,font=font);tw=box[2];tx=x+(r['width']-tw)//2 if s['alignment']['h']=='center' else x
  color='#d7bd85' if s['fontColor']=='$FontColorGold' else '#dcd7ca'
  d.text((tx,y+(r['height']-(box[3]-box[1]))//2-box[1]),t,font=font,fill=color)
im.resize((1300,900)).save(p/'menu-preview.png')
