import json, struct, random
from pathlib import Path
from PIL import Image, ImageDraw
p=Path(__file__).parent
out=p/'assets';out.mkdir(exist_ok=True)
def sprite(name,w,h,frames=1):
 im=Image.new('RGBA',(w*frames,h));rng=random.Random(12)
 for f in range(frames):
  tile=Image.new('RGBA',(w,h));pix=tile.load()
  for y in range(h):
   for x in range(w):
    n=rng.randrange(0,5);v=int(20+7*(1-y/h))+n+(7 if f==3 else 0)
    pix[x,y]=(13+n,17+n,26+n,255) if name=='paragon-panel' else (16+n,20+n,29+n,235 if name=='paragon-card' else 255)
  d=ImageDraw.Draw(tile);gold=(139,115,72,255) if f!=2 else (65,62,54,255)
  d.rectangle((1,1,w-2,h-2),outline=gold,width=2)
  d.rectangle((6,6,w-7,h-7),outline=(57,53,44,255),width=1)
  if name=='paragon-panel':
   for x in (22,w-23):
    for y in (22,h-23):d.polygon(((x,y-8),(x+8,y),(x,y+8),(x-8,y)),fill=gold)
   for _ in range(3800):
    xx=rng.randrange(16,w-16);yy=rng.randrange(16,h-16);v=rng.randrange(35,95);d.point((xx,yy),fill=(v,v,v+15,255))
   for rad in (120,210,310,430,540):d.ellipse((w//2-rad,h//2-rad,w//2+rad,h//2+rad),outline=(48,47,54,255),width=1)
   for inset,col in ((3,'#a58d54'),(8,'#514934'),(13,'#34303a')):d.rounded_rectangle((inset,inset,w-inset-1,h-inset-1),radius=22,outline=col,width=2)
   d.line((55,188,w-55,188),fill=gold,width=1)
  im.paste(tile,(f*w,0))
 (out/(name+'.sprite')).write_bytes(struct.pack('<4sHH8I',b'SpA1',31,w,w*frames,h,0,frames,0,0,0,0)+im.tobytes())
 if frames==1:im.save(out/(name+'.png'))
sprite('paragon-panel',2600,1800)
sprite('paragon-card',1220,340)
sprite('paragon-step',64,48,4)
sprite('paragon-reset',480,64,4)
children=[]
def image(name,x,y,asset):children.append(dict(type='ImageWidget',name=name,fields=dict(rect=dict(x=x,y=y),filename='Workshop\\'+asset,enabled=False)))
def text(name,x,y,w,value,size=28,color='$FontColorWhite',align='left',h=52):
 children.append(dict(type='TextBoxWidget',name=name,fields=dict(rect=dict(x=x,y=y,width=w,height=h),text=value,enabled=False,style=dict(pointSize=size,fontColor=color,alignment=dict(h=align,v='center'),options=dict(lineWrap=False)))))
def button(name,x,y,label,command,reset=False):
 children.append(dict(type='ButtonWidget',name=name,fields=dict(rect=dict(x=x,y=y),filename='Workshop\\'+('paragon-reset' if reset else 'paragon-step'),pressedFrame=1,disabledFrame=2,hoveredFrame=3,onClickMessage='PanelManager:ClosePanel:'+command)))
 text(name+'Label',x,y,480 if reset else 64,label,26 if reset else 30,align='center',h=64 if reset else 48)
image('Background',-1300,-900,'paragon-panel')
text('Title',-1220,-855,2440,'PARAGON',42,'$FontColorGold','center',64)
text('Progress',-1220,-785,2440,'Connecting to character...',28,align='center')
text('Help',-1220,-725,2440,'Click: 1 point   /   Ctrl + click: 5   /   Shift + click: all',24,align='center')
names=['Strength','Dexterity','Vitality','Energy','Maximum life','Maximum mana','Flat life','Flat mana','Mana regeneration','Attack speed','Cast rate','Minimum damage','Physical damage','Elemental damage','Impale damage','Impale chance','Bleed damage','Bleed chance','Melee splash damage','Melee splash radius','Aura effect','Reservation efficiency','Summon damage','Summon life','Summon resistances','Elemental resistances','Magic resistance','Physical reduction','Life regeneration','Movement speed','Magic find','Gold find']
starts=[0,4,9,14,18,22,25,29,32]
for c,category in enumerate(['ATTRIBUTES','LIFE & MANA','ATTACK & SPELLS','IMPALE & BLEED','SPLASH & AURAS','SUMMONS','DEFENSE & RECOVERY','MOVEMENT & LOOT']):
 x=-1240+(c%2)*1260;y=-650+(c//2)*350
 image('Card'+str(c),x,y,'paragon-card')
 text('Category'+str(c),x+24,y+10,1170,category,28,'$FontColorGold',h=42)
 text('HeadPoints'+str(c),x+590,y+50,190,'POINTS',20,'$FontColorGold','center',30)
 text('HeadBonus'+str(c),x+795,y+50,190,'BONUS',20,'$FontColorGold','center',30)
 for j,i in enumerate(range(starts[c],starts[c+1])):
  ry=y+85+j*48
  text('Stat'+str(i),x+24,ry,550,names[i],25,h=48)
  text('Points'+str(i),x+590,ry,190,'0' if i<4 else '0 / 50',25,align='center',h=48)
  text('Value'+str(i),x+795,ry,190,'+0',25,align='center',h=48)
  button('Minus'+str(i),x+1020,ry,'-','ParagonMinus'+str(i))
  button('Plus'+str(i),x+1120,ry,'+','ParagonPlus'+str(i))
text('Status',-1220,752,2440,'Connecting to character...',25,align='center')
text('ResetHelp',-1220,858,2440,'Free reset in town',21,align='center',h=36)
button('Reset',-240,800,'Reset all points','ParagonReset',True)
children.append(dict(type='ButtonWidget',name='Close',fields=dict(rect=dict(x=1200,y=-865),filename='PANEL\\closebtn_4x',hoveredFrame=3,onClickMessage='PanelManager:ClosePanel:workshop-paragon/Paragon')))
layout=dict(type='Panel',name='workshop-paragon/Paragon',fields=dict(anchor=dict(x=.5,y=.5),priority=8700),children=children)
raw=json.dumps(layout)
(p/'layout.h').write_text('#pragma once\ninline constexpr char ParagonLayout[]=\n'+'\n'.join('R"layout('+raw[i:i+4000]+')layout"' for i in range(0,len(raw),4000))+';\n')
(p/'layout.json').write_text(json.dumps(layout,indent=2))
