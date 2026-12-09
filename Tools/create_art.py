from pathlib import Path
from PIL import Image,ImageDraw,ImageFont,ImageFilter
import numpy as np, math,json,sys
root=Path(__file__).resolve().parents[1]; A=root/'Assets'; A.mkdir(exist_ok=True)
S=1.5; W,H=1408,1056
P=lambda x:round(x*S)
serif='/usr/share/fonts/truetype/dejavu/DejaVuSerif.ttf'; sans='/usr/share/fonts/truetype/lato/Lato-Medium.ttf'
if len(sys.argv)>1:
 im=Image.open(sys.argv[1]).convert('RGB'); im.save(A/'background_original.jpg',quality=97,subsampling=0)
Image.open(A/'background_original.jpg').resize((P(W),P(H)),Image.Resampling.LANCZOS).save(A/'room.png')
layout=[]
def save(name,img,x,y,w,h):
 img.save(A/(name+'.png'));layout.append(dict(name=name,x=x,y=y,w=w,h=h))
def panel(name,x,y,w,h,r=25,alpha=205):
 ww,hh=P(w),P(h); yy,xx=np.mgrid[0:hh,0:ww]; t=yy/max(1,hh-1); a=np.empty((hh,ww,4),np.uint8);a[:,:,:3]=np.stack([19+13*(1-t),31+17*(1-t),57+24*(1-t)],axis=-1).astype(np.uint8);a[:,:,3]=alpha
 img=Image.fromarray(a); mask=Image.new('L',(ww,hh));ImageDraw.Draw(mask).rounded_rectangle((1,1,ww-2,hh-2),radius=P(r),fill=alpha);img.putalpha(mask); d=ImageDraw.Draw(img);d.rounded_rectangle((1,1,ww-2,hh-2),radius=P(r),outline=(142,177,223,155),width=P(1));d.line((P(r),2,ww-P(r),2),fill=(191,218,250,180),width=1);save(name,img,x,y,w,h)
panel('header',10,12,1388,84,29,244);panel('preset_frame',437,29,485,53,27,239);panel('modulation_glass',363,293,674,96,23,218);panel('reverb_glass',84,431,420,393,47,190);panel('mod_glass',905,431,423,393,47,190);panel('tone_glass',139,839,1138,132,34,205)
# Independent metallic knob artwork. No pixels sampled from the selected reference.
def knob(name,dim,cloud=False):
 n=P(dim); y,x=np.mgrid[0:n,0:n]; X=(x-(n-1)/2)/(n/2);Y=(y-(n-1)/2)/(n/2);r=np.hypot(X,Y);a=np.arctan2(Y,X);rng=np.random.default_rng(80);grain=rng.normal(0,1.7,r.shape);brush=3.0*np.sin(r*850)+2*np.sin(r*190)+grain;light=26*np.cos(a+.95)+15*np.cos(a*2+1.3)+10*np.cos(a*5-.8);v=64+light+brush+14*(1-r);v=np.where(r>.78,45+40*np.cos(a+1.2)+25*np.sin((r-.78)*140),v);v=np.where((r>.84)&(r<.875),129+70*np.cos(a+1.2),v);v=np.where((r>.875)&(r<.92),20+12*np.cos(a),v);v=np.where((r>.92)&(r<.96),65+50*np.cos(a+1.5),v)
 rgb=np.stack([v*.88,v*.99,v*1.27+12],-1)
 if cloud:
  noise=np.zeros_like(r)
  for k,amp in [(6,1),(13,.55),(30,.24),(70,.11)]:
   z=Image.fromarray(rng.integers(0,256,(k,k),dtype=np.uint8)).resize((n,n),Image.Resampling.BICUBIC);noise+=np.asarray(z)/255.*amp
  cloudmask=np.clip((noise-.75)*2.6,0,1)*np.clip((Y-.12)*3,0,1)*(r<.79);rgb=rgb*(1-cloudmask[:,:,None]*.8)+np.array([164,173,218])*cloudmask[:,:,None]*.8
 alpha=np.clip((.985-r)*n/2,0,1)*255; out=np.dstack([np.clip(rgb,0,255),alpha]).astype(np.uint8);Image.fromarray(out).save(A/(name+'.png'))
