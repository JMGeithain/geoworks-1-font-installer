# Einmalig: zeichnet das Symbol (Blatt mit "A" und "€", gelber Ordner, grüner
# Pfeil) und schreibt es als Pixelbild-Text nach icon.txt. make_icon.py liest
# nur icon.txt - zum Bauen ist keine TrueType-Schrift nötig.
from PIL import Image, ImageDraw, ImageFont
PAL = {'.':None,'K':(0,0,0),'W':(255,255,255),'Y':(255,255,85),'G':(0,170,0),
       'B':(0,0,170),'b':(85,85,255),'S':(170,170,170),'D':(85,85,85)}
SER='/usr/share/fonts/truetype/dejavu/DejaVuSerif-Bold.ttf'
def make(w,h,color,big):
    im=Image.new('RGB',(w*8,h*8),(1,2,3)); d=ImageDraw.Draw(im); s=8
    # Blatt
    pw=int(w*0.50); px0=int(w*0.06); py0=1; ph=h-3
    d.polygon([(px0*s,py0*s),((px0+pw-5)*s,py0*s),((px0+pw)*s,(py0+5)*s),((px0+pw)*s,(py0+ph)*s),(px0*s,(py0+ph)*s)],fill=(255,255,255),outline=(0,0,0),width=s)
    d.polygon([((px0+pw-5)*s,py0*s),((px0+pw-5)*s,(py0+5)*s),((px0+pw)*s,(py0+5)*s)],fill=(170,170,170),outline=(0,0,0),width=s)
    f=ImageFont.truetype(SER,int(ph*0.66*s))
    d.text(((px0+1.5)*s,(py0+ph*0.04)*s),'A',font=f,fill=(0,0,0) if True else (0,0,0))
    f2=ImageFont.truetype(SER,int(ph*0.40*s))
    d.text(((px0+pw*0.56)*s,(py0+ph*0.44)*s),'€',font=f2,fill=(0,0,170) if color else (0,0,0))
    # Ordner
    fx0=int(w*0.60); fy0=int(h*0.50); fw=w-fx0-2; fh=h-fy0-2
    yel=(255,255,85) if color else (255,255,255)
    d.polygon([(fx0*s,(fy0+2)*s),((fx0+fw*0.4)*s,(fy0+2)*s),((fx0+fw*0.48)*s,fy0*s),((fx0+fw)*s,fy0*s),((fx0+fw)*s,(fy0+fh)*s),(fx0*s,(fy0+fh)*s)],fill=yel,outline=(0,0,0),width=s)
    
    # Pfeil vom Blatt in den Ordner
    gr=(0,170,0) if color else (0,0,0)
    ax=fx0+fw*0.5; ay0=2; ay1=fy0-1
    d.rectangle([((ax-2)*s,ay0*s),((ax+2)*s,(ay1-5)*s)],fill=gr)
    d.polygon([((ax-6)*s,(ay1-6)*s),((ax+6)*s,(ay1-6)*s),(ax*s,ay1*s)],fill=gr)
    small=im.resize((w,h),Image.BOX)
    rows=[]
    for y in range(h):
        r=''
        for x in range(w):
            p=small.getpixel((x,y))
            if abs(p[0]-1)+abs(p[1]-2)+abs(p[2]-3)<60 and (p[0]<40 and p[1]<40 and p[2]<40) and im.resize((w,h),Image.NEAREST).getpixel((x,y))==(1,2,3):
                r+='.'; continue
            best=min((k for k in PAL if PAL[k]),key=lambda k:sum((a-b)**2 for a,b in zip(PAL[k],p)))
            if not color and best not in 'KW': best='K' if sum(p)<380 else 'W'
            r+=best
        rows.append(r)
    return rows
out=[]
for name,w,h,color in [('c64x40',64,40,1),('m64x40',64,40,0),('c48x30',48,30,1),('m48x30',48,30,0)]:
    out.append('['+name+']'); out+=make(w,h,color,True)
open('icon.txt','w').write('\n'.join(out)+'\n')
