import numpy as np
from PIL import Image, ImageDraw, ImageFont, ImageFilter, ImageChops
W,H=3600,1080
U='/mnt/user-data/uploads/'
tex=Image.open(U+'Aluminium_brosse_sombre_bleu_4096.png').convert('RGB')
x0=(4096-W)//2; y0=(4096-H)//2
base=tex.crop((x0,y0,x0+W,y0+H))
bg=np.ones((H,W,3),np.float32)*(np.array([33,34,38],np.float32)/255.)      # aplat #212226 (#2A2B30 assombri, même teinte)

# ---------- TEXTES (Orbitron Bold, blanc, imprimé sur le métal) ----------
S=4
f24=ImageFont.truetype(U+'Orbitron-Bold.ttf',24*S)
f48=ImageFont.truetype(U+'Orbitron-Bold.ttf',48*S)
# (font, x, y, [(dx,str)...], xscale)
T=[(f24,1104.99,1007.32,[(0,'PEAK RED.')],1),(f24,1554.09,1007.32,[(0,'GAIN')],1),(f24,1971.06,1007.32,[(0,'MIX')],1),
   (f24,2781.23,1007.32,[(0,'MODE')],1),(f24,3225.66,1007.32,[(0,'PHASE')],1)]
TARGET_CX={'PEAK RED.':1178.76,'GAIN':1586.64,'MIX':1994.51,'MODE':2821.5,'PHASE':3274.5}   # potards ; groupes de boutons COMP/LIMIT et LIN/MIN
def ink_rel_cx(font,parts):
    tmp_=Image.new('L',(1400*S,150*S),0); dd_=ImageDraw.Draw(tmp_); ox_=30*S
    for dx_,t_ in parts: dd_.text((ox_+dx_*S,110*S),t_,font=font,fill=255,anchor='ls')
    bb_=tmp_.getbbox(); return ((bb_[0]+bb_[2])/2-ox_)/S
tl=Image.new('L',(W*S,H*S),0); d=ImageDraw.Draw(tl)
T2=[]
for f,x,y,parts,sx in T:
    key=''.join(t for _,t in parts).strip(); x_new=TARGET_CX[key]-ink_rel_cx(f,parts)*sx
    print('centrage %-15s x %8.2f -> %8.2f (%+.2f px)'%(key,x,x_new,x_new-x)); T2.append((f,x_new,y,parts,sx))
for f,x,y,parts,sx in T2:
    if sx==1:
        for dx,s_ in parts: d.text(((x+dx)*S,y*S),s_,font=f,fill=255,anchor='ls')
    else:   # échelle horizontale (transform scale du SVG) en conservant l'origine du texte
        tmp=Image.new('L',(900*S,110*S),0); dd=ImageDraw.Draw(tmp)
        for dx,s_ in parts: dd.text((20*S+dx*S,80*S),s_,font=f,fill=255,anchor='ls')
        tmp=tmp.resize((round(tmp.width*sx),tmp.height),Image.LANCZOS)
        tl.paste(tmp,(round(x*S-20*S*sx),round(y*S-80*S)),tmp)

# ---------- GRADUATIONS (même encre que les textes) ----------
import math
fl=ImageFont.truetype(U+'Orbitron-Regular.ttf',24*S)
GR=[(1178.76,912.5,47.5,False),(1586.64,912.5,47.5,False),(1994.51,912.5,47.5,False)]
angs=[-135+22.5*i for i in range(13)]            # -24 ... +24, un trait sur 2 = majeur
labs={0:'-24',2:'-16',4:'-8',6:'0',8:'+8',10:'+16',12:'+24'}   # (conservé : petits potards sans numéros)
angs27=[-135+27*i for i in range(11)]
labs27={0:'0',2:'20',4:'40',6:'60',8:'80',10:'100'}
def cap(a,b,w,fill):  # trait à bouts ronds, supersamplé
    dd=ImageDraw.Draw(tl)
    dx,dy=b[0]-a[0],b[1]-a[1]; L=math.hypot(dx,dy); nx,ny=-dy/L*w/2,dx/L*w/2
    dd.polygon([((a[0]+nx)*S,(a[1]+ny)*S),((b[0]+nx)*S,(b[1]+ny)*S),((b[0]-nx)*S,(b[1]-ny)*S),((a[0]-nx)*S,(a[1]-ny)*S)],fill=fill)
    for p in (a,b): dd.ellipse(((p[0]-w/2)*S,(p[1]-w/2)*S,(p[0]+w/2)*S,(p[1]+w/2)*S),fill=fill)
