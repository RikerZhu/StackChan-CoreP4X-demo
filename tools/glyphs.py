"""Bake the small Montserrat subset and high-resolution icon masks."""
from PIL import Image, ImageDraw, ImageFont
import math,sys
S=6
out=open('Panel/Glyphs.h','w')
print('#pragma once\nnamespace glyph {\nstruct Mask { int w,h; const unsigned char *pixels; };',file=out)
def emit(name,im):
    im=im.resize((im.width//S,im.height//S),Image.Resampling.LANCZOS)
    print('constexpr unsigned char p%s[]={'%name,file=out)
    for y in range(im.height):
        print(','.join(map(str,im.crop((0,y,im.width,y+1)).getdata()))+',',file=out)
    print('}; constexpr Mask %s={%d,%d,p%s};'%(name,im.width,im.height,name),file=out)
def label(name,text,size,space):
    f=ImageFont.truetype(sys.argv[1],size*S)
    widths=[f.getlength(c) for c in text]
    im=Image.new('L',(int((sum(widths)+space*S*len(text))//S+6)*S,(size+10)*S))
    d=ImageDraw.Draw(im)
    x=2*S
    for c,w in zip(text,widths):
        d.text((x,0),c,font=f,fill=255)
        x+=w+space*S
    a,b,c,e=im.getbbox()
    w,h=math.ceil((c-a)/S)+2, math.ceil((e-b)/S)+2
    l,t=(a+c-w*S)//2,(b+e-h*S)//2
    emit(name,im.crop((l,t,l+w*S,t+h*S)))
for t in ['REC','PLAY','LEFT','RIGHT','LIMIT','AUDIO','EMPTY','CHECK']:
    label(t,t,15,1.6)
label('OFF','OFF',11,0.5)
for k,c in enumerate('0123456789.s/'):
    label('num%d'%k,c,18,0)
print('constexpr Mask numbers[]={'+','.join('num%d'%i for i in range(13))+'};',file=out)
def icon():
    im=Image.new('L',(48*S,48*S))
    return im,ImageDraw.Draw(im)
def line(points,w):
    d.line([(x*S,y*S) for x,y in points],255,width=int(S*w),joint='curve')
    for x,y in points:
        d.ellipse(((x-w/2)*S,(y-w/2)*S,(x+w/2)*S,(y+w/2)*S),fill=255)
im,d=icon()
line([(15,6),(33,24),(15,42)],2.2)
for k in range(4): emit('arrow%d'%k,im.rotate(90*k))
im,d=icon()
d.ellipse([10*S,10*S,38*S,38*S],fill=255)
emit('record',im)
im,d=icon()
p=[(15,11),(15,37),(37,24)]
d.polygon([(x*S,y*S) for x,y in p],255)
line(p+[p[0]],4)
emit('play',im)
im,d=icon()
d.ellipse([15*S,15*S,33*S,33*S],outline=255,width=2*S)
for k in range(8):
    a=k*math.pi/4
    line([(24+math.cos(a)*r,24+math.sin(a)*r) for r in (14,18)],2)
emit('sun',im)
im,d=icon()
d.ellipse([11*S,11*S,37*S,37*S],outline=255,width=2*S)
d.ellipse([21*S,21*S,27*S,27*S],fill=255)
for k in range(4):
    a=k*math.pi/2
    line([(24+math.cos(a)*r,24+math.sin(a)*r) for r in (9,17)],2)
emit('target',im)
im,d=icon()
line([(8,22),(24,8),(40,22)],2)
line([(12,19),(12,37),(20,37),(20,26),(28,26),(28,37),(36,37),(36,19)],2)
emit('house',im)
print('}',file=out)
