// After rain | Procedural window study. All distances in 1920x1080 screen units.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>
#include <cstdlib>
#include <random>
#include <cstdint>
using namespace std;
using F = float;
const F pi = 3.14159265f;
F sq(F x) {return x*x;}
F sat(F x) {return clamp(x, 0.f, 1.f);}
F mix(F x, F y, F a) {return x+(y-x)*a;}
F smooth(F a, F b, F v) {F t = sat((v-a)/(b-a));return t*t*(3-2*t);}

struct RGB{
    F r = 0, g = 0, b = 0;
    RGB operator*(F v) const {return {r*v, g*v, b*v};}
    RGB operator+(RGB c) const {return {r+c.r, g+c.g, b+c.b};}
    RGB operator-(RGB c) const {return {r-c.r, g-c.g, b-c.b};}
    void operator+=(RGB c) {*this = *this+c;}
};
RGB mix(RGB x, RGB y, F t) {return x+(y-x)*t;}
mt19937 gen;
F rnd() {return (gen()>>8)*5.96046448e-8f;}
F rnd(F a, F b) {return mix(a, b, rnd());}

unsigned hash32(unsigned v) {
    v^= v>>16; v*=0x7feb352d; v^= v>>15; v*=0x846ca68b; return v^(v>>16);
}
F hash2(int x, int y) {return (hash32(x*1597334677u+y*3812015801u)>>8)*5.96046448e-8f;}

F noise(F x, F y) {
    int i = floorf(x), j = floorf(y); x-=i;y-=j;x = x*x*(3-2*x);y = y*y*(3-2*y);
    return mix(mix(hash2(i, j), hash2(i+1, j), x), mix(hash2(i, j+1), hash2(i+1, j+1), x), y);
}

struct Map{
    int w, h;vector<RGB> p;
    Map(int W, int H):w(W), h(H), p(w*h) {}
    RGB &at(int x, int y) {return p[x+y*w];}
    RGB sample(F x, F y) const {
        x = clamp(x, 0.f, w-1.01f);y = clamp(y, 0.f, h-1.01f);
        int i = x, j = y;const RGB *a = &p[i+w*j];
        return mix(mix(a[0], a[1], x-i), mix(a[w], a[w+1], x-i), y-j);
    }
    void rect(int x, int y, int X, int Y, RGB c, F alpha = 1) {
        for (int j = max(0, y);j<min(h, Y);j++) for (int i = max(0, x);i<min(w, X);i++)
            at(i, j) = mix(at(i, j), c, alpha);
    }
    void blur(int r, int count = 3) {
        Map temp(w, h);
        for (int k = 0;k<count;k++) {
            #pragma omp parallel for
            for (int j = 0;j<h;j++) {
                RGB c = {};
                for (int x = -r;x<=r;x++)c+=at(max(0, x), j);
                for (int i = 0;i<w;i++) {temp.at(i, j) = c*(1.f/(2*r+1));c+=at(min(w-1, i+r+1), j)-at(max(0, i-r), j);}
            }
            #pragma omp parallel for
            for (int i = 0;i<w;i++) {
                RGB c = {};
                for (int y = -r;y<=r;y++)c+=temp.at(i, max(0, y));
                for (int j = 0;j<h;j++) {at(i, j) = c*(1.f/(2*r+1));c+=temp.at(i, min(h-1, j+r+1))-temp.at(i, max(0, j-r));}
            }
        }
    }
};
// Environment in a wider angular range than the camera. Bright sources are
// carried separately so that the diaphragm can be rendered in screen space.
const int MX = 2400, MY = 1880;const F ox = 3840, oy = 3220, unit = 4;
int X(F u) {return (u+ox)/unit;}int Y(F v) {return (v+oy)/unit;}
Map scene(MX, MY), env(MX, MY);

struct Lamp{F x, y, r;RGB c;};
vector<Lamp> lamps;
const RGB amber{1, .33, .068}, peach{1, .54, .26}, warm{1, .79, .55}, ice{.23, .73, 1}, blue{.037, .39, 1}, aqua{.013, 1, .82}, red{1, .014, .005};

void light(F x, F y, F rad, RGB c) {lamps.push_back({x, y, rad, c});}

void rect(F x, F y, F w, F h, RGB c, F a = 1) {scene.rect(X(x), Y(y), X(x+w)+1, Y(y+h)+1, c, a);}
const F hx = 1140, hy = 636;

