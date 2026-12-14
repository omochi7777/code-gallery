import numpy as np,random as R,math
from PIL import Image,ImageDraw,ImageFilter
R.seed(81);np.random.seed(81)
r=R.random;u=R.uniform
W,H=3600,2160
Y,X=np.mgrid[:H,:W].astype('f')
def noise(w,h):return np.array(Image.fromarray(np.random.randn(h,w).astype('f')).resize((W,H),3))
def img(a):return Image.fromarray(a.clip(0,255).astype('uint8'))
t=np.clip(Y/1450,0,1)
sky=[34,59,96]+(t**1.7)[...,None]*[221,108,17]+np.sin(t*3.14)[...,None]*[36,56,65]
f=sum(noise(6*2**i,14*2**i)*.59**i for i in range(9))
sky-=np.clip((f+.22)*.82,0,1)[...,None]*[43,47,48]
sky+=np.exp(-((X-2050)/990)**2-((Y-1280)/370)**2)[...,None]*[49,32,15]
sky+=np.maximum(0,noise(14,340))[...,None]*t[...,None]**3*14
im=img(sky);del sky
d=ImageDraw.Draw(im)
def C(c):return tuple(int(max(0,min(255,i))) for i in c)
def box(x,y,w,h,c):d.rectangle((x,y,x+w,y+h),C(c))
def line(a,b,c,w=1):d.line([a,b],C(c),w)
def light(x,y,s,c):d.ellipse((x-s,y-s,x+s,y+s),C(c))
warm=[[255,181,94],[255,223,166],[255,247,208],[237,153,82],[191,216,229]]
B=1590
def block(x,y,w,b,c,p):
 c=np.array(c)+u(-10,10);side=w*u(.12,.4)
 box(x,y,w,b-y,c);box(x,y,side,b-y,c-13);box(x,y,w,2,c+24)
 for i in range(int(w/13)):
  a=x+u(0,w*.8);h=u(1,w*.14)
  box(a,y-h,w*u(.02,.18),h,c-5)
  if r()<.28:line((a,y-h),(a,y-h-u(3,w*.32)),c,2)
 if w>115:light(x+w-3,y,2,[255,63,33])
 glass=r()<.5
 for a,z in [(x,side),(x+side,w-side)]:
  n=max(1,int(z/(p*u(.35,.85))));q=z/n
  for i in range(n):box(a+i*q,y,1,b-y,c+u(-22,20))
  for j in range(int((b-y)/p)):
   v=y+j*p+3
   base=c+(0 if a==x else 16)+u(-12,10)
   if glass:box(a,v,z,p*.73,base)
   if r()<.18:box(a,v,z,1,c+20)
   prob=r()**3*.58;lamp=R.choice(warm)
   for i in range(n):
    l=a+i*q+1;lit=r()<prob
    k=np.array(lamp)*u(.52,1.17) if lit else base+u(-25,17)
    box(l,v,q*.76,p*.55,k)
    if lit:
     box(l,v,q*.76,1,k*1.45)
     if r()<.6:box(l,v+p*.31,q*.4,p*.24,k*.4)
     if q>8:line((l+q*.45,v),(l+q*.45,v+p*.55),c)
def tower(x,b,h):
 def pt(t,s):return x+s*h*(.011+.134*(1-t)**4+.028*(1-t)),b-h*t
 steel=[70,51,57];fire=[255,119,37]
 for i in range(35):
  t=i/50
  for s in [-1,1]:
   for j in [s,-s]:
    a,e=pt(t,s),pt(t+.02,j)
    line(a,e,steel,9 if s==j else 5);line(a,e,fire,4 if s==j else 2)
   line(pt(t,-1),pt(t,1),steel,2);light(*pt(t,s),3,[255,210,109])
 for i in range(18):
  v=b-h*(.7+i/60);w=10-i*.46
  box(x-w,v-h/60,w*2,h/60+1,fire if i%4<2 else [227,210,177])
  if i%4==1:light(x,v,4,[255,55,15])
 for t,w,m in [(.45,64,42),(.69,31,29)]:
  v=b-h*t;box(x-w,v,w*2,m,steel)
  for i in range(3):box(x-w,v+i*m*.34,w*2,4,fire)
  for i in range(-w,w,6):box(x+i,v+6,4,7,[255,228,142])
for layer in range(6):
 x=-100
 while x<W:
  w=u(32,104)*(1+layer*.19)
  y=1340+layer*24-u(38,270)*(1-layer*.12)-150*math.cos(x/560)**4
  if layer==2 and r()<.26:y-=u(120,400)
  if layer>=4:y+=80
  block(x,y,w,B,[137-21*layer,125-15*layer,139-14*layer],6+layer*2)
  x+=w*u(.64,1.25)
 if layer==2:tower(2230,1400,1030)
 if layer==3:
  for x,y,w in [(70,630,235),(405,799,202),(690,452,250),(939,881,135),(2820,782,170),(3130,528,278),(3410,715,240)]:block(x,y,w,B,[36,50,71],17)
box(0,1545,W,46,[20,31,46])
for i in range(480):
 x=u(0,W);box(x,1547,u(2,26),u(1,6),R.choice(warm) if r()<.41 else [55,69,81])
for x in range(-50,W,394):
 box(x,1490,54,100,[19,27,40]);box(x-23,1490,100,33,[24,33,45])
box(0,1474,W,30,[22,28,41]);box(0,1477,W,3,[106,89,81])
for x in range(1060,1920,144):
 box(x,1443,141,30,[118,129,140]);box(x,1467,141,4,[164,66,38])
 for j in range(11):box(x+4+j*12,1449,9,12,R.choice(warm[1:3]))
for x in range(0,W,155):
 box(x,1407,3,70,[21,29,42]);line((x,1411),(x+155,1411),[29,36,48],2)
 if r()<.48:light(x,1441,4,warm[1])
a=np.array(im).astype('f')
z=(Y-B).clip(0)/570
wave=noise(160,950)+.6*noise(420,1900)+.42*noise(48,420)
iy=(B-2-(Y-B)*1.55+wave*(7+110*z)).clip(0,B-1).astype(int)
ix=(X+wave*(2+13*z)).clip(0,W-1).astype(int)
water=a[iy,ix]*(.77-.23*z[...,None])+[8,16,25]
for x in range(0,W,155):
 water[B:]+=((np.maximum(wave[B:]-1.4,0))*np.exp(-((X[B:]-x)/(12+z[B:]*65))**2-4*z[B:]))[...,None]*[190,100,35]
a[B:]=water[B:]
im=img(a);d=ImageDraw.Draw(im)
for i in range(14):
 x=u(1230,1670);y=810-(x-1230)*.36+u(-65,65);w=u(4,13)
 for s in [-1,1]:d.line([(x,y),(x+s*w*.45,y-w*.36),(x+s*w,y-w*u(-.1,.65))],(36,43,57),2)
a=np.array(im).astype('f')
glow=img((a-139).clip(0)*2)
for rad,k in [(5,.38),(22,.27),(80,.37)]:a+=np.asarray(glow.filter(ImageFilter.GaussianBlur(rad)))*k
a*=(1-.17*((X/W-.5)**2+(Y/H-.5)**2)*2)[...,None]
a+=np.random.randn(H,W,1)*2.7
im=img(a).resize((3000,1800),1)
im.save('Dusk.png')
im.resize((1500,900),1).save('Dusk.jpg',quality=93)
