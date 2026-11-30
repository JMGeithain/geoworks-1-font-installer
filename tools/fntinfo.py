#!/usr/bin/env python3
# Liest eine GeoWorks-1.x-Schriftdatei (.FNT, Kennung 'BSWF') und zeigt
# Name, ID, Größen und die Prüfung Umlaute / ß / Euro - dieselbe Logik
# wie im Font-Installer (Referenz für die Tests).
import struct, sys
CHK = [(0x80,'Ä'),(0x85,'Ö'),(0x86,'Ü'),(0x8a,'ä'),(0x9a,'ö'),(0x9f,'ü'),(0xa7,'ß'),(0xdb,'€/¤')]
def parse(d):
    assert d[:4]==b'BSWF'
    fid,maker,fam=struct.unpack_from('<HHB',d,8)
    name=d[0x0d:0x21].split(b'\0')[0].decode('mac_roman')
    pst,pse,ot,oe=struct.unpack_from('<4H',d,0x21)
    sizes=[]
    for p in range(pst+6,pse+6,10):
        st,fr,pt,ds,off=struct.unpack_from('<BBHHI',d,p)
        sizes.append((st,pt,ds,off))
    outl=[]
    for p in range(ot+6,oe+6,26):
        outl.append(struct.unpack_from('<BB',d,p)+struct.unpack_from('<IHHIHHIHH',d,p+2))
    return dict(id=fid,maker=maker,family=fam,name=name,sizes=sizes,outlines=outl)
def glyph(d,off,c):
    b=d[off:]
    first,last=b[0x28],b[0x29]
    if not first<=c<=last: return None
    o,fr,w,fl,us=struct.unpack_from('<HBBBH',b,0x47+8*(c-first))
    if o==0 or fl&0x08: return None
    pw,nr,yo,xo=struct.unpack_from('<BBbb',b,o)
    bpr=(pw+7)//8
    rows=[b[o+4+r*bpr:o+4+(r+1)*bpr] for r in range(nr)]
    bits=[[ (row[x>>3]>>(7-(x&7)))&1 for x in range(pw)] for row in rows]
    return w,xo,yo,bits
def is_euro(bits):
    # ¤ ist links-rechts-symmetrisch, € nicht (Bogen links, offen rechts)
    pw=len(bits[0]) if bits else 0
    diff=sum(1 for r in bits for x in range(pw) if r[x]!=r[pw-1-x])
    tot=sum(map(sum,bits))
    return diff, tot
if __name__=='__main__':
    for fn in sys.argv[1:]:
        d=open(fn,'rb').read(); i=parse(d)
        print(f"{fn}: '{i['name']}' ID {i['id']:04X} maker {i['maker']:04X} fam {i['family']:02X} bitmaps {[s[1] for s in i['sizes']]} outlines {len(i['outlines'])}")
        for st,pt,ds,off in i['sizes'][:6]:
            res=[]
            for c,n in CHK:
                g=glyph(d,off,c)
                if g is None: res.append(n+':-'); continue
                if c==0xdb:
                    df,tot=is_euro(g[3]); res.append(f'{n}:diff{df}/{tot}')
                else: res.append(n+':+')
            print(f'  {pt}pt st{st}', ' '.join(res))
        if not i['sizes'] and i['outlines']:
            print('  nur Umriss:', [hex(x) for x in i['outlines'][0][:4]])

def outline_points(d, ode, c):
    """Punkte (absolut) der Umrisszeichnung von Zeichen c, oder None."""
    st,w,ho,hs,hh,p1o,p1s,p1h,p2o,p2s,p2h=ode
    h=d[ho:ho+hs]; first,last=h[0x16],h[0x17]
    if not first<=c<=last: return None
    wd,fl=struct.unpack_from('<HB',h,0x2b+3*(c-first))
    if fl&0x08: return None
    if c<0x80: base,idx=p1o,c-0x20
    else: base,idx=p2o,c-0x80
    p=base+struct.unpack_from('<H',d,base+2*idx)[0]
    x0,y0,x1,y1=struct.unpack_from('<4h',d,p); p+=8
    p+=1+6*d[p]; p+=1+6*d[p]
    pts=[]; cx=cy=0
    while True:
        t=d[p]; p+=1
        if t in (0,1): cx,cy=struct.unpack_from('<hh',d,p); p+=4; pts.append((cx,cy))
        elif t==2:
            a=struct.unpack_from('<6h',d,p); p+=12; cx,cy=a[4],a[5]; pts+=[(a[0],a[1]),(a[2],a[3]),(cx,cy)]
        elif t==3: break
        elif t==5: return ('accent',)
        elif t==6: cy+=struct.unpack_from('<h',d,p)[0]; p+=2; pts.append((cx,cy))
        elif t==7: cx+=struct.unpack_from('<h',d,p)[0]; p+=2; pts.append((cx,cy))
        elif t==8: dy,dx=struct.unpack_from('<bb',d,p); p+=2; cx+=dx; cy+=dy; pts.append((cx,cy))
        elif t==9:
            a=struct.unpack_from('<6b',d,p); p+=6
            for k in range(3): cy+=a[2*k]; cx+=a[2*k+1]; pts.append((cx,cy))
        else: return ('bad',t)
    return (x0,y0,x1,y1,pts)
