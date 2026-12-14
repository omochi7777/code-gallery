"""月の渡し / Moon Crossing   ·   Python 3, NumPy, Pillow"""
import sys
import random
import numpy as np
from PIL import Image, ImageDraw

random.seed(32)
rng = np.random.default_rng(12)
U = random.uniform
W, H, shore = 2400, 1440, 871
# --wide は展示室の横長の表紙用
wide = '--wide' in sys.argv
offset = 1570 if wide else 0
W += offset
x = np.arange(W, dtype='f') - offset
y = np.arange(H, dtype='f')[:, None]

def texture(w,h):
    cloud = rng.normal(size=(h,w)).astype('f')
    return np.asarray(Image.fromarray(cloud).resize((W,H),3))

def paper(rgb):
    return Image.fromarray(rgb.clip(0,255).astype('uint8'))

# 01  月のまわりに、薄い雲を何層も重ねる
mx, my, radius = 1510, 416, 221
r = np.hypot(x-mx, y-my)
cloud = sum(texture(10*2**i, 13*2**i)*.59**i for i in range(8))
sky = [12,33,46] + (y/shore)**1.6 * np.array([114,139,125], 'f')
sky = sky[:,None,:] + np.exp(-r[...,None]/409)*[96,85,58]
sky += cloud[...,None]*[4,5,5]
sky += (r[...,None]<radius)*([249,230,183] + cloud[...,None]*5 - sky)
mist = sum(texture(5*2**i,66*2**i)*.68**i for i in range(7))
sky -= (np.maximum(mist-.7,0)*np.exp(-((y-595)/144)**2))[...,None]*[25,24,19]
scene = paper(sky)
pen = ImageDraw.Draw(scene,'RGBA')
for _ in range(1500):
    a,b = U(0,W), U(0,655)
    if np.hypot(a-offset-mx,b-my) > radius+10:
        s = U(.3,1.7)
        pen.ellipse((a-s,b-s,a+s,b+s),(238,236,205,int(U(28,183))))

# 02  峠をずらして重ね、近い尾根には針葉樹を植える
def pine(a,b,h,col):
    pen.line((a,b,a,b-h),col,max(1,int(h*.022)))
    for j in range(28):
        t = U(.05,.98)
        z = b-h+t*h
        w = h*t*U(.06,.2)
        pen.polygon([(a,z-.16*h),(a-w,z),(a,z-.04*h),(a+w*.84,z+.03*h)],col)

for n,ink in enumerate(['#749797','#547981','#375967','#213f4c','#102c36']):
    ridge = 580+87*n - (100+n*60)*np.minimum(1.4,((x-mx)/1320)**2)
    ridge += np.sin(x/221+2*n)*57 + np.cos(x/104+4*n)*23
    for i in range(9):
        grid = np.linspace(0,W,6*2**i)
        ridge += np.interp(x+offset,grid,rng.normal(0,48*.56**i,len(grid)))
    for i,h in enumerate(ridge):
        pen.line((i,int(h),i,shore),ink)
        if n>1 and random.random()<.35:
            pine(i,h+6,U(10,14+14*(n-2)**2),ink)

# 03  波の高さに応じて、上下を反転した空の参照位置を変える
rgb = np.asarray(scene).astype('f')
depth = (y[shore:]-shore)/(H-shore)
waves = sum(texture(39*2**i,462*2**i)[shore:] * .68**i for i in range(3))
sample = shore-1-(depth**.78)*841+waves*(7+103*depth)
mirror = rgb[sample.clip(0,shore-1).astype(int),np.arange(W)]
water = mirror*(.87-.4*depth[...,None])+[6,14,19]
water += waves[...,None]*[4,6,6]
rgb[shore:] = water
scene = paper(rgb)
pen = ImageDraw.Draw(scene,'RGBA')
for _ in range(6500):
    a,b = U(0,W),U(shore,H)
    length = U(1,12)*(1+(b-shore)/240)
    col = (247,228,174) if abs(a-offset-mx)<U(121,371) else (158,200,203)
    pen.line((a,b,a+length,b),(*col,int(U(10,74))),int(U(1,4)))

# 04  一艘の舟と、ひとつの灯り
base = scene
scene = base.crop((offset,0,W,H))
pen = ImageDraw.Draw(scene,'RGBA')
ink = '#0b2027'
pen.polygon([(1100,1052),(1190,1063),(1340,1060),(1392,1048),
             (1356,1086),(1152,1086),(1124,1074)],ink)
pen.line((1124,1064,1220,1073,1338,1069,1373,1061),'#855742',3)
pen.polygon([(1187,1065),(1198,1012),(1218,990),(1237,998),(1254,1065)],ink)
pen.ellipse((1211,967,1237,999),ink)
pen.polygon([(1187,986),(1224,961),(1263,984)],ink)
pen.line((1143,1124,1272,1019),ink,5)
pen.line((1218,1011,1240,1040,1260,1025),ink,10)
pen.line((1341,1061,1341,986,1371,986,1371,1009),ink,4)
pen.rounded_rectangle((1360,1002,1382,1032),7,'#fff5b2')
for _ in range(95):
    a,b=U(1135,1352),1086+random.expovariate(.05)
    pen.line((a,b,a+U(4,38),b),(7,24,30,126),3)
for _ in range(82):
    a,b=rng.normal(1371,14),1092+random.expovariate(.021)
    pen.line((a,b,a+U(2,16),b),(255,170,72,155),3)
base.paste(scene,(offset,0))
rgb = np.asarray(base).astype('f')
rgb += np.exp(-np.hypot(x-1371,y-1016)[...,None]/31)*[252,121,19]
rgb += rng.normal(0,4,(H,W,1))
if wide:
    paper(rgb).resize((2600,943),1).save('Cover.jpg',quality=90)
else:
    paper(rgb).resize((1800,1080),1).save('Moon.jpg',quality=92)