void city() {
    gen.seed(4362);
    for (int j = 0;j<MY;j++) for (int i = 0;i<MX;i++) {
        F x = i*unit-ox, y = j*unit-oy;
        F cloud = noise(x*.00096f, y*.002f)*.65f+noise(x*.003f, y*.006f)*.27f+noise(x*.006f, y*.021f)*.08f;
        F h = expf(-sq((hy-y)/1250)), sun = expf(-sq((x-1120)/800)-sq((y-560)/440));
        RGB sky = mix(RGB{.008, .044, .113}, RGB{.049, .249, .52}, h)+RGB{.22, .135, .092}*sun;
        scene.at(i, j) = sky*(.50f+cloud*.68f);
    }
    for (int k = 0;k<4;k++) {
        F gap = 35+powf(k, 2.15)*31;
        for (int side:{-1, 1}) for (F d = gap;d<5300;) {
            F w = rnd(59, 136)*(k*.46+1), x = hx+side*d-(side<0?w:0);
            F roof = hy-(rnd(80, 310)+d*rnd(.26, 1.44))*(1+.13*k);
            RGB c = mix(RGB{.0017, .005, .011}, RGB{.064, .142, .26}, expf(-1.77f*k)*.87f)*rnd(.54, 1.2);
            rect(x, roof, w, hy-roof, c);
            rect(x+w*.67f, roof, w*.33, hy-roof, c*rnd(.34, .93));
            rect(x+w*.2, roof-19, w*.23, 20, c);
            if (rnd()<.29) {rect(x+w*.2, roof-108, 4, 108, c);light(x+w*.2, roof-109, 40, red*rnd(.01, .17));}
            F step = (10+7*k)*rnd(.68, 1.14);
            for (F y = roof+step;y<hy;y+=step) {
                F amount = rnd(-.48, .65);
                for (F a = x+step*.38;a<x+w-step*.64;a+=step*.78) {
                    if (rnd()<amount) {
                        RGB win = (rnd()<.38?peach:ice)*rnd(.018, .36);
                        rect(a, y, step*.34, step*.36, win);
                    }
                }
            }
            d+=w+rnd(-4, 13);
        }
    }
    // The opening between the facades and the shopfronts.
    rect(1420, -510, 186, 1138, {.002, .007, .015});
    rect(1610, -150, 440, 770, {.003, .013, .019});
    rect(-250, -520, 675, 1150, {.004, .009, .016});
    rect(432, -100, 164, 740, {.008, .019, .029});
    for (int i = 0;i<55;i++) {
        F x = rnd(-500, 2470), s = abs(x-hx)*.12+13;
        rect(x, hy-s*1.65f, s*.71, s*1.76f, (rnd()<.52?amber:blue)*rnd(.003, .13));
    }
    for (int i = 0;i<12;i++) {
        rect(1460, -180+i*56, 98, 19, ice*rnd(.007, .082));
        rect(1660, 70+i*34, 203, 11, aqua*rnd(.01, .085));
    }
    for (int i = 0;i<24;i++) {
        F x = rnd(-520, 2490), y = rnd(425, 658);
        light(x, y, rnd(29, 58), (rnd()<.5?ice:peach)*powf(rnd(), 3)*.52);
    }
    // High-intensity discharge lamps and neon reflected in the asphalt.
    for (int i = 0;i<11;i++) {
        F f = powf(.764, i);
        F x = hx-930*f, y = hy-613*f;
        rect(x-41*f, y, 9*f, hy-y, {.003, .008, .016});
        rect(x-41*f, y, 44*f, 6*f, {.003, .008, .016});
        light(x, y, 68+f*12, amber*(.13+2.85*powf(f, 1.31f)));
        light(x+15*f, y+2, 69, peach*(.48*f));
    }
    for (int i = 0;i<8;i++) {
        F f = powf(.705, i);
        light(hx+881*f, hy-448*f, 55+f*13, warm*(1.5*f));
    }
    for (int i = 0;i<4;i++)light(30+i*101, 477+14*i, 62, peach*rnd(.47, 2.13));
    for (int i = 0;i<4;i++)light(1750+i*77, 451-19*i, 68, ice*rnd(.82, 1.6));
    for (int i = 0;i<5;i++)light(1597, 207+i*54, 60, aqua*rnd(.22, .61));
    light(1348, 377, 59, aqua*1.84);
    light(1291, 375, 53, aqua*.25);
    light(505, 360, 61, red*1.24);
    light(497, 222, 59, red*.17);
    light(823, 510, 50, red*1.43);
    light(148, 234, 69, amber*.44);
    light(114, 212, 64, amber*.79);
    light(1805, 54, 77, blue*.64);
    light(1882, 49, 79, blue*.45);
    for (int i = 0;i<9;i++)light(rnd(-50, 700), rnd(510, 640), rnd(35, 65), amber*rnd(.02, .34));
    for (int i = 0;i<168;i++) {
        F x = rnd(-2850, 4420), y = rnd(256, 680);
        if (x<0||x>1920)light(x, y, rnd(37, 95), (rnd()<.5?peach:ice)*rnd(.05, 1.86));
    }
    for (int j = Y(hy);j<MY;j++) for (int i = 0;i<MX;i++) {
        F x = i*unit-ox, y = j*unit-oy-hy;
        F wet = noise(x*.007f, y*.17f);
        RGB c = scene.at(clamp(i+int((wet-.5f)*(14+.1*y)), 0, MX-1), max(0, int(Y(hy)-y*.21f)));
        scene.at(i, j) = c*((.021f+.3f*wet)*expf(-y*.0016f))+RGB{.003, .007, .013};
    }
    for (auto &l:lamps) {
        F L = clamp(abs(l.x-hx)*.43f, 90.f, 1000.f);
        for (int j = Y(hy+20);j<min(MY, Y(hy+4*L));j++) {
            F y = j*unit-oy-hy, d = y/L;
            F u = l.x+(l.x-hx)*.00018f*y+(hash2(j, 9)-.5f)*(20+65*d);
            F width = (.3f+hash2(j, 743)*.85f)*l.r*(1+.4*d);
            RGB c = l.c*(.34f*expf(-1.28f*d)*sq(hash2(j, 23)));
            for (int i = max(0, X(u-2*width));i<min(MX, X(u+2*width));i++)
                scene.at(i, j)+=c*expf(-sq((i*unit-ox-u)/width));
        }
    }
    env = scene;
    for (auto &l:lamps) {
        int r = max(3, int(l.r*.145f));
        for (int j = max(0, Y(l.y)-2*r);j<min(MY, Y(l.y)+2*r);j++)
            for (int i = max(0, X(l.x)-2*r);i<min(MX, X(l.x)+2*r);i++)
                env.at(i, j)+=l.c*(3.2f*expf(-(sq(i-X(l.x))+sq(j-Y(l.y)))/sq(r)));
    }
    env.blur(7);
    scene.blur(9);
}
const int pad = 300;
Map base(1260, 840);
// 円形のボケを画面周辺で圧縮し、縁では色ごとに半径を少しずらす。
void lens(Map &m, Lamp l) {
    F dx = (l.x-960)/960, dy = (l.y-540)/960;
    F scale = 1+.16f*(dx*dx+dy*dy);
    F R = l.r*.5f;
    F x = (l.x+pad)*.5f, y = (l.y+pad)*.5f;
    for (int j = max(0, int(y-1.16*R));j<min(m.h, int(y+1.16*R));j++)
        for (int i = max(0, int(x-1.16*R));i<min(m.w, int(x+1.16*R));i++) {
        F u = (i-x)/R, v = (j-y)/R;
        F p = u*dx+v*dy;
        F k = sqrtf(u*u+v*v+.34f*p*p)+.105f*abs(p);
        F w = (1-.21f*k+.33f*expf(-sq((k-.90f)*14)));
        RGB c = {smooth(1.096, .891, k), smooth(1.08, .91, k), smooth(1.07, .904, k)};
        m.at(i, j)+=RGB{c.r*l.c.r, c.g*l.c.g, c.b*l.c.b}*(w*scale);
    }
}