knob('knob_main',320,True);knob('knob_small',106);knob('knob_trim',72)
# Transparent title and captions, rendered separately from panels.
def text_asset(name,text,x,y,w,h,sz,font=serif,tracking=0,color=(210,228,252,255)):
 img=Image.new('RGBA',(P(w),P(h)));d=ImageDraw.Draw(img);f=ImageFont.truetype(font,P(sz)); widths=[d.textlength(c,font=f) for c in text];total=sum(widths)+P(tracking)*(len(text)-1);cur=(img.width-total)/2;bb=f.getbbox(text);ty=(img.height-(bb[3]-bb[1]))/2-bb[1]
 for c,ww in zip(text,widths):d.text((round(cur),round(ty)),c,font=f,fill=color);cur+=ww+P(tracking)
 save(name,img,x,y,w,h)
text_asset('brand','D.A PRODUCTION',104,36,244,36,22,sans,2)
text_asset('title','DREAM ROOM',390,155,628,70,49,serif,11)
text_asset('subtitle','REVERB  ·  CHORUS  ·  PITCH MOVEMENT',350,248,708,40,15,sans,4)
text_asset('reverb_title','REVERB',194,440,210,30,17,sans,4);text_asset('mod_title','MODULATION',1000,440,240,30,17,sans,4)
# Logo, crescent and ornamental rules as individually transparent pieces.
for name,x,y,w,h in [('moon_logo',51,28,48,53),('moon_title',672,112,64,52),('star',590,221,228,27)]:
 im=Image.new('RGBA',(P(w),P(h)));d=ImageDraw.Draw(im)
 if name=='star':
  cy=P(h/2);cx=P(w/2);d.line((0,cy,cx-P(16),cy),fill=(154,184,228,180),width=1);d.line((cx+P(16),cy,P(w),cy),fill=(154,184,228,180),width=1);d.polygon([(cx,cy-P(10)),(cx+P(4),cy-P(3)),(cx+P(12),cy),(cx+P(4),cy+P(3)),(cx,cy+P(10)),(cx-P(4),cy+P(3)),(cx-P(12),cy),(cx-P(4),cy-P(3))],fill=(224,240,255,255))
 else:
  d.ellipse((P(7),P(4),P(w-6),P(h-3)),fill=(226,237,253,255));d.ellipse((P(19),0,P(w+5),P(h-12)),fill=(0,0,0,0))
 save(name,im,x,y,w,h)
controls=[('dream','DREAM',704,580,344,65,'65 %'),('size','ROOM SIZE',197,540,119,72,'72 %'),('decay','DECAY',395,540,119,20,'4.20 s'),('pre','PRE-DELAY',197,713,119,9.6,'24 ms'),('damp','DAMP',395,713,119,58,'58 %'),('chorus','CHORUS',1017,540,119,46,'46 %'),('drift','DRIFT',1216,540,119,32,'32 %'),('width','WIDTH',1017,713,119,80,'120 %'),('mix','MIX',1216,713,119,70,'70 %'),('tone','TONE',235,883,77,50,'+0.0 dB'),('low','LOW CUT',427,883,77,8.5,'120 Hz'),('high','HIGH CUT',985,883,77,70.3,'14.5 kHz'),('output','OUTPUT',1182,883,77,66.7,'0.0 dB')]
for id,label,cx,cy,d,v,display in controls:
 y=cy+d/2+1; sz=29 if id=='dream' else 16;h=40 if id=='dream' else 25
 text_asset('label_'+id,label,cx-(220 if id=='dream' else 93),y,440 if id=='dream' else 186,h,sz,serif,5 if id=='dream' else 2)
