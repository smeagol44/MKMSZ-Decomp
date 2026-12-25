#!/usr/bin/env python3
"""MKMSZR rope-climb / ledge-hang frame generator for MKT-imported fighters (standalone).

Flattened, behaviour-identical copy of the scratch pipeline (scene.py -> arm.py -> compose.py ->
v4.py -> realmock4.py -> rope5.py -> frank*.py -> cut7.py -> v13..v17.py -> rl_frames.py ->
castpick.py -> v24cast.py) as it stood at mockup v24 (2026-12-09). Only the functions and
settings the final pipeline actually reaches are kept; each block says which file it came from.
See ROPE-LEDGE-HANDBOOK.md for what every step does and why.

Needs: the MKMSZ-Randomizer repo (for mkmszr.fighter_import), Pillow, numpy, the MKT N64 ROM
(Rev 2, SHA-256 30efdbe2...eaf7bb). The rope mock background needs the screenshot
screens/rope_shaft_stock.png (only for --mock).

Usage:
  python3 rope_ledge_frames.py --mock [NAMES]        # v24-style GIF + strips on the rope screenshot
  python3 rope_ledge_frames.py --export OUTDIR [NAMES]  # per-fighter PNG frames + anchors.json
NAMES: comma-separated from CAST (default: all 30).
"""
import os, sys, math, json, statistics, argparse
REPO = os.environ.get("MKMSZR_REPO", "/home/claude/MKMSZ-Randomizer")
MKT_ROM = os.environ.get("MKT_ROM", "/mnt/project-files/Mortal Kombat Trilogy (USA) (Rev 2).z64")
OUT = os.environ.get("ROPE_OUT", "/mnt/project-files/rope-ledge/")
sys.path.insert(0, os.path.join(REPO, "src"))
import numpy as np
from PIL import Image, ImageDraw
from mkmszr.fighter_import import fighter_icons as fi, body_build
mkt = open(MKT_ROM, "rb").read()

# ---------------------------------------------------------------------------------------------
# Settings (values as the final pipeline holds them; comments in the handbook)
# ---------------------------------------------------------------------------------------------
ARMS = {'RAYDEN': (24, [(10, 9, 8), (5, 4, 3)]), 'REPTILE': (19, [(6, 8, 4), (2, 1, 9)]), 'KANO': (0, [(8, 7, 6), (3, 2, 1)])}
BAYER = [[0, 8, 2, 10], [12, 4, 14, 6], [3, 11, 1, 9], [15, 7, 13, 5]]
CAST = [('KANO', 0), ('SONYA', 1), ('JAX', 2), ('NIGHTWOLF', 3), ('SUBZERO', 4), ('STRYKER', 5), ('SINDEL', 6), ('SEKTOR', 7), ('CYRAX', 8), ('KUNGLAO', 9), ('KABAL', 10), ('SHEEVA', 11), ('SHANGTSUNG', 12), ('LIUKANG', 13), ('SMOKE', 14), ('KITANA', 15), ('JADE', 16), ('MILEENA', 17), ('SCORPION', 18), ('REPTILE', 19), ('ERMAC', 20), ('CLASSICSZ', 21), ('HUMANSMOKE', 22), ('NOOBSAIBOT', 23), ('RAYDEN', 24), ('JOHNNYCAGE', 25), ('RAIN', 26), ('KHAMELEON', 27), ('NINJA28', 28), ('NINJA29', 29)]
GAPADJ = {'KANO': {3: -5}, 'RAYDEN': {5: -4}, 'REPTILE': {2: -4}}
HEADIMG = None
HEADREL = 15.0
HEADROWS = 0.21
HEADSRC = {'RAYDEN': (15, 1, 0)}
LEAN16 = {'KANO': 25, 'RAYDEN': 38.05}
LEANCAP = 30
LEDGE_ANCHOR_FROM_HAND = (-6, 5)
LEDGE_KW = {'slot': 15, 'rot': 70, 'mirror': False, 'shoulder_mode': 'mid'}
LEGCUT = 0.62
LEGFILL = True
LEGLOG = []
LEGMAX = 12
LEGX_ONLY = {}
ROPEX = 494
SEAM = 4
SHIRT_WHITE = {(213, 197, 164), (246, 246, 246), (246, 230, 197)}
SPRITESET = {7: 7, 8: 7, 14: 7, 15: 15, 16: 15, 17: 15, 27: 15, 18: 19, 19: 19, 20: 19, 21: 19, 22: 19, 23: 19, 26: 19, 28: 19, 29: 19}
STOCK_ROPE_FEET_EXTRA = 12
SWAPLOG = []
USERPICKS = {0: [(8, 7, 6), (3, 2, 1)], 24: [(10, 9, 8), (5, 4, 3)], 19: [(6, 8, 4), (2, 1, 9)]}
WAISTY = 420

# ---------------------------------------------------------------------------------------------
# Functions
# ---------------------------------------------------------------------------------------------