void backdrop() {
    for (int j = 0;j<base.h;j++) for (int i = 0;i<base.w;i++)
        base.at(i, j) = scene.sample((i*2-pad+ox)/unit, (j*2-pad+oy)/unit);
    for (auto l:lamps)lens(base, l);
}
// 車のライトは背景と屈折用の環境マップの両方に描く。
Map background(F t) {
    static Map still = env;
    env = still;
    Map m = base;
    for (int s:{-1, 1}) for (int i = 0;i<6;i++) {
        F p = fmodf(i*.228f+(s==-1?.243f:.087f)+s*t*.037f, 1.37f);
        if (p<0)p+=1.37f; if (p>1.04f) continue;
        F d = 1/(1.103f-p);
        F x = hx+s*(d-1)*178, y = 657+(d-1)*38;
        F brightness = smooth(.03, .51, p)*smooth(1.04f, 1.f, p);
        RGB c = s<0?red*2.6:RGB{.67, .89, 1}*2.64;
        for (int k:{-1, 1}) {
            F u = x+k*d*43, r = 48+d*4;
            F atten = (.17f+.83f*smooth(.12, .81, p))*(.81f+.19f*cosf(7.8f*p));
            F a = brightness*atten;
            for (int v = Y(y)-33;v<Y(y)+33;v++)
                for (int z = max(0, X(u)-33);z<min(MX, X(u)+33);z++)
                    env.at(z, v)+=c*(a*1.35f*expf(-(sq(z-X(u))+sq(v-Y(y)))*.012f));
            lens(m, {u, y, r, c*a});
            lens(m, {u+k*d*5, y-5, r*.89f, (s<0?amber*.18:warm*.49)*a});
            for (int j = max(0, int((y+pad)*.5));j<m.h;j++) {
                F v = j*2-pad-y;
                F x1 = u+v*s*.28f, w = (r+.2f*v);
                RGB glow = c*(a*.128f*expf(-v/(56*d))*(.7f+.3f*noise(v*.034f, t*.8f)));
                for (int z = max(0, int((x1+pad)*.5f-w));z<min(m.w, int((x1+pad)*.5f+w));z++)
                    m.at(z, j)+=glow*expf(-sq((z*2-pad-x1)/w));
            }
        }
    }
    Map soft = m;soft.blur(13);
    Map halo = soft;halo.blur(46);
    for (int i = 0;i<m.w*m.h;i++)m.p[i] = m.p[i]*.718f+soft.p[i]*.178f+halo.p[i]*.142f;
    return m;
}