# Independently drawn native-style toolbar glyphs, not font-dependent.
for name,cx in [('save_icon',976),('copy_icon',1041),('undo_icon',1161),('redo_icon',1226),('power_icon',1346)]:
 im=Image.new('RGBA',(P(38),P(38)));q=ImageDraw.Draw(im); col=(218,235,255,255); width=P(2)
 def line(points):q.line([(P(x),P(y)) for x,y in points],fill=col,width=width,joint='curve')
 if name=='save_icon':
  line([(8,6),(26,6),(31,11),(31,32),(7,32),(7,6),(8,6)]);line([(12,6),(12,15),(25,15),(25,6)]);line([(12,32),(12,21),(26,21),(26,32)])
 elif name=='copy_icon':
  line([(7,25),(7,7),(25,7),(25,12)]);line([(12,12),(30,12),(30,31),(12,31),(12,12)])
 elif name in ['undo_icon','redo_icon']:
  flip=name=='redo_icon'; pts=[(11,10),(5,16),(11,22)]; line([(38-x if flip else x,y) for x,y in pts]);pts=[(5,16),(23,16),(29,19),(31,24),(28,29),(22,30)];line([(38-x if flip else x,y) for x,y in pts])
 else:
  q.arc((P(7),P(7),P(31),P(31)),start=310,end=590,fill=col,width=width);line([(19,3),(19,18)])
 save(name,im,cx-19,35,38,38)

# Preview uses same position data, assets, and independently rendered dynamic arcs.
base=Image.open(A/'room.png').convert('RGBA');
for a in layout:base.alpha_composite(Image.open(A/(a['name']+'.png')).convert('RGBA'),(P(a['x']),P(a['y'])))
d=ImageDraw.Draw(base)
def center(txt,x,y,sz=17):d.text((P(x),P(y)),txt,anchor='mm',font=ImageFont.truetype(sans,P(sz)),fill=(220,235,255,255))
for id,label,cx,cy,diam,v,display in controls:
 rr=diam/2-5; box=(P(cx-rr),P(cy-rr),P(cx+rr),P(cy+rr));d.arc(box,135,405,fill=(56,77,113,255),width=P(5 if diam<200 else 9));d.arc(box,135,135+270*v/100,fill=(161,209,255,255),width=P(4 if diam<200 else 8));n=diam-17 if diam<200 else diam-24;asset='knob_main' if diam>200 else 'knob_small' if diam>100 else 'knob_trim';base.alpha_composite(Image.open(A/(asset+'.png')).resize((P(n),P(n)),Image.Resampling.LANCZOS),(P(cx-n/2),P(cy-n/2)));d=ImageDraw.Draw(base);a=math.radians(135+270*v/100);r1=n*.31;r2=n*.43;d.line((P(cx+r1*math.cos(a)),P(cy+r1*math.sin(a)),P(cx+r2*math.cos(a)),P(cy+r2*math.sin(a))),fill=(236,246,255,255),width=P(3 if diam<200 else 6));center(display,cx,cy+diam/2+(55 if id=='dream' else 34),21 if id=='dream' else 16)
center('‹',467,54,30);center('PRESETS  ·  Moonlit Bedroom',680,54,19);center('›',894,54,30);center('DEPTH',983,320,15);center('35 %',982,355,19);d.arc((P(895),P(319),P(937),P(361)),135,405,fill=(56,77,113,255),width=P(3));d.arc((P(895),P(319),P(937),P(361)),135,229.5,fill=(170,217,255,255),width=P(3))
pts=[(P(385+i),P(344+17*math.sin(i/23)*math.sin(math.pi*i/460))) for i in range(461)];d.line(pts,fill=(155,209,255,255),width=P(2));
for i in range(50):
 x=537+7*i;h=4+32*math.exp(-((i-20)/9)**2)+10*math.exp(-((i-42)/5)**2);d.line((P(x),P(902-h),P(x),P(902)),fill=(152,205,255,220),width=P(2))
d.rounded_rectangle((P(10),P(12),P(1398),P(1044)),radius=P(30),outline=(139,171,215,180),width=P(1));base.convert('RGB').save(root/'Artwork'/'Assembled-Preview.png');(root/'GUI'/'Layout.json').write_text(json.dumps({'referenceCoordinates':[W,H],'editorSize':[1056,792],'assets':layout,'controls':controls},indent=2));
(root/'GUI'/'ArtLayout.h').write_text('#pragma once\nstruct ArtItem { const char* file; float x,y,w,h; };\ninline constexpr ArtItem artItems[] = {\n'+''.join('{"'+a['name']+'_png",'+','.join(str(a[k])+'.0f' for k in ['x','y','w','h'])+'},\n' for a in layout)+'};\n')