_cache={}
def ink(t):
    if t not in _cache:
        m=Image.new('L',(400*S//2,120*S//2),0); dm=ImageDraw.Draw(m)
        ox,oy=m.width//2,m.height//2
        dm.text((ox,oy),t,font=fl,fill=255,anchor='ms')
        p=np.argwhere(np.asarray(m)>100)[::2]
        _cache[t]=np.stack([(p[:,1]-ox)/S,(p[:,0]-oy)/S],1)
    return _cache[t]
def mind(t,A,p1): 
    q=ink(t)+np.array(A); return np.sqrt(((q-np.array(p1))**2).sum(1)).min()
# calibrage : distance réelle (encre -> bout du trait) du -24 / +24, jugée correcte
_R=190; _th=math.radians(-135); _sx,_sy=math.sin(_th),-math.cos(_th)
_r1=_R+0.10*_R+0.144*_R; _p1=(600+_sx*_r1,461+_sy*_r1)
_bb=fl.getbbox('-24',anchor='ls'); _tw=(_bb[2]-_bb[0])/S; _ch=(-fl.getbbox('0',anchor='ls')[1])/S
_c=_r1+7+abs(_sx)*_tw/2+abs(_sy)*_ch/2
D=mind('-24',(600+_sx*_c,461+_sy*_c+_ch/2),_p1); print('distance numéro->trait',D)
GAP=0.15                                   # éloignement des graduations / potard (x R)
for cx,cy,R,num in GR:
    g,Lmaj,Lmin=GAP*R,0.144*R,0.09*R
    wmaj,wmin=(max(2.88,0.0315*R),max(2.16,0.0225*R)) if R>60 else (0.0315*R,0.0225*R)
    angs_=angs27 if num else angs
    labs_=labs27 if num else labs
    for i,a in enumerate(angs_):
        th=math.radians(a); sx,sy=math.sin(th),-math.cos(th)
        r0=R+g; major=(i%2==0)
        r1=r0+(Lmaj if major else Lmin)
        p0=(cx+sx*r0,cy+sy*r0); p1=(cx+sx*r1,cy+sy*r1)
        cap(p0,p1,wmaj if major else wmin,255 if major else 150)
        if num and major:
            t=labs_[i]; ch=(-fl.getbbox('0',anchor='ls')[1])/S
            lo,hi=0,150
            for _ in range(40):
                mid=(lo+hi)/2
                A=(p1[0]+sx*mid,p1[1]+sy*mid+ch/2*0+ch/2)
                if mind(t,A,p1)<D: lo=mid
                else: hi=mid
            A=(p1[0]+sx*hi,p1[1]+sy*hi+ch/2)
            ImageDraw.Draw(tl).text((A[0]*S,A[1]*S),t,font=fl,fill=255,anchor='ms')
tmask=np.asarray(tl.resize((W,H),Image.LANCZOS)).astype(np.float32)/255.
# encre blanche semi-mate : le grain de l'alu transparaît légèrement
lum=bg.mean(2,keepdims=True); grain=(lum-lum.mean())/ (lum.std()+1e-6)
ink=np.clip(0.93+0.025*grain,0,1)*np.array([1,1,1],np.float32)
a=(tmask*0.96)[...,None]
out=bg*(1-a)+ink*a

# ---------- POTARDS ----------
knobs=[(1178.76,912.5,47.5),(1586.64,912.5,47.5),(1994.51,912.5,47.5)]
sprite=Image.open(U+'Knobs.png').convert('RGBA')
import sys; sys.path.insert(0,'/home/claude'); import knob_frames as kf
KNOB_DEFAULT={95:kf.frame(0,95)}
def disc_mask(cx,cy,r,dx=0,dy=0,grow=0):
    S2=4; m=Image.new('L',(W*1,H*1),0)
    # supersample localement
    box=int(r+abs(dx)+abs(dy)+grow+8)
    return None
def circle_L(cx,cy,r):
    m=Image.new('L',(W,H),0); ImageDraw.Draw(m).ellipse((cx-r,cy-r,cx+r,cy+r),fill=255); return m
def shift(m,dx,dy): return ImageChops.offset(m,int(round(dx)),int(round(dy)))
def sweep(m,vx,vy,n=24):
    acc=m
    for i in range(1,n+1): acc=ImageChops.lighter(acc,shift(m,vx*i/n,vy*i/n))
    return acc
def blur(m,s): return np.asarray(m.filter(ImageFilter.GaussianBlur(s))).astype(np.float32)/255.
k=0.7071
occl=np.zeros((H,W),np.float32)
def comb(acc,sh): return 1-(1-acc)*(1-sh)  # accumulation d'ombres
sh_all=np.zeros((H,W),np.float32)
for cx,cy,r in knobs:
    h=0.13*r*2                      # hauteur du potard (px)
    base_m=circle_L(cx,cy,r)
    # 1) occlusion de contact : serrée, sans décalage
    ao1=blur(circle_L(cx,cy,r+1.5),h*0.10)*0.80
    ao2=blur(circle_L(cx,cy,r+3),h*0.35)*0.45
    hs=h*0.8                         # ombre réduite de 20 %
    mf=np.asarray(base_m).astype(np.float32)/255.
    def wsweep(t0,t1,n,wfun):
        acc=np.zeros_like(mf)
        for i in range(n+1):
            t=t0+(t1-t0)*i/n
            sh=np.roll(np.roll(mf,int(round(hs*k*t)),1),int(round(hs*k*t)),0)
            acc=np.maximum(acc,sh*wfun(t))
        return acc
    def blurf(a,sg): return np.asarray(Image.fromarray((np.clip(a,0,1)*255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(sg))).astype(np.float32)/255.
    # moitié proche : coupure nette ; moitié lointaine : fondu progressif + flou croissant
    near=blurf(wsweep(0,0.5,12,lambda t:1.0),hs*0.18)*0.62
    fade=lambda t:(1-((t-0.5)/0.5))**1.5 if t>0.5 else 1.0
    farsh=blurf(wsweep(0,1.0,24,fade),hs*0.45)*0.62
    cast=np.maximum(near,farsh)
    soft=blurf(wsweep(0,1.6,28,lambda t:max(0,1-t/1.6)**1.2),hs*0.8)*0.26
    for s in (ao1,ao2,cast,soft): sh_all=comb(sh_all,s)
out=out*(1-sh_all[...,None]*0.92)
BASE_OUT=out.copy()
img=Image.fromarray((np.clip(out,0,1)*255+.5).astype(np.uint8)).convert('RGBA')
for cx,cy,r in knobs:
    sp=KNOB_DEFAULT[int(2*r)]
    img.alpha_composite(sp,(int(round(cx-r)),int(round(cy-r))))

# ================= ÉCRAN DE PRESET + DIODES (flush, sans ombre portée) =================
arr=np.asarray(img.convert('RGB')).astype(np.float32)/255.
EXP={'holes':[],'btn':[],'led':[]}
Lxy=np.array([-.7071,-.7071])
def capsule(X,Y,a,b,R):
    ax,ay=a;bx,by=b
    px,py=X-ax,Y-ay; vx,vy=bx-ax,by-ay
    vv=vx*vx+vy*vy
    t=np.clip((px*vx+py*vy)/vv,0,1) if vv>0 else np.zeros_like(X)
    qx,qy=px-t*vx,py-t*vy
    dist=np.sqrt(qx**2+qy**2)+1e-6
    return dist-R, qx/dist, qy/dist       # sdf, normale sortante
def sm(x): x=np.clip(x,0,1); return x*x*(3-2*x)
WHITE=np.array([.86,.90,1.0],np.float32)

def hole(x0,y0,x1,y1,a,b,Rout,Rscr=None,screen=False,sdf=None):
    global arr
    X,Y=np.meshgrid(np.arange(x0,x1,dtype=np.float32)+.5,np.arange(y0,y1,dtype=np.float32)+.5)
    reg=arr[y0:y1,x0:x1].copy()
    d,nx,ny=sdf(X,Y) if sdf else capsule(X,Y,a,b,Rout)
    mh=np.clip(0.5-d,0,1)[...,None]
    reg=reg*(1-mh)                                  # trou : noir pur
    # arête du métal : la paroi regarde le centre du trou -> éclairée côté bas/droite
    ndot=-(nx*Lxy[0]+ny*Lxy[1])
    inten=0.10+0.70*np.clip(ndot,0,1)**1.2
    band=np.clip(1.4-d,0,1)*np.clip(d+0.6,0,1)
    reg=reg+(inten*band)[...,None]*WHITE*(1-reg)
    # liseré fin de chanfrein, discret, tout autour
    band2=np.clip(1-np.abs(d-1.8)/0.9,0,1)
    reg=reg+(0.05*band2)[...,None]*WHITE
    return reg,X,Y,mh

# ================= JAUGES DES POTARDS (piste 1c1c1c en creux + arc bleu 1679db émissif) =================
def arc_mask(cx,cy,r,w,a0,a1,pad,SS=4):
    """masque supersamplé d'un arc à bouts ronds. angles en degrés depuis le haut, sens horaire."""
    n=int(2*(r+w)+2*pad); M=Image.new('L',(n*SS,n*SS),0); d=ImageDraw.Draw(M)
    ox,oy=cx-n/2,cy-n/2
    c=n*SS/2; R_=(r+w/2)*SS
    d.arc((c-R_,c-R_,c+R_,c+R_),a0-90,a1-90,fill=255,width=int(round(w*SS)))
    for a in (a0,a1):
        t=math.radians(a); px=c+math.sin(t)*r*SS; py=c-math.cos(t)*r*SS
        d.ellipse((px-w/2*SS,py-w/2*SS,px+w/2*SS,py+w/2*SS),fill=255)
    return np.asarray(M.resize((n,n),Image.BOX)).astype(np.float32)/255.,int(round(ox)),int(round(oy)),n
def place_arc(R_,cx,cy,r,w,a0,a1,pad=24):
    m,ox,oy,n=arc_mask(cx-int(cx)+int(cx),cy,r,w,a0,a1,pad)
    return m,ox,oy,n
BLUE=np.array([0xFF,0xCC,0x61],np.float32)/255.      # couleur de jauge ET de halo : #FFCC61 (une seule couleur)
VALUE=0.5                                  # 50 % : 0 dB (haut). -135° -> +135°
def gauge(cx,cy,R,value=VALUE):
    global arr
    r=0.804*R; w=12 if R>150 else (6 if R>60 else 3)
    a1=-135+270*value
    pad=int(w*2.5)+12
    # centre sur la grille entière pour garder la précision sous-pixel
    ix,iy=int(math.floor(cx)),int(math.floor(cy)); fx,fy=cx-ix,cy-iy
    n=int(2*(r+w)+2*pad); n+=n%2
    def mk(a0,a1_,ww,SS=4):
        M=Image.new('L',(n*SS,n*SS),0); d=ImageDraw.Draw(M)
        c=n*SS/2; ccx,ccy=c+fx*SS,c+fy*SS; R_=(r+ww/2)*SS
        d.arc((ccx-R_,ccy-R_,ccx+R_,ccy+R_),a0-90,a1_-90,fill=255,width=int(round(ww*SS)))
        for a in (a0,a1_):
            t=math.radians(a); px=ccx+math.sin(t)*r*SS; py=ccy-math.cos(t)*r*SS
            d.ellipse((px-ww/2*SS,py-ww/2*SS,px+ww/2*SS,py+ww/2*SS),fill=255)
        return np.asarray(M.resize((n,n),Image.BOX)).astype(np.float32)/255.
    track=mk(-135,135,w); val=mk(-135,a1,w); core=mk(-135,a1,w*0.35)
    ox,oy=ix-n//2,iy-n//2
    reg=arr[oy:oy+n,ox:ox+n].copy()
    # piste en creux : fond gris 1c1c1c, paroi haut/gauche sombre, paroi bas/droite éclairée
    dd=1.2; dy=int(round(dd)); 
    sh=lambda M,a,b: np.roll(np.roll(M,a,0),b,1)
    dark=track*(1-sh(track,dy,dy)); lit=track*(1-sh(track,-dy,-dy))
    g1c=np.array([0x1c,0x1c,0x1c],np.float32)/255.
    gs=1.0 if w>3 else 0.5
    col=g1c*(1-0.55*gs*dark[...,None])+(0.10*gs*lit)[...,None]*np.array([.8,.86,1.],np.float32)
    reg=reg*(1-track[...,None])+col*track[...,None]
    # halo bleu très léger autour de l'arc (sur le noir du potard)
    sg=3.2 if R>150 else (1.8 if R>60 else 1.0)
    glow=np.asarray(Image.fromarray((val*255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(sg))).astype(np.float32)/255.
    reg=reg+(0.22*glow)[...,None]*BLUE*(1-reg)
    # arc émissif : bleu 1679db, cœur légèrement plus clair, bord haut/gauche à peine plus sombre
    em=BLUE*(1.0)                                   # arc d'une seule couleur
    reg=reg*(1-val[...,None])+em*val[...,None]
    arr[oy:oy+n,ox:ox+n]=np.clip(reg,0,1)
for cx,cy,R,_n in GR: gauge(cx,cy,R)
# ================= BOUTONS (plastique sombre 18181e, bevel rond 6px, découpe 3px) =================
def rrect(cx,cy,hw,hh,r):
    def f(X,Y):
        qx=np.abs(X-cx)-(hw-r); qy=np.abs(Y-cy)-(hh-r)
        d=np.sqrt(np.maximum(qx,0)**2+np.maximum(qy,0)**2)+np.minimum(np.maximum(qx,qy),0)-r
        gy,gx=np.gradient(d); n=np.sqrt(gx**2+gy**2)+1e-6
        return d,gx/n,gy/n
    return f
BTN=[(2679.5,890),(2830.5,890),(3132.5,890),(3283.5,890)]      # 4 boutons de l'extension
BASE=np.array([0x18,0x18,0x1e],np.float32)/255.
Lv=np.array([-.5,-.5,np.sqrt(.5)],np.float32); Lv/=np.linalg.norm(Lv)
Hv=Lv+np.array([0,0,1.],np.float32); Hv/=np.linalg.norm(Hv)
for bx,by in BTN:
    cx,cy=bx+66.5,by+30
    x0,y0=int(bx-14),int(by-14); x1,y1=int(bx+148),int(by+74)
    f_h=rrect(cx,cy,72.5,36,13.06)
    reg,X,Y,mh=hole(x0,y0,x1,y1,None,None,None,sdf=f_h)
    d_o,nx,ny=rrect(cx,cy,69.5,33,10.06)(X,Y)
    e=np.clip(-d_o,0,6)/6.0                       # 0 bord extérieur -> 1 limite de la face
    sinp=1-e; cosp=np.sqrt(np.clip(1-sinp**2,0,1))
    N=np.stack([nx*sinp,ny*sinp,cosp],-1)        # bevel rond : profil en quart de cercle
    lam=np.clip((N*Lv).sum(-1),0,1)
    spec=np.clip((N*Hv).sum(-1),0,1)**38
    shade=0.33+0.92*lam
    col=BASE*shade[...,None]+(0.50*spec)[...,None]*np.array([.9,.93,1.0],np.float32)
    # face plane : léger voile satiné haut-gauche
    u=(X-(bx-3))/139.0; v=(Y-(by-3))/66.0
    face=(e>=0.999)
    sheen=0.030*np.clip(1-0.8*u-0.5*v+0.3,0,1)**2
    col=col+(sheen*face)[...,None]*np.array([.9,.93,1.0],np.float32)
    mo=np.clip(0.5-d_o,0,1)[...,None]
    EXP['holes'].append((x0,y0,x1,y1,reg.copy())); EXP['btn'].append((bx,by,x0,y0,x1,y1,col.copy(),mo.copy()))
    reg=reg*(1-mo)+col*mo
    arr[y0:y1,x0:x1]=reg
# ---- textes des boutons : gris BABCBE (inactif) / blanc (actif, léger glow)
f20=ImageFont.truetype(U+'Orbitron-Bold.ttf',20*S)
ACT=[('COMP',2712.31,927.1,1),('LIN',3180.75,927.1,1)]          # allumés (blanc)
INA=[('LIMIT',2868.06,927.1,1),('MIN',3330.26,927.1,1)]      # éteints (gris)
def ink_center_x(t,x):
    bb=f20.getbbox(t,anchor='ls'); return x+(bb[0]+bb[2])/2/S
CTR={'COMP':(2746.0,920.0),'LIMIT':(2897.0,920.0),'LIN':(3199.0,920.0),'MIN':(3350.0,920.0)}
def ink_center_xy(t,x,y):
    bb=f20.getbbox(t,anchor='ls'); return x+(bb[0]+bb[2])/2/S, y+(bb[1]+bb[3])/2/S
def fix(items):
    out=[]
    for t,x,y,sx in items:
        cx_,cy_=ink_center_xy(t,x,y); tx,ty=CTR[t]; out.append((t,x+(tx-cx_),y+(ty-cy_),sx))
    return out
def textmask(items):
    items=fix(items)
    M=Image.new('L',(W*S,H*S),0)
    for t,x,y,sx in items:
        tmp=Image.new('L',(500*S,50*S),0); ImageDraw.Draw(tmp).text((20*S,35*S),t,font=f20,fill=255,anchor='ls')
        if sx!=1: tmp=tmp.resize((round(tmp.width*sx),tmp.height),Image.LANCZOS)
        M.paste(tmp,(round(x*S-20*S*sx),round(y*S-35*S)),tmp)
    return M.resize((W,H),Image.LANCZOS)
mg=np.asarray(textmask(INA)).astype(np.float32)/255.
mw_img=textmask(ACT); mw=np.asarray(mw_img).astype(np.float32)/255.
GRAY=np.array([0x9B,0x9D,0xA0],np.float32)/255.
a=(mg*0.97)[...,None]; arr=arr*(1-a)+GRAY*a
g1=np.asarray(mw_img.filter(ImageFilter.GaussianBlur(2.2))).astype(np.float32)/255.
g2=np.asarray(mw_img.filter(ImageFilter.GaussianBlur(7))).astype(np.float32)/255.
glow=np.clip(0.22*g1+0.10*g2,0,1)[...,None]
arr=arr+glow*(1-arr)*np.array([.95,.97,1.0],np.float32)     # très léger halo
a=mw[...,None]; arr=arr*(1-a)+np.array([1,1,1],np.float32)*a


# ================= ÉCRANS (fond noir) : découpe 3 px, bevel interne plat, reflets du verre =================
def to_img(a): return Image.fromarray((np.clip(a,0,1)*255+.5).astype(np.uint8)).convert('RGBA')
TINT_G=np.array([.85,.92,1.],np.float32); BEV=np.array([0x18,0x18,0x1e],np.float32)/255.
ACCENT=np.array([0xFF,0xCC,0x61],np.float32)/255.
f18=ImageFont.truetype(U+'Orbitron-Bold.ttf',18*S)
rng=np.random.default_rng(11)
def screen_module(cxs,cys,hw_i,hh_i,r_i,bw,texts=(),glass_in_display=True,r_o=19.18,r_h=22.18):
    global arr
    hw_o,hh_o=hw_i+bw,hh_i+bw; hw_h,hh_h=hw_o+3,hh_o+3
    x0_,y0_,x1_,y1_=int(cxs-hw_h-8),int(cys-hh_h-8),int(cxs+hw_h+9),int(cys+hh_h+9)
    reg,X,Y,mh=hole(x0_,y0_,x1_,y1_,None,None,None,sdf=rrect(cxs,cys,hw_h,hh_h,r_h))
    EXP['holes'].append((x0_,y0_,x1_,y1_,reg.copy()))
    d_out,_,_=rrect(cxs,cys,hw_o,hh_o,r_o)(X,Y)
    d_in,gx,gy=rrect(cxs,cys,hw_i,hh_i,r_i)(X,Y)
    m_ext=np.clip(0.5-d_out,0,1); m_bev=m_ext*np.clip(d_in+0.5,0,1); m_dsp=m_ext*np.clip(0.5-d_in,0,1)
    disp=np.zeros_like(reg)                                           # affichage : noir pur
    tcol_=np.zeros_like(reg); ta_=np.zeros(reg.shape[:2],np.float32)
    for txt,font,tcx,ty,col in texts:                                  # textes d'exemple (centrés sur l'encre)
        tmp=Image.new('L',((x1_-x0_)*S,(y1_-y0_)*S),0); dd=ImageDraw.Draw(tmp)
        rel=ink_rel_cx(font,[(0,txt)]); dd.text(((tcx-rel-x0_)*S,(ty-y0_)*S),txt,font=font,fill=255,anchor='ls')
        m=(np.asarray(tmp.resize((x1_-x0_,y1_-y0_),Image.BOX)).astype(np.float32)/255.)[...,None]
        disp=disp*(1-m)+np.asarray(col,np.float32)*m
        A2=m[...,0]+ta_*(1-m[...,0]); tcol_=(np.asarray(col,np.float32)*m+tcol_*(ta_*(1-m[...,0]))[...,None])/np.maximum(A2,1e-6)[...,None]; ta_=A2
    s45=np.sqrt(.5)                                                    # bevel plat 45° tourné vers l'intérieur
    N=np.stack([-gx*s45,-gy*s45,np.full_like(gx,s45)],-1)
    lam=np.clip((N*Lv).sum(-1),0,1); spec=np.clip((N*Hv).sum(-1),0,1)**14
    bevc=BEV*(0.30+0.95*lam)[...,None]+(0.13*lam**3)[...,None]*np.array([.8,.86,1.],np.float32)+(0.25*spec)[...,None]*np.array([.85,.9,1.],np.float32)
    out_reg=reg*(1-m_ext[...,None])+bevc*m_bev[...,None]+disp*m_dsp[...,None]
    # ---- reflet du verre : géométrie d'origine (comme CompMix), ancrée au coin haut-gauche de l'écran ; échelle réduite pour les petits écrans
    ox,oy=cxs-hw_o,cys-hh_o; sc=min(1.0,(2*hh_o)/540.0)
    tl_=0.060*np.exp(-(((X-(ox+150*sc))/(260*sc))**2+((Y-(oy+60*sc))/(150*sc))**2))
    dg=0.048*sm(((X-(ox+10*sc))*0.55+(Y-(oy+10*sc))*0.83-60*sc)/(-300*sc)+1.0)*np.clip(1-(Y-(oy+10))/max(2*hh_o-20,1),0,1)**0.6
    vt=0.030*np.exp(-np.clip(Y-oy,0,None)/70.0)
    rn=rrect(cxs,cys,hw_o,hh_o,r_o)(X,Y); rl=np.clip(rn[1]*Lxy[0]+rn[2]*Lxy[1],0,1)**2
    rim=np.exp(-np.clip(-rn[0],0,None)/1.6)*(0.04+0.22*rl)
    gl_full=(tl_+dg+vt)[...,None]*TINT_G+rim[...,None]*WHITE
    gl=gl_full*(m_ext if glass_in_display else m_bev)[...,None]       # grand écran : reflet UNIQUEMENT sur le bevel ; petit écran : reflet complet
    EXP.setdefault('screens',[]).append(dict(box=(x0_,y0_,x1_,y1_),bevc=bevc.copy(),m_bev=m_bev.copy(),m_dsp=m_dsp.copy(),tcol=tcol_.copy(),ta=ta_.copy(),gl=gl.copy(),glass_in_display=glass_in_display))
    out_reg=out_reg+gl*(1-out_reg*0.4)
    # ---- tramage (±1 niveau) uniquement là où il y a du reflet : supprime les paliers, laisse le noir pur ailleurs
    nz=(rng.random(out_reg.shape[:2],dtype=np.float32)+rng.random(out_reg.shape[:2],dtype=np.float32)-1.0)/255.
    out_reg=out_reg+(nz*np.clip(gl.max(-1)*60.0,0,1))[...,None]
    arr[y0_:y1_,x0_:x1_]=np.clip(out_reg,0,1)
# grand écran : affichage 3199 x 667 (200,5 ; 105), coins intérieurs vifs, bevel 20 px ; reflet uniquement dans le bevel
screen_module(1800.0,438.5,1599.5,333.5,0.0,20.0,glass_in_display=False)
# petit écran : affichage 270 x 122 (190,5 ; 875), coins intérieurs VIFS, bevel 10 px, rayon extérieur 9,95 (découpe 12,95), textes d'exemple
screen_module(325.5,936.0,135.0,61.0,0.0,10.0,r_o=9.95,r_h=12.95,texts=[('HIGH MID',f24,325.5,912.18,ACCENT),('900 Hz - 5.2 kHz',f18,325.5,941.49,np.array([.98,.98,1.0])),('-0.0 dB',f20,325.5,975.46,ACCENT)])
img=to_img(arr)
import os; os.makedirs('/mnt/user-data/outputs/CompMix_Graph_Work',exist_ok=True)
img.convert('RGB').save('/tmp/_gr_ref.png')
print('rendu ok')

# ===================================================================================
#                              EXPORT  JUCE  (calques + sprites)
# ===================================================================================
import os, json, shutil
ROOT='/mnt/user-data/outputs/CompMix_Graph_Repo_Contribution/design/graph'
if os.path.exists(ROOT): shutil.rmtree(ROOT)
for d in ['assets','reference','docs','juce','tools','fonts','source_mockups']: os.makedirs(f'{ROOT}/{d}')
A=f'{ROOT}/assets'
def to8(a): return (np.clip(a,0,1)*255+.5).astype(np.uint8)
def save_rgba(path,c,a):
    Image.fromarray(np.dstack([to8(c),to8(np.clip(a,0,1))]),'RGBA').save(path,optimize=True)
def over(tc,ta,bc,ba):
    A_=ta+ba*(1-ta)
    C_=(tc*ta[...,None]+bc*(ba*(1-ta))[...,None])/np.maximum(A_,1e-6)[...,None]
    return C_,A_
LAYOUT={'canvas':{'width':3600,'height':1080},'order':[]}
def reg_layer(name,x,y,w,h,note=''):
    LAYOUT['order'].append({'file':name,'x':int(x),'y':int(y),'w':int(w),'h':int(h),'note':note})


# ---------------- 1. PANEL (statique : fond, textes, graduations, ombres, découpes des boutons et des écrans) ----------------
P=np.asarray(Image.fromarray(to8(BASE_OUT)).convert('RGB')).astype(np.float32)/255.
for hx0,hy0,hx1,hy1,rg in EXP['holes']: P[hy0:hy1,hx0:hx1]=rg
Image.fromarray(to8(P)).save(f'{A}/Panel.png',optimize=True)
reg_layer('Panel.png',0,0,3600,1080,'fond complet #212226, impressions, graduations, ombres des potards, découpes des boutons et des écrans')

# ---------------- 2. POTARDS (images pré-calculées, 129 images) ----------------
KN=[('PEAK_RED',1178.76,912.5,47.5),('GAIN',1586.64,912.5,47.5),('MIX',1994.51,912.5,47.5)]
NFR,KCOLS,KROWS=129,11,12
KANG=[-135+270*i/(NFR-1) for i in range(NFR)]
sheet_=Image.new('RGBA',(KCOLS*95,KROWS*95),(0,0,0,0))
for i,ang in enumerate(KANG):
    r_,c_=divmod(i,KCOLS); sheet_.paste(kf.frame(ang,95),(c_*95,r_*95))
sheet_.save(f'{A}/Knob_95_Frames.png',optimize=True)
# ---------------- 3. JAUGES : piste + 101 images de valeur ----------------
def gauge_assets(cx,cy,R):
    r=0.804*R; w=12 if R>150 else (6 if R>60 else 3); pad=int(w*2.5)+12
    ix,iy=int(math.floor(cx)),int(math.floor(cy)); fx,fy=cx-ix,cy-iy
    n=int(2*(r+w)+2*pad); n+=n%2
    def mk(a0,a1_,ww,SS=4):
        M=Image.new('L',(n*SS,n*SS),0); d=ImageDraw.Draw(M)
        c=n*SS/2; ccx,ccy=c+fx*SS,c+fy*SS; R_=(r+ww/2)*SS
        d.arc((ccx-R_,ccy-R_,ccx+R_,ccy+R_),a0-90,a1_-90,fill=255,width=int(round(ww*SS)))
        for a in (a0,a1_):
            t=math.radians(a); px=ccx+math.sin(t)*r*SS; py=ccy-math.cos(t)*r*SS
            d.ellipse((px-ww/2*SS,py-ww/2*SS,px+ww/2*SS,py+ww/2*SS),fill=255)
        return np.asarray(M.resize((n,n),Image.BOX)).astype(np.float32)/255.
    track=mk(-135,135,w)
    dy_=1
    sh=lambda M,a,b: np.roll(np.roll(M,a,0),b,1)
    dark=track*(1-sh(track,dy_,dy_)); lit=track*(1-sh(track,-dy_,-dy_))
    g1c=np.array([0x1c,0x1c,0x1c],np.float32)/255.
    gs=1.0 if w>3 else 0.5
    colT=g1c*(1-0.55*gs*dark[...,None])+(0.10*gs*lit)[...,None]*np.array([.8,.86,1.],np.float32)
    sg=3.2 if R>150 else (1.8 if R>60 else 1.0)
    frames=[]
    for i in range(101):
        v=i/100.0; a1=-135+270*v
        val=mk(-135,a1,w); core=mk(-135,a1,w*0.35)
        glow=np.asarray(Image.fromarray((val*255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(sg))).astype(np.float32)/255.
        ag=0.22*glow
        em=np.broadcast_to(BLUE*1.0,val.shape+(3,))
        Cc,Aa=over(em,val,np.broadcast_to(BLUE,em.shape),ag)
        frames.append((Cc,Aa))
    return dict(n=n,ox=ix-n//2,oy=iy-n//2,track=(colT,track),frames=frames)
GAUGES={}
for key,(cx,cy,R) in {'K1':(1178.76,912.5,47.5),'K2':(1586.64,912.5,47.5),'K3':(1994.51,912.5,47.5)}.items():
    g_=gauge_assets(cx,cy,R); GAUGES[key]=g_
    n=g_['n']; save_rgba(f"{A}/Gauge_{key}_Track.png",*g_['track'])
    cols,rows=11,10
    sheet=np.zeros((rows*n,cols*n,4),np.uint8)
    for i,(Cc,Aa) in enumerate(g_['frames']):
        r_,c_=divmod(i,cols); sheet[r_*n:(r_+1)*n,c_*n:(c_+1)*n]=np.dstack([to8(Cc),to8(Aa)])
    Image.fromarray(sheet,'RGBA').save(f"{A}/Gauge_{key}_Values.png",optimize=True)
    print('gauge',key,n)

# ---------------- 6. BOUTONS : états Off / On ----------------
LABELS=['COMP','LIMIT','LIN','MIN']
ITEMS={t:(t,x,y,sx) for t,x,y,sx in ACT+INA}
DEFAULT_ON={t for t,_,_,_ in ACT}
GRAYc=GRAY; TINT=np.array([.95,.97,1.0],np.float32)

# ---------------- états PRESSÉ des boutons (proposition E : enfoncé + texte mi-allumé) ----------------
def pressed_E_plastic(bx,by,x0_,y0_,x1_,y1_):
    yy_,xx_=np.mgrid[y0_:y1_,x0_:x1_].astype(np.float32); X_=xx_+.5; Y_=yy_+.5
    cx_,cy_=bx+66.5,by+30
    d_o,nx_,ny_=rrect(cx_,cy_,69.5,33,10.06)(X_,Y_)
    e_=np.clip(-d_o,0,6)/6.0; sinp_=(1-e_)*0.55; cosp_=np.sqrt(np.clip(1-sinp_**2,0,1))   # bevel aplati
    N_=np.stack([nx_*sinp_,ny_*sinp_,cosp_],-1)
    lam_=np.clip((N_*Lv).sum(-1),0,1); spec_=np.clip((N_*Hv).sum(-1),0,1)**38
    col_=BASE*(0.33+0.92*lam_*0.80)[...,None]+(0.50*spec_*0.25)[...,None]*np.array([.9,.93,1.],np.float32)
    u_=(X_-(bx-3))/139.; v_=(Y_-(by-3))/66.
    col_=col_+(0.030*np.clip(1-0.8*u_-0.5*v_+0.3,0,1)**2*(e_>=0.999))[...,None]*np.array([.9,.93,1.],np.float32)
    col_=col_*0.93
    dist_=np.clip(-d_o,0,None); lit_=np.clip(nx_*Lxy[0]+ny_*Lxy[1],0,1)
    col_=col_*(1-(np.exp(-dist_/7.0)*(0.15+0.85*lit_)*0.50)[...,None])                      # ombre de la paroi de la découpe (haut/gauche)
    return col_,np.clip(0.5-d_o,0,1)
BUTTONS=[]
for (bx,by,bx0_,by0_,bx1_,by1_,col,mo),lab in zip(EXP['btn'],LABELS):
    tm_img=textmask([ITEMS[lab]]); tmf=np.asarray(tm_img).astype(np.float32)/255.
    tmc=tmf[by0_:by1_,bx0_:bx1_]
    crop=tm_img.crop((bx0_,by0_,bx1_,by1_))
    g1=np.asarray(crop.filter(ImageFilter.GaussianBlur(2.2))).astype(np.float32)/255.
    g2=np.asarray(crop.filter(ImageFilter.GaussianBlur(7))).astype(np.float32)/255.
    glow_a=np.clip(0.22*g1+0.10*g2,0,1)
    base_c,base_a=col,mo[...,0]
    # Off : texte gris
    c,a=over(np.broadcast_to(GRAYc,col.shape),tmc*0.97,base_c,base_a)
    nm=lab.replace(' ','_').replace('-','_').replace('+','plus')
    save_rgba(f'{A}/Btn_{nm}_Off.png',c,a)
    # On : halo léger + texte blanc
    c,a=over(np.broadcast_to(TINT,col.shape),glow_a,base_c,base_a)
    c,a=over(np.ones_like(col),tmc,c,a)
    save_rgba(f'{A}/Btn_{nm}_On.png',c,a)
    # états pressé : plastique enfoncé, texte descendu de 1 px, mi-chemin gris -> blanc, début de halo
    pc,pmk=pressed_E_plastic(bx,by,bx0_,by0_,bx1_,by1_)
    tm1=np.roll(tmc,1,axis=0); tm1[0,:]=0
    im1=Image.fromarray((np.clip(tm1,0,1)*255+.5).astype(np.uint8))
    h1=np.clip(0.22*np.asarray(im1.filter(ImageFilter.GaussianBlur(2.2))).astype(np.float32)/255.+0.10*np.asarray(im1.filter(ImageFilter.GaussianBlur(7))).astype(np.float32)/255.,0,1)
    midc=GRAYc*0.45+np.ones(3,np.float32)*0.55
    for kind_,gf_ in (('PressOff',0.45),('PressOn',0.30)):
        c,a=over(np.broadcast_to(TINT,col.shape),h1*gf_,pc,pmk)
        c,a=over(np.broadcast_to(midc,col.shape),tm1*0.97,c,a)
        save_rgba(f'{A}/Btn_{nm}_{kind_}.png',c,a)
    BUTTONS.append(dict(label=lab,name=nm,x=int(bx0_),y=int(by0_),w=int(bx1_-bx0_),h=int(by1_-by0_),
                        face=dict(x=float(bx),y=float(by),w=133,h=60),default='On' if lab in DEFAULT_ON else 'Off',
                        off=f'Btn_{nm}_Off.png',on=f'Btn_{nm}_On.png',pressOff=f'Btn_{nm}_PressOff.png',pressOn=f'Btn_{nm}_PressOn.png'))


# ---------------- 7. ÉCRANS : base (bevel + affichage noir), contenu (exemple), verre ----------------
SCR=[]
rngd=np.random.default_rng(5)
for nm_,sd in zip(('Big','Small'),EXP['screens']):
    sx0,sy0,sx1,sy1=sd['box']; w_,h_=sx1-sx0,sy1-sy0
    zero=np.zeros((h_,w_,3),np.float32)
    Ab=sd['m_dsp']+sd['m_bev']                                           # = masque de l'écran ; le fond de la découpe est noir (Panel)
    Cb=(sd['bevc']*sd['m_bev'][...,None])/np.maximum(Ab,1e-6)[...,None]  # bevel ; l'affichage noir = transparence sur le fond noir
    save_rgba(f'{A}/Screen_{nm_}_Base.png',Cb,Ab)
    gl_=sd['gl']; ga=gl_.max(-1); gC=gl_/np.maximum(ga,1e-6)[...,None]
    nz=(rngd.random(ga.shape,dtype=np.float32)+rngd.random(ga.shape,dtype=np.float32)-1.0)/255.
    gad=np.clip(ga+nz*np.clip(ga*60.0,0,1),0,1)                         # alpha tramé (évite les paliers dans le reflet)
    save_rgba(f'{A}/Screen_{nm_}_Glass.png',gC,gad)
    entry=dict(name=nm_,x=int(sx0),y=int(sy0),w=int(w_),h=int(h_),base=f'Screen_{nm_}_Base.png',glass=f'Screen_{nm_}_Glass.png',glass_in_display=bool(sd['glass_in_display']))
    if nm_=='Small':
        save_rgba(f'{A}/Screen_Small_Example_Content.png',sd['tcol'],sd['ta']); entry['example_content']='Screen_Small_Example_Content.png'
    SCR.append(entry)
SCR[0]['display']=dict(x=200.5,y=105.0,w=3199.0,h=667.0,note='affichage du graphique : noir pur ; le reflet du verre n est PAS appliqué à l intérieur')
SCR[1]['display']=dict(x=190.5,y=875.0,w=270.0,h=122.0,note='affichage des infos ; le reflet du verre est appliqué (bevel + affichage)')

# ---------------- 8. LAYOUT.JSON ----------------
knobs_json=[]
for nm_,cx,cy,R in KN:
    gk={'PEAK_RED':'K1','GAIN':'K2','MIX':'K3'}[nm_]; g_=GAUGES[gk]
    knobs_json.append(dict(name=nm_,cx=cx,cy=cy,radius=R,sprite='Knob_95_Frames.png',sprite_x=int(round(cx-R)),sprite_y=int(round(cy-R)),sprite_size=95,
        frames=dict(count=NFR,columns=KCOLS,rows=KROWS,frame_size=95,default_frame=64,angle_min=-135,angle_max=135,
                    note='image = round(valeur_normalisée*(count-1)) ; rien ne tourne en direct ; le reflet reste fixe (haut-gauche)'),
        gauge=dict(track=f'Gauge_{gk}_Track.png',values=f'Gauge_{gk}_Values.png',frame_size=g_['n'],x=int(math.floor(cx))-g_['n']//2,y=int(math.floor(cy))-g_['n']//2,
                   frames=101,columns=11,rows=10,default_frame=50,value_range=[0,1])))
LAYOUT.update(dict(knobs=knobs_json,buttons=BUTTONS,screens=SCR,
  stacking_order=['Panel','Screen_*_Base','(contenu dynamique de l écran : graphique / textes)','Screen_*_Glass','Knob frames','Gauge track','Gauge value frame','Btn_* (Off/On/PressOff/PressOn)'],
  light='haut-gauche, 45°',background='#212226',
  colors=dict(housing='#212226',gauge='#ffcc61',gauge_track='#1c1c1c',btn_plastic='#18181e',btn_text_off='#9b9da0',btn_text_on='#ffffff',screen_accent='#ffcc61',screen_text='#fafaff'),
  fonts=dict(labels='Orbitron-Bold 24 px',buttons='Orbitron-Bold 20 px',small_screen='Orbitron-Bold 24 / 18 / 20 px')))
json.dump(LAYOUT,open(f'{ROOT}/assets/layout.json','w'),indent=1,ensure_ascii=False)
print('export ok',len(os.listdir(A)),'fichiers')