struct Drop {F x, y, r, shape, h, seed;};

struct Run{
    F x, y, r, speed, phase;
    F line(F v) const {
        return x+.023f*v+r*(.61f*sinf(v*.009f+phase)+.27f*sinf(v*.023f-phase)+.09f*sinf(v*.049f+phase));
    }
    F tip(F t) const {
        F z = t*1.43f+phase;
        return y+speed*(t+.45f*sinf(z)+.118f*sinf(z*2+.7f));
    }
};
// x, y, 半径, 平均速度, 位相
vector<Run> streams = {
    {1255, 169, 24, 75, 2},
    {530, -160, 17, 94, 4},
    {86, 460, 21, 156, 1},
    {1664, 438, 12, 18, 3},
    {758, 277, 14, 23, 1},
    {1792, -60, 32, 192, 1},
    {1015, -525, 18, 132, 5},
    {297, 60, 11, 6, 6},
    {1533, -380, 16, 82, 4},
    {1426, 845, 25, 57, 3},
    {928, 762, 12, 11, 3},
    {348, 563, 14, 74, 4},
    {605, -80, 9, 23, 5},
    {44, -890, 14, 178, 6}
};
vector<Drop> drops;

void rain(unsigned seed) {
    gen.seed(seed);
    auto scatter = [](F x, F y, F r) {
        F a = sat(r*.042f);
        drops.push_back({x, y, r, rnd(.84, 1.13)+a*rnd(-.08, .28), rnd(.39, .62), rnd(0, 500)});
    };
    for (int i = 0;i<23800;i++) {
        F x = rnd(-40, 1960), y = rnd(-50, 1130), p = noise(x*.005, y*.005);
        if (rnd()>p*.89+.21) continue;
        F r = .60f/(1-rnd()*.916f);
        scatter(x, y, r);
    }
    for (int i = 0;i<168;i++) {
        F x = rnd(-20, 1940), y = rnd(-35, 1120), r = 6+sq(rnd())*15;
        scatter(x, y, r);
        if (rnd()<.49) for (int k = 0;k<6;k++)scatter(x+r*rnd(-1.5, 1.5), y-r*rnd(1.0, 5.3), r*rnd(.042, .22));
    }
    for (int i = 0;i<17;i++)scatter(rnd(0, 1920), rnd(0, 1080), rnd(18, 32));
    scatter(703, 621, 33);scatter(695, 575, 6);scatter(1464, 324, 25);
}
int W, H;F S;
vector<F> heightmap;
// 球冠を歪め、重なる水滴同士の境界をなだらかにする。
void bead(Drop d) {
    F r = d.r, seed = d.seed, elong = d.shape;
    F u = cosf(seed), v = sinf(seed);
    F e = clamp(r/14, .28f, 1.f);
    F skew = .094f*u;
    for (int j = max(0, int((d.y-r*elong*1.32f)*S));j<min(H, int((d.y+r*elong*1.32f)*S+1));j++) {
        F y = (j/S-d.y)/(r*elong);
        for (int i = max(0, int((d.x-1.65f*r)*S));i<min(W, int((d.x+1.65f*r)*S+1));i++) {
            F x = (i/S-d.x)/r+y*skew;
            x*=1-.121f*y*e;
            F p = x+.14f*e*(noise(1.51f*x+seed, y*1.33f)-.5f)+e*.072f*v*y*y;
            F q = y+.13f*e*(noise(x*1.33f, y*1.51f+seed)-.5f)+e*.08f*u*x*x;
            F a = p*p+q*q;
            if (a>=1) continue;
            F cap = (sqrtf(1-a*.782f)-.466905f)*1.876f*r*d.h*(1+.13f*q);
            F &h = heightmap[i+W*j];
            F k = min(h, cap)*.72f;
            h = max(h, cap)+.25f*k*sq(sat(1-abs(h-cap)/(k+.000001f)));
        }
    }
}
// 流れる粒の通り道では小粒を吸収し、薄い水の筋を残す。
void water(F t) {
    heightmap.assign(W*H, 0);
    for (auto &d:drops) {
        F remain = 1;
        for (auto &s:streams)if (abs(d.x-s.x)<125&&d.y>s.y-930&&abs(d.x-s.line(d.y))<s.r*1.04f+.56f*d.r) {
            F tip = s.tip(t);
            remain = min(remain, smooth(s.r*.76f, -s.r*.61f, tip-d.y));
        }
        if (remain>.05f) {Drop k = d;k.r*=remain;bead(k);}
    }
    for (auto &s:streams) {
        F y = s.tip(t), x = s.line(y), r = s.r;
        F rapid = sat((s.tip(t+.02)-s.tip(t-.02))*.16f/r);
        for (int j = max(0, int(S*(s.y-930)));j<min(H, int(y*S));j++) {
            F a = j/S, dy = y-a, dx = s.line(a);
            F n = noise(a*.018f, s.phase)*.82f+noise(a*.041f, s.phase)*.18f;
            F b = expf(-dy/(r*1.42f));
            F f = sat((a-s.y+930)/100)*expf(-dy/(81+s.speed*1.61f));
            F width = r*(.086f+.49f*n+.44f*b)*(.51f+.49f*f);
            F depth = width*(.27f+b*.18f)*smooth(.34f, .76f, n+.31f*f+b)*f;
            for (int i = max(0, int(S*(dx-width)));i<min(W, int(S*(dx+width)+1));i++) {
                F z = (i/S-dx)/width;
                F &h = heightmap[i+j*W];h = max(h, depth*(1-z*z));
            }
        }
        for (int k = 0;k<92;k++) {
            F a = s.y-928+hash2(k, int(s.x))*2510;
            if (a>y-r*.5f||a<0||a>1080) continue;
            F radius = (.038f+.18f*sq(hash2(k, int(s.x)+82)))*r*smooth(.5f, 2.f, (y-a)/r);
            if (radius<.3f) continue;
            bead({s.line(a)+r*(hash2(k, int(s.x)+23)-.5f)*1.4f, a, radius, 1.32, .27f, F(k)});
        }
        bead({x, y, r, 1.27f+rapid*.47f, .52f, s.phase+.003f*y});
    }
}