# ======================================================================
# from scene.py
# ======================================================================
def pal(d): return [((w>>11&31)*255//31,(w>>6&31)*255//31,(w>>1&31)*255//31) for w in d.body.palette()]

def fr_(d,s,p,k): return fi.lp._frame(d.body, body_build.donor_frames_by_phase(d.body,d.body.table0[s],d.starts)[p-1][k],0)

def img(fr,P):
    im=Image.new("RGBA",(fr.width,fr.height)); px=im.load()
    for y in range(fr.height):
        for x in range(fr.width):
            v=fr.indices[y*fr.stride+x]
            if v: px[x,y]=P[v]+(255,)
    return im,fr.anchor_x,fr.anchor_y

def split(d,P,up,down):
    a,ax,ay=img(fr_(d,*up),P); b,bx,by=img(fr_(d,*down),P)
    L=max(ax,bx); T=max(ay,by); W=L+max(a.width-ax,b.width-bx); H=T+max(a.height-ay,b.height-by)
    ca=Image.new("RGBA",(W,H)); ca.alpha_composite(a,(L-ax,T-ay)); cb=Image.new("RGBA",(W,H)); cb.alpha_composite(b,(L-bx,T-by))
    out=Image.new("RGBA",(W,H)); out.alpha_composite(cb.crop((L,0,W,H)),(L,0)); out.alpha_composite(ca.crop((0,0,L,H)),(0,0)); return out


# ======================================================================
# from arm.py
# ======================================================================
def frames(d,slot):
    out=[]
    for pi,ph in enumerate(body_build.donor_frames_by_phase(d.body,d.body.table0[slot],d.starts)):
        for k,rel in enumerate(ph): out.append(((slot,pi+1,k),fi.lp._frame(d.body,rel,0)))
    return out

def crop(im): return im.crop(im.getbbox())


# ======================================================================
# from compose.py
# ======================================================================
def arm_from(hp, ax=None):
    bb=hp.getbbox(); im=hp.crop(bb); ax=(ax-bb[0]) if ax is not None else im.width//3
    a=im.split()[3]; w,h=im.size
    tr=max(max((x for x in range(w) if a.getpixel((x,y))),default=0) for y in range(int(h*.45),int(h*.65)))
    rows=[y for y in range(int(h*.55)) if any(a.getpixel((x,y)) for x in range(min(w-1,tr+10),w))]
    y0,y1=max(0,min(rows)-1),min(h-1,max(rows)+1)
    return crop(im.crop((ax+8,y0,w,y1+1)))

def dangle_feet(body,deg,frac=0.09):
    """cut the bottom rows (the feet) and turn them about the ankle so the toes point down"""
    w,h=body.size; fh=max(4,int(h*frac)); y0=h-fh
    a=body.split()[3]; xs=[x for x in range(w) if a.getpixel((x,y0))]
    px=(min(xs)+max(xs))/2 if xs else w/2
    pad=Image.new("RGBA",(w+fh*2,h+fh*2)); feet=Image.new("RGBA",pad.size)
    top=body.crop((0,0,w,y0)); pad.alpha_composite(top,(fh,0))
    feet.alpha_composite(body.crop((0,y0,w,h)),(fh,y0))
    feet=feet.rotate(-deg,center=(fh+px,y0),resample=Image.NEAREST)
    pad.alpha_composite(feet)
    return crop(pad)


# ======================================================================
# from v4.py
# ======================================================================
def punch_frames(d,slot):
    fs=frames(d,slot); return sorted(fs,key=lambda t:t[1].width)

def make_arm(d,P,slot,which,rot,mirror):
    fs=punch_frames(d,slot); pick=fs[-1] if which=="full" else fs[len(fs)//2]
    arm=arm_from(img(pick[1],P)[0],pick[1].anchor_x)
    arm=arm.rotate(rot,expand=True,resample=Image.NEAREST)
    if mirror: arm=arm.transpose(Image.FLIP_LEFT_RIGHT)
    return crop(arm)

def base_of(arm):
    a=arm.split()[3]; w,h=arm.size
    xs=[x for y in range(h-6,h) for x in range(w) if a.getpixel((x,y))]
    return (min(xs)+max(xs))//2

def tilt_head(body,deg,frac=0.14):
    w,h=body.size; y0=int(h*frac); a=body.split()[3]
    xs=[x for x in range(w) if a.getpixel((x,y0))]; px=(min(xs)+max(xs))/2
    pad=Image.new("RGBA",(w+40,h+40)); head=Image.new("RGBA",pad.size)
    pad.alpha_composite(body.crop((0,y0,w,h)),(20,20+y0))
    head.alpha_composite(body.crop((0,0,w,y0+2)),(20,20))
    head=head.rotate(deg,center=(20+px,20+y0),resample=Image.NEAREST)
    pad.alpha_composite(head)
    return crop(pad)

def hang(d,P,slot=0x0E,which="full",rot=90,mirror=True,shoulder_mode="front",head=0,dangle=60):
    body=crop(img(fr_(d,0x4B,1,0),P)[0])
    a=body.split()[3]; w,h=body.size; sy=int(h*0.19)
    xs=[x for x in range(w) if a.getpixel((x,sy))]
    sx = max(xs)-3 if shoulder_mode=="front" else (min(xs)+max(xs))//2
    if dangle: body=dangle_feet(body,dangle)
    arm=make_arm(d,P,slot,which,rot,mirror); bx_=base_of(arm)
    # tilt head after feet (head at top: crop offsets unchanged at top except head may grow up)
    if head:
        hb=tilt_head(body,head); dy=hb.height-body.height; dx=0
        # tilt_head crops; keep feet alignment: bottom aligned
        body=hb; sy+=dy
        a=body.split()[3]; xs=[x for x in range(body.width) if a.getpixel((x,sy))]
        sx = max(xs)-3 if shoulder_mode=="front" else (min(xs)+max(xs))//2
    top=arm.height; L=arm.width
    can=Image.new("RGBA",(body.width+2*L,body.height+top))
    can.alpha_composite(arm,(L+sx-bx_,top+sy-arm.height+10))
    can.alpha_composite(body,(L,top))
    return crop(can)


# ======================================================================
# from realmock4.py
# ======================================================================
def big(im,S): return im.resize((round(im.width*S),round(im.height*S)),Image.NEAREST)

def draw_rope(im):
    for y in range(0,im.height,230): im.paste(rope,(486,y))

def label(t,s): ImageDraw.Draw(t).text((8,8),s,fill=(255,255,255)); return t


# ======================================================================
# from rope5.py
# ======================================================================
def horiz_arm(d,P):
    fs=punch_frames(d,0x0F); pick=fs[-1]
    return arm_from(img(pick[1],P)[0],pick[1].anchor_x)

def end_centres(arm):
    a=arm.split()[3]; w,h=arm.size
    def col_c(x): ys=[y for y in range(h) if a.getpixel((x,y))]; return (min(ys)+max(ys))/2 if ys else h/2
    xs=[x for x in range(w) if any(a.getpixel((x,y)) for y in range(h))]
    l,r=min(xs),max(xs)
    return (l,col_c(l+1)),(r-2,col_c(r-2))

def aimed_arm(harm,vec):
    """scale the horizontal arm to |vec| and turn it to point along vec (dx, dy screen); returns image and base point"""
    (bx,by),(tx,ty)=end_centres(harm)
    L0=math.hypot(tx-bx,ty-by); L=math.hypot(*vec)
    s=L/L0
    arm=harm.resize((max(1,round(harm.width*s)),harm.height),Image.NEAREST)
    bx,tx=bx*s,tx*s
    a0=math.atan2(-(ty-by),tx-bx); a1=math.atan2(-vec[1],vec[0])
    deg=math.degrees(a1-a0)
    pad=max(arm.size)*2; can=Image.new("RGBA",(pad,pad)); ox,oy=pad//2-int(bx),pad//2-int(by)
    can.alpha_composite(arm,(ox,oy))
    can=can.rotate(deg,center=(pad//2,pad//2),resample=Image.NEAREST)
    return can,(pad//2,pad//2)


# ======================================================================
# from frank.py
# ======================================================================
def run_frames(d,P):
    return [crop(img(f,P)[0]) for _,f in frames(d,0x4A)]


# ======================================================================
# from frank3.py
# ======================================================================
def rowspan(im,y):
    a=im.split()[3]; xs=[x for x in range(im.width) if a.getpixel((x,y))]
    return (min(xs),max(xs)) if xs else None


# ======================================================================
# from frank5.py
# ======================================================================
def fist_line(F):
    my=sum(y for _,y in F)/len(F); mx=sum(x for x,_ in F)/len(F)
    sxx=sum((x-mx)**2 for x,_ in F); syy=sum((y-my)**2 for _,y in F); sxy=sum((x-mx)*(y-my) for x,y in F)
    phi=0.5*math.atan2(2*sxy,sxx-syy); vx,vy=math.cos(phi),math.sin(phi)
    if vy<0: vx,vy=-vx,-vy
    return math.degrees(math.atan2(vx,vy))   # angle of the fist line from vertical

def rot_pt(dx,dy,a):
    t=math.radians(a); return dx*math.cos(t)+dy*math.sin(t), -dx*math.sin(t)+dy*math.cos(t)

def place(sc,fr,k,mode,anchor):
    """mode a: body still, fist slides on the rope. mode b: fist held still, body pulls up."""
    cx,cy=fr["waist"]; rfx,rfy=fr["rel"]
    if mode=="a": X=ROPEX-round((cx+rfx)*k); Y=WAISTY-round(cy*k)
    else:         X=ROPEX-round((cx+rfx)*k); Y=anchor-round((cy+rfy)*k)
    sc.alpha_composite(big(fr["im"],k),(X,Y))


# ======================================================================
# from cut7.py (build7 as re-defined by rl_frames.py: legs come from legprep)
# ======================================================================
def build7(d,P,runs,legfollow=0.5,head_abs=30,clamp=40,arm=False,legs_frame=(0x4B,1,0),theta=None,legclear=None):
    legs0=crop(img(fr_(d,*legs_frame),P)[0]); legs0=dangle_feet(legs0,60)
    ly,lx,legs=legprep(legs0)
    if LEGX_ONLY is not None: LEGX_ONLY.clear()
    parts=[cut_upper7(r) for r in runs]
    F=[(f[0]-w[0], f[1]-w[1]) for _,w,_,f,_ in parts]
    theta=max(-clamp,min(clamp,fist_line(F) if theta is None else theta)); rot=-theta
    head=max(0,head_abs-abs(rot)) if HEADREL is None else HEADREL
    harm=horiz_arm(d,P) if arm else None
    out=[]
    for (up,(wx,wy),(nx,ny),(fx,fy),bk),r in zip(parts,runs):
        if arm:
            up=up.copy(); pp=up.load()
            for y in range(int(r.height*.18),up.height):
                for x in range(int(fx)-9,up.width): pp[x,y]=(0,0,0,0)
        P0=90; pad=Image.new("RGBA",(up.width+2*P0,up.height+2*P0)); pad.alpha_composite(up,(P0,P0))
        if head:
            hd=Image.new("RGBA",pad.size); bd=Image.new("RGBA",pad.size)
            bd.alpha_composite(pad.crop((0,P0+ny,pad.width,pad.height)),(0,P0+ny))
            hd.alpha_composite(pad.crop((0,0,pad.width,P0+ny+2)))
            hd=ROTF(hd,head,(P0+nx,P0+ny)); bd.alpha_composite(hd); pad=bd
        pad=ROTF(pad,rot,(P0+wx,P0+wy))
        rfx,rfy=rot_pt(fx-wx,fy-wy,rot)
        cx,cy=P0+wx,P0+wy
        can=Image.new("RGBA",(pad.width+legs.width+40,pad.height+legs.height+40))
        lgx,lgy=cx,cy
        if LEGX_ONLY is not None and id(r) in LEGX_ONLY:
            ddx,ddy=rot_pt(LEGX_ONLY[id(r)]-wx,0,rot); lgx,lgy=cx+ddx,cy+ddy; LEGLOG.append(round(LEGX_ONLY[id(r)]-wx,1))
        lg=Image.new("RGBA",can.size); lg.alpha_composite(legs,(int(round(lgx-lx)),int(round(lgy))-SEAM))
        lg0=lg; lg=ROTF(lg0,rot*legfollow,(cx,cy)) if legfollow else lg0
        if legclear is not None:
            limit=cx+rfx-legclear; la=0
            def front(im):
                bb=im.crop((0,int(cy+8),im.width,im.height)).getbbox(); return bb[2] if bb else 0
            while front(lg)>limit and la>-LEGMAX:
                la-=2; lg=ROTF(lg0,la,(cx,cy))
            LEGLOG.append(la)
        can.alpha_composite(lg)
        fist_pt=(cx+rfx,cy+rfy)
        if arm:
            sx0=rowspan(r,int(r.height*.20))[1]-4; sy0=int(r.height*.20)
            srx,sry=rot_pt(sx0-wx,sy0-wy,rot); sh=(cx+srx,cy+sry)
            (bx_,by_),(tx_,ty_)=end_centres(harm); L0=math.hypot(tx_-bx_,ty_-by_)
            grip=(cx+rfx, sh[1]-L0*0.92)
            ai,(px_,py_)=aimed_arm(harm,(grip[0]-sh[0],grip[1]-sh[1]))
            back=Image.new("RGBA",can.size); back.alpha_composite(ai,(int(sh[0]-px_),int(sh[1]-py_)))
            back.alpha_composite(can); can=back; fist_pt=grip
        can.alpha_composite(pad,(0,0))
        out.append(dict(im=can,fist=fist_pt,waist=(cx,cy),rel=(fist_pt[0]-cx,fist_pt[1]-cy)))
    return out,theta,F

def _cu7(run, cut=.45):
    """upper body with BOTH arms kept (user: keep the near arm); hands hanging below the cut are kept
    by small boxes around them. Returns up, waist, neck, front fist, back hand (or None)."""
    h=run.height; W=run.width; wy=int(h*cut); wl,wr=rowspan(run,wy)
    a=run.split()[3]; src=run.load()
    op=lambda x,y: a.getpixel((x,y))>0
    # front fist: rightmost in rows 20..54%
    rows=range(int(h*.20),int(h*.54))
    mx=max(max((x for x in range(W) if op(x,y)),default=0) for y in rows)
    ys=[y for y in rows if op(mx,y) or (mx>0 and op(mx-1,y))]; fy=sum(ys)/len(ys)
    blob=[(x,y) for y in rows for x in range(mx-5,mx+1) if op(x,y) and abs(y-fy)<=6]
    fist=(mx-2,sum(p[1] for p in blob)/len(blob))
    # back hand: leftmost in rows 38..56% if clearly behind the waist
    rows2=range(int(h*.36),int(h*.50))
    lx=min(min((x for x in range(W) if op(x,y)),default=W) for y in rows2)
    back=None
    if lx<wl-4:
        ys=[y for y in rows2 if op(lx,y) or op(lx+1,y)]; back=(lx+2,sum(ys)/len(ys))
    up=Image.new("RGBA",run.size); px=up.load()
    for y in range(h):
        for x in range(W):
            if not op(x,y): continue
            keep = y<wy+1
            if SEAM and wy-SEAM<=y<=wy+SEAM and wl-1<=x<=wr+1:
                # dithered, uneven seam: Bayer threshold falls off over the band, offset per column
                off=((x*37+11)%5)-2                      # deterministic -2..2 jitter per column
                t=(y-(wy-SEAM)+off)/(2*SEAM+1)           # 0 at band top -> 1 at bottom
                keep = BAYER[y%4][x%4]/16.0 >= t
            if not keep and fist[1]>wy-4 and x>=fist[0]-7 and y<=fist[1]+5: keep=True
            if not keep and back and back[1]>wy-4 and x<=back[0]+6 and y<=back[1]+5: keep=True
            if keep: px[x,y]=src[x,y]
    up=up.crop((0,0,W,int(h*.62)))
    ny=int(h*.14); nl,nr=rowspan(run,ny)
    wxc=(wl+wr)/2
    if LEGX_ONLY is not None and abs(fist[1]-wy)<=4:
        # forearm crosses the cut row: take the waist from the narrowest torso row instead
        best=None
        for y in range(int(h*.44),int(h*.56)):
            runs=[];cur=None
            for x in range(W):
                if op(x,y): cur=[x,x] if cur is None else [cur[0],x]
                elif cur: runs.append(cur);cur=None
            if cur: runs.append(cur)
            if not runs: continue
            L=max(runs,key=lambda q:q[1]-q[0])
            if best is None or L[1]-L[0]<best[0]: best=(L[1]-L[0],(L[0]+L[1])/2)
        if best: wxc=best[1]
    if LEGX_ONLY is not None: LEGX_ONLY[id(run)]=wxc; wxc=(wl+wr)/2
    return up,(wxc,wy),((nl+nr)/2,ny),fist,back


# ======================================================================
# from v15.py
# ======================================================================
def scale_run(r,s,pv,y0,y1):
    """horizontally rescale everything right of pivot pv (rows y0..y1) by s (s<1 squash, s>1 stretch)"""
    W=r.width+int(max(0,(r.width-pv)*(s-1)))+2
    out=Image.new("RGBA",(W,r.height)); out.alpha_composite(r,(0,0)); px=out.load(); src=r.load()
    for y in range(y0,y1):
        for x in range(pv+1,W):
            sx=pv+(x-pv)/s; xi=int(round(sx))
            px[x,y]=src[xi,y] if xi<r.width else (0,0,0,0)
    return out

def fist_rel(r):
    _,w,_,f,_=cut_upper7(r); return w,f,(f[0]-w[0],f[1]-w[1])

def _lo(rs,groups_idx):
    angs=[]
    for g in groups_idx: angs.append(fist_line([fist_rel(rs[i])[2] for i in g]))
    return max(-40,min(40,sum(angs)/len(angs)))

def b_pv(b):
    w,f,_=fist_rel(b); a=b.split()[3]; fy=int(f[1])
    mx=[max((x for x in range(b.width) if a.getpixel((x,y))),default=None) for y in range(fy-10,fy+7)]
    return min(m for m in mx if m is not None)


# ======================================================================
# from v16.py
# ======================================================================
def chest_x(r,rot):
    """median rotated front edge of the chest (rows 20-40%, skipping the fist band)"""
    w,f,_=fist_rel(r); a=r.split()[3]; h=r.height; xs=[]
    for y in range(int(h*.20),int(h*.40)):
        if abs(y-f[1])<7: continue
        m=max((x for x in range(r.width) if a.getpixel((x,y))),default=None)
        if m is None: continue
        xs.append(rot_pt(m-w[0],y-w[1],rot)[0])
    return statistics.median(xs)

def band_scale(b,s):
    w,f,_=fist_rel(b); fy=int(f[1]); pv=b_pv(b)
    return scale_run(b,s,pv,fy-5,fy+6), pv

def two_arm16(name,lean=None,tol=1.5):
    fid,groups=ARMS[name]; d=fi._Donor(mkt,fid); P=pal(d); rf=run_frames(d,P)
    idx=[i for g in groups for i in g]; runs=[rf[i-1] for i in idx]
    gidx=[[idx.index(i) for i in g] for g in groups]
    th=lean_of(runs,gidx) if lean is None else -lean; rot=-th
    gaps=[]
    for r in runs:
        _,_,rel=fist_rel(r); gaps.append(rot_pt(rel[0],rel[1],rot)[0]-chest_x(r,rot))
    G=statistics.median(gaps); out=[]; log=[]
    for k,(r,g) in enumerate(zip(runs,gaps)):
        Gk=G+GAPADJ.get(name,{}).get(idx[k],0)
        if abs(g-Gk)>tol:
            w,f,_=fist_rel(r); pv=b_pv(r)
            need=(g-Gk)/math.cos(math.radians(rot))
            s=max(0.4,min(1.6,1-need/max(1,(f[0]-pv))))
            r,_=band_scale(r,s); log.append((idx[k],round(s,2)))
        out.append(r)
    after=[]
    for r in out:
        _,_,rel=fist_rel(r); after.append(round(rot_pt(rel[0],rel[1],rot)[0]-chest_x(r,rot),1))
    built,theta,F=build7(d,P,out,legfollow=0,theta=th)
    print(name,"lean",round(th,1),"gap median",G,"before",[round(x,1) for x in gaps],"scaled",log,"after",after)
    return rf,idx,built,th


# ======================================================================
# from v17.py
# ======================================================================
def scale2x(a):
    """EPX/Scale2x on an HxWx4 uint8 array"""
    P=a; H,W=a.shape[:2]
    pad=np.pad(a,((1,1),(1,1),(0,0)),mode='edge')
    A=pad[0:H,1:W+1]; B=pad[1:H+1,2:W+2]; C=pad[1:H+1,0:W]; D=pad[2:H+2,1:W+1]
    eq=lambda x,y: np.all(x==y,axis=-1)[...,None]
    E0=np.where(eq(C,A)&~eq(C,D)&~eq(A,B),A,P)
    E1=np.where(eq(A,B)&~eq(A,C)&~eq(B,D),B,P)
    E2=np.where(eq(D,C)&~eq(D,B)&~eq(C,A),C,P)
    E3=np.where(eq(B,D)&~eq(B,A)&~eq(D,C),D,P)
    out=np.zeros((H*2,W*2,4),np.uint8)
    out[0::2,0::2]=E0; out[0::2,1::2]=E1; out[1::2,0::2]=E2; out[1::2,1::2]=E3
    return out

def rotsprite(im,a,c):
    """RotSprite-style: Scale2x x3 (8x), rotate nearest, sample back at 1x"""
    if abs(a)<0.01: return im
    arr=np.array(im.convert("RGBA")); arr[arr[...,3]==0]=0
    for _ in range(3): arr=scale2x(arr)
    big8=Image.fromarray(arr,"RGBA").rotate(a,center=(c[0]*8+4,c[1]*8+4),resample=Image.NEAREST)
    return big8.resize(im.size,Image.NEAREST)


# ======================================================================
# from rom/rl_frames.py
# ======================================================================
def legprep(legs0):
    h=legs0.height; w=legs0.width; ly=int(h*.45); ll,lr=rowspan(legs0,ly); lx=(ll+lr)/2
    if not LEGCUT: return ly,lx,legs0.crop((0,ly-SEAM,w,h))
    lc=int(h*LEGCUT); seg=np.array(legs0.crop((0,lc,w,h)).convert("RGBA")); seg[seg[...,3]==0]=0
    for _ in range(3): seg=scale2x(seg)
    newh=h-(ly-SEAM)
    if not LEGFILL:
        return ly,lx,Image.fromarray(seg,"RGBA").resize((w,newh),Image.NEAREST)
    # fill: each row takes the standing frame's own silhouette (back edge as is; front edge
    # interpolated hip -> thigh through the arm rows), resampled from the clean stretched thigh
    fr_top=rowspan(legs0,ly)[1]; fr_lc=rowspan(legs0,lc)[1]
    out=np.zeros((newh,w,4),np.uint8); H8=seg.shape[0]
    for i in range(newh):
        y=ly-SEAM+i; sp=rowspan(legs0,min(h-1,max(y,ly)))
        tl=sp[0]
        if y<lc: tr=round(fr_top+(fr_lc-fr_top)*max(0,y-ly)/max(1,lc-ly))
        else: tr=sp[1]
        sy=min(H8-1,int((i+.5)/newh*H8)); row=seg[sy]; xs=np.nonzero(row[:,3])[0]
        if len(xs)==0 or tr<tl: continue
        sl,sr=xs[0],xs[-1]
        for x in range(tl,tr+1):
            sx=int(sl+(x-tl+.5)/(tr-tl+1)*(sr-sl+1)); sx=min(sr,max(sl,sx))
            out[i,x]=row[sx]
    return ly,lx,Image.fromarray(out,"RGBA")

def _cls(c):
    r,g,b=c[:3]; lum=(r+g+b)/3
    if b>r+40 and g>r+20: return "cyan"
    if lum<60: return "dark"
    return "light"

def head_parts(im, rows, face=False):
    """hat (light pixels down to the hat bottom) + face/hair below it. face=False (the run frame
    to clear): dark pixels only below the hat. face=True (the source head): every non-cyan,
    non-shirt-white pixel below the hat, so the grey/gold face shading is kept (v22 bug: it was
    dropped, leaving an empty hat)."""
    px=im.load(); W=im.width; mask=set(); hat=[]
    hat_bottom=None
    for y in range(rows):
        row=[(x,_cls(px[x,y])) for x in range(W) if px[x,y][3]]
        if hat_bottom is None and any(c=="dark" for _,c in row) and sum(c=="light" for _,c in row)<len(row)*0.5:
            hat_bottom=y
        for x,c in row:
            if c=="cyan": continue
            if hat_bottom is None or y<=hat_bottom+1:
                if c=="light": hat.append((x,y))
                mask.add((x,y))
            elif c=="dark" or (face and tuple(px[x,y][:3]) not in SHIRT_WHITE): mask.add((x,y))
    if face and hat:   # below the hat: only the columns under its front 80% (not the shoulder)
        hl=min(p[0] for p in hat); hr=max(p[0] for p in hat); lim=hl+0.2*(hr-hl)
        hb=max(p[1] for p in hat)
        mask={(x,y) for (x,y) in mask if y<=hb or x>=lim}
    if not face and hat:   # the run hat's brim tip below the hat-bottom row: flood through hat colours
        cols={tuple(px[x,y][:3]) for x,y in hat}; todo=list(hat); seen=set(hat)
        while todo:
            x,y=todo.pop()
            for nx_ in (x-1,x,x+1):
                for ny_ in (y-1,y,y+1):
                    if (nx_,ny_) in seen or not (0<=nx_<W and 0<=ny_<rows): continue
                    seen.add((nx_,ny_)); c=px[nx_,ny_]
                    if c[3] and tuple(c[:3]) in cols and _cls(c)=="light": mask.add((nx_,ny_)); todo.append((nx_,ny_))
    return mask,hat

def axis(pts):
    mx=sum(p[0] for p in pts)/len(pts); my=sum(p[1] for p in pts)/len(pts)
    sxx=sum((p[0]-mx)**2 for p in pts); syy=sum((p[1]-my)**2 for p in pts); sxy=sum((p[0]-mx)*(p[1]-my) for p in pts)
    return math.degrees(0.5*math.atan2(2*sxy,sxx-syy)),(mx,my)

def swap_head(up, run, src):
    rr=int(run.height*.22); rs=int(src.height*HEADROWS)
    mr,hr=head_parts(run,rr); ms,hs=head_parts(src,rs,face=True)
    ar,cr=axis(hr); as_,cs=axis(hs)
    head=Image.new("RGBA",src.size); hp=head.load(); sp=src.load()
    for (x,y) in ms: hp[x,y]=sp[x,y]
    big=Image.new("RGBA",(src.width+60,src.height+60)); big.alpha_composite(head,(30,30))
    big=ROTF(big,as_-ar,(30+cs[0],30+cs[1]))     # PIL: +angle = counter-clockwise; image y is down
    out=up.copy(); op=out.load()
    for (x,y) in mr:
        if y<out.height: op[x,y]=(0,0,0,0)
    lay=Image.new("RGBA",out.size); lay.alpha_composite(big,(int(round(cr[0]-cs[0]-30)),int(round(cr[1]-cs[1]-30))))  if False else None
    lay=Image.new("RGBA",(out.width+200,out.height+200)); lay.alpha_composite(big,(100+int(round(cr[0]-cs[0]-30)),100+int(round(cr[1]-cs[1]-30))))
    out.alpha_composite(lay.crop((100,100,100+out.width,100+out.height)))
    SWAPLOG.append((round(ar,1),round(as_,1)))
    return out

def cut_upper7(run, cut=.45):
    up,w,n,f,b=_cu7(run,cut)
    if HEADIMG is not None: up=swap_head(up,run,HEADIMG)
    return up,w,n,f,b

def _crop(im, pts):
    bb=im.getbbox(); out=im.crop(bb)
    return out,[(x-bb[0],y-bb[1]) for x,y in pts]

def rope_frames(name, fid):
    d=fi._Donor(mkt,fid); P=pal(d)
    global HEADIMG
    HEADIMG=crop(img(fr_(d,*HEADSRC[name]),P)[0]) if name in HEADSRC else None
    rf,idx,built,th=two_arm(name)
    HEADIMG=None
    st=fr_(d,0,1,0); sim,sax,say=img(st,P); stance_feet=sim.getbbox()[3]-say
    feet_off=stance_feet+STOCK_ROPE_FEET_EXTRA
    out=[]
    for j,b in enumerate(built):
        im,[(fx,fy),(wx,wy)]=_crop(b["im"],[b["fist"],b["waist"]])
        feet=im.height
        ax=int(round(fx)); ay=feet-feet_off
        out.append(dict(name=f"rope{j}", run=idx[j], im=im, x=ax, y=ay, fist=(fx,fy)))
    return d,P,out,dict(lean=th,stance_feet=stance_feet,feet_off=feet_off)

def ledge_frames(name, fid):
    d=fi._Donor(mkt,fid); P=pal(d)
    hf=hang(d,P,which="full",head=30,**LEDGE_KW)
    pad=Image.new("RGBA",(hf.width+40,hf.height+20)); pad.alpha_composite(hf,(20,10))
    a=pad.split()[3]; top=a.getbbox()[1]
    xs=[x for x in range(pad.width) if a.getpixel((x,top+2))]; fx=sum(xs)/len(xs)
    out=[]
    for lab,ang in (("C",0),("R",-3),("L",3)):
        g=rotsprite(pad,ang,(fx,top)) if ang else pad
        im,[(hx,hy)]=_crop(g,[(fx,top)])
        out.append(dict(name=f"ledge{lab}", im=im, x=int(round(hx+LEDGE_ANCHOR_FROM_HAND[0])), y=int(round(hy+LEDGE_ANCHOR_FROM_HAND[1])), hand=(hx,hy)))
    return out

def to_indices(im, P):
    rev={}
    for i,c in enumerate(P):
        if i and c not in rev: rev[c]=i
    w,h=im.size; px=im.load(); idx=bytearray(w*h); bad=0
    for y in range(h):
        for x in range(w):
            r,g,b,al=px[x,y]
            if al==0: continue
            if al!=255 or (r,g,b) not in rev: bad+=1; continue
            idx[y*w+x]=rev[(r,g,b)]
    return bytes(idx),bad


# ======================================================================
# from rom/castpick.py
# ======================================================================
def fist_ys(rf):
    out=[]
    for r in rf:
        up,(wx,wy),(nx,ny),(fx,fy),bk=cut_upper7(r); out.append(fy-wy)
    return out

def pick_groups(rf):
    y=fist_ys(rf); n=len(y)
    cross=[i for i in range(n) if y[i]>-8 and y[i]>=y[(i-1)%n] and y[i]>=y[(i+1)%n]]
    if len(cross)<2:   # fall back: the two lowest fists about half a cycle apart
        a=max(range(n),key=lambda i:y[i]); b=max((i for i in range(n) if min((i-a)%n,(a-i)%n)>=n//3),key=lambda i:y[i]); cross=sorted([a,b])
    arcs=[]
    for k,c in enumerate(cross):
        nxt=cross[(k+1)%len(cross)]; arc=[]; i=(c+1)%n
        while i!=nxt: arc.append(i); i=(i+1)%n
        if arc: arcs.append(arc)
    arcs=sorted(arcs,key=lambda a:min(y[i] for i in a))[:2]
    arcs.sort(key=lambda a:a[0])
    groups=[]
    for arc in arcs:
        top=min(y[i] for i in arc); hi=next(i for i in arc if y[i]<=0.75*top)
        groups.append(tuple(((hi-k)%n)+1 for k in range(3)))
    return groups,y


# ======================================================================
# from rom/v24cast.py
# ======================================================================
def lean_of(runs,gidx): return -min(LEANCAP,abs(_lo(runs,gidx)))   # always lean back (Kabal came out +25, hunched forward)

def setup(name,fid):
    base=SPRITESET.get(fid,fid)
    if base in USERPICKS: groups=USERPICKS[base]; src="user"
    else:
        d=fi._Donor(mkt,fid); P=pal(d); groups,_=pick_groups(run_frames(d,P)); src="rule"
    ARMS[name]=(fid,groups)
    GAPADJ.setdefault(name,{groups[1][0]:-4})
    if base==0: LEAN16[name]=25; GAPADJ[name]={3:-5}
    return groups,src


# glue that the scratch files set as one-liners
ROTF = rotsprite                       # v17 --smooth: every rotation is RotSprite
two_arm = lambda name: two_arm16(name, lean=LEAN16.get(name))   # v20/rl_frames

# ---------------------------------------------------------------------------------------------
# Mock background (realmock4.py): the stock rope screenshot with Sub-Zero painted out
# ---------------------------------------------------------------------------------------------
_bg = {}
def _load_bg():
    if _bg: return _bg["rclean"]
    R = Image.open(os.path.join(OUT, "screens/rope_shaft_stock.png")).convert("RGB")
    rclean = R.copy(); px = rclean.load(); src = R.load()
    X0, X1, Y0, Y1, DX = 416, 536, 236, 706, -114
    for y in range(Y0, Y1):
        def mean(xs): v = [sum(src[x, y]) for x in xs]; return sum(v) / len(v)
        g = ((mean(range(X0-8, X0)) + mean(range(X1, X1+8))) / 2) / (((mean(range(X0+DX-8, X0+DX)) + mean(range(X1+DX, X1+DX+8))) / 2) or 1)
        for x in range(X0, X1):
            r, gg, b = src[x+DX, y]; px[x, y] = (min(255, int(r*g)), min(255, int(gg*g)), min(255, int(b*g)))
    globals()["rope"] = R.crop((486, 0, 502, 230)); _bg["rclean"] = rclean
    return rclean

# ---------------------------------------------------------------------------------------------
# Entry points
# ---------------------------------------------------------------------------------------------
def mock(names, tag="flat"):
    """v24cast.py render: mode 'a' (body fixed, fist on the rope), 6 frames per fighter."""
    rclean = _load_bg(); res = {}
    for name, fid in names:
        setup(name, fid)
        globals()["HEADIMG"] = None
        d = fi._Donor(mkt, fid); P = pal(d)
        if name in HEADSRC: globals()["HEADIMG"] = crop(img(fr_(d, *HEADSRC[name]), P)[0])
        rf, idx, built, th = two_arm16(name, lean=LEAN16.get(name)); globals()["HEADIMG"] = None
        k = 420 / (rf[0].height * 1.05); row = []
        for j, b in enumerate(built):
            sc = rclean.copy(); draw_rope(sc); sc = sc.convert("RGBA"); place(sc, b, k, "a", 0)
            row.append(label(sc.convert("RGB").crop((330, 100, 650, 780)), f"{name} #{idx[j]}"))
        res[name] = row
    ns = [n for n, _ in names]
    for c0 in range(0, len(ns), 6):
        chunk = ns[c0:c0+6]; fr = []
        for j in range(6):
            g = Image.new("RGB", (320*len(chunk), 680))
            for c, n in enumerate(chunk): g.paste(res[n][j], (c*320, 0))
            fr.append(g.resize((g.width//2, g.height//2)))
        fr[0].save(os.path.join(OUT, f"{tag}_{c0//6+1}_rope_climb.gif"), save_all=True, append_images=fr[1:], duration=200, loop=0)
        st = Image.new("RGB", (320*6, 680*len(chunk)))
        for c, n in enumerate(chunk):
            for j in range(6): st.paste(res[n][j], (j*320, c*680))
        st.resize((st.width//2, st.height//2)).save(os.path.join(OUT, f"{tag}_{c0//6+1}_strips.png"))

def export(names, outdir):
    """Game-ready frames: 6 rope frames (anchor = gripping fist, feet = stance feet + 12) and
    3 ledge frames C/R/L (anchor = hand top + (-6, +5)), as PNG + anchors.json per fighter."""
    os.makedirs(outdir, exist_ok=True); meta = {}
    for name, fid in names:
        setup(name, fid)
        d, P, rope_f, info = rope_frames(name, fid)
        led = ledge_frames(name, fid); m = {"fid": fid, "groups": ARMS[name][1], "lean": info["lean"], "rope": [], "ledge": []}
        for f in rope_f:
            fn = f"{name.lower()}_{f['name']}_run{f['run']}.png"; f["im"].save(os.path.join(outdir, fn))
            m["rope"].append({"file": fn, "run_frame": f["run"], "anchor": [f["x"], f["y"]], "size": list(f["im"].size)})
        for f in led:
            fn = f"{name.lower()}_{f['name']}.png"; f["im"].save(os.path.join(outdir, fn))
            m["ledge"].append({"file": fn, "anchor": [f["x"], f["y"]], "size": list(f["im"].size)})
        meta[name] = m
    json.dump(meta, open(os.path.join(outdir, "anchors.json"), "w"), indent=1)

if __name__ == "__main__":
    ap = argparse.ArgumentParser()
    ap.add_argument("names", nargs="?", default="")
    ap.add_argument("--mock", action="store_true"); ap.add_argument("--export")
    ap.add_argument("--tag", default="flat")
    a = ap.parse_args()
    sel = [c for c in CAST if not a.names or c[0] in a.names.upper().split(",")]
    if a.export: export(sel, a.export)
    if a.mock or not a.export: mock(sel, a.tag)