F tonemap(F x) {
    x = max(0.f, x);
    return sqrtf((x*(1.93f*x+.318f))/(x*(1.89f*x+1.16f)+.35f)+.00029f);
}
RGB sampleEnv(F x, F y) {return env.sample((x+ox)/unit, (y+oy)/unit);}
vector<unsigned char> pixels;

void render(F t, int frame) {
    Map bg = background(t);
    water(t);
    pixels.resize(3*W*H);
    Map film(W, H), buffer(W, H);
    #pragma omp parallel for schedule(dynamic, 16)
    for (int j = 0;j<H;j++) for (int i = 0;i<W;i++) {
        int id = i+j*W;
        F x = i/S, y = j/S;
        F dx = (x-960)/1080, dy = (y-540)/1080;
        F distort = 1.7f*(noise(x*.025f, y*.015f)-.5f)+5.6f*(noise(x*.007f, y*.005f)-.5f);
        RGB c = bg.sample((x+pad+distort)*.5f, (y+pad+distort)*.5f);
        if (i&&j&&i<W-1&&j<H-1) {
            const F *h = &heightmap[id];
            F gx = (h[1]-h[-1])*.5f*S, gy = (h[W]-h[-W])*.5f*S;
            F slope = sqrtf(gx*gx+gy*gy);
            F cover = sat((h[0]*.63f+.0925f*(h[1]+h[-1]+h[-W]+h[W]))*S*5.3f);
            if (cover>.002f) {
                // 高さの勾配から屈折方向を近似。水の屈折率は 1.333 とした。
                F sinIn = slope/sqrtf(1+slope*slope);
                F sinOut = 1.333f*sinIn;
                F fresnel = .021f+.979f*powf(1-sqrtf(max(0.f, 1-sinOut*sinOut)), 5);
                F bend = (1.333f-sqrtf(max(0.f, 1-sinOut*sinOut))*sqrtf(1+slope*slope))/(1+1.333f*slope*slope);
                F field = 3880*bend;
                F X = x+field*gx, Y = y+field*gy;
                RGB trans = sampleEnv(X, Y);
                RGB reflected = sampleEnv(960-2310*gx, 540-2310*gy);
                F rim = smooth(.79f, 1.23f, slope);
                RGB drop = trans*(1-fresnel)*(1.34f-.54f*rim)+reflected*(.033f+.29f*fresnel);
                if (sinOut>1) {
                    F k = smooth(1, 1.6f, slope);
                    drop = reflected*(.25f+.39f*k)+RGB{.005, .009, .012};
                }
                // A cool streak from the sky and a warm glancing reflection.
                F edge = expf(-sq((slope-.96f)*7.4f));
                drop+=RGB{.34, .69, 1}*((.076f+.21f*max(-gy, 0.f))*edge);
                drop+=peach*(.129f*edge*sat(gx)*sat(.6f-dx));
                drop+=c*(.036f+.091f*rim);
                c = mix(c, drop, cover);
            }
        }
        F vig = 1-.51f*(dx*dx+dy*dy);
        c = c*(vig*(.74f+.12f*noise(x*.009f, y*.008f)+.043f*(noise(x*.072f, y*.064f)-.5f)));
        c = {tonemap(c.r*1.08f), tonemap(c.g), tonemap(c.b*.98f)};
        film.p[id] = c;
    }
    // Focus falls away gradually from a diagonal across the pane.
    for (int pass = 0;pass<2;pass++) {
        int stride = pass==0?1:W;
        #pragma omp parallel for
        for (int j = 0;j<H;j++) for (int i = 0;i<W;i++) {
            int id = i+j*W;
            F x = i/S, y = j/S;
            F q = (x-784+.36f*(y-540))/1100;
            F sigma = S*(.385f+1.36f*q*q+.19f*sq((y-540)/540));
            int limit = pass==0?min(W-1-i, i):min(H-1-j, j);
            int size = min(limit, int(sigma*2.58f+.5f));
            F mul = expf(-.5f/(sigma*sigma)), ratio = mul*mul, weight = 1, denom = 1;
            RGB c = film.p[id];
            for (int k = 1;k<=size;k++) {
                weight*=mul;mul*=ratio;denom+=weight*2;
                c+=(film.p[id-stride*k]+film.p[id+stride*k])*weight;
            }
            buffer.p[id] = c*(1/denom);
        }
        film.p.swap(buffer.p);
    }
    #pragma omp parallel for
    for (int j = 0;j<H;j++) for (int i = 0;i<W;i++) {
        int id = i+j*W;
        RGB c = film.p[id];
        F grain = hash2(i+frame*317, j)-.5f;
        F grainAmp = (.022f+.021f*c.g)*grain;
        auto byte = [&](F a) {return (unsigned char)(sat(a+grainAmp)*255+.5f);};
        pixels[3*id] = byte(c.r);pixels[3*id+1] = byte(c.g);pixels[3*id+2] = byte(c.b);
    }
    fwrite(pixels.data(), 1, pixels.size(), stdout);
}

int main(int argc, char**argv) {
    int width = argc>1?atoi(argv[1]):1920, count = argc>2?atoi(argv[2]):1;
    F time = argc>3?atof(argv[3]):3.5f, rate = argc>4?atof(argv[4]):24;
    W = width; H = width*9/16; S = width/1920.f;
    if (width%16 || W<320 || W>12288 || count<1 || rate<=0)return 1;
    city();backdrop();rain(argc>5?atoi(argv[5]):89542);
    for (int f = 0;f<count;f++) {
        render(time+f/rate, f);
        if (f%24==0)fprintf(stderr, "frame %d/%d\n", f+1, count);
    }
}
