#!/usr/bin/env python3
"""Font-Installer im 16-Bit-Emulator (Unicorn): die Methoden laufen mit
nachgebildeten Kernelaufrufen und einem kleinen Dateisystem; was das
Programm zeichnet, wird als PNG nachgemalt. Nur zum Prüfen der Logik und
des Aufbaus am PC - ersetzt nicht den Test in GeoWorks.
Aufbau nach test/emu.py von GeoZeit."""
import struct, sys, os, shutil
from unicorn import *
from unicorn.x86_const import *

FLAT = os.environ.get('FLAT', os.path.join(os.path.dirname(__file__), '..', '..', 'ext',
                      'pcgeos-1-sdk-v2', 'build', 'fntinst', 'fntinst.resource.bin'))
raw = open(FLAT, 'rb').read()
foot = raw.rindex(b'G1META01')
code_len, meth_len, rel_len, _ = struct.unpack_from('<HHHH', raw, foot + 8)
code = raw[:code_len]
methods = {}
for i in range(0, meth_len, 4):
    m, off = struct.unpack_from('<HH', raw, code_len + i)
    methods[m] = off

CS, DG, SSEG, SENT = 0x1000, 0x2000, 0x2800, 0x0F00
mu = Uc(UC_ARCH_X86, UC_MODE_16)
mu.mem_map(0, 0x100000)
mu.mem_write(CS * 16, code)
mu.mem_write(SENT * 16, b'\xf4')

def r(reg): return mu.reg_read(reg)
def w(reg, v): mu.reg_write(reg, v & 0xffff)
def s16(v): return v - 0x10000 if v & 0x8000 else v
def setcf(c):
    f = r(UC_X86_REG_EFLAGS)
    mu.reg_write(UC_X86_REG_EFLAGS, (f | 1) if c else (f & ~1))
def lin(seg, off): return seg * 16 + off
def cstr(seg, off, n=200): return bytes(mu.mem_read(lin(seg, off), n)).split(b'\0')[0].decode('mac_roman')

# ---- Dateisystem: Laufwerk 1, Ordner -> echte Ordner ----
ROOT = os.environ.get('FSROOT', '/tmp/fi_fs')
def fs_reset(tree):
    """tree: {'\\GEOWORKS\\FONT': [Dateipfade], ...}"""
    shutil.rmtree(ROOT, ignore_errors=True)
    for d, files in tree.items():
        p = real(d); os.makedirs(p, exist_ok=True)
        for f in files: shutil.copy(f, os.path.join(p, os.path.basename(f).upper()))
def real(path): return os.path.join(ROOT, *[x for x in path.upper().split('\\') if x])
def norm(path):
    parts = []
    for x in path.upper().split('\\'):
        if x in ('', '.'): continue
        if x == '..':
            if parts: parts.pop()
        else: parts.append(x)
    return '\\' + '\\'.join(parts)

heap = [0x4000]
state = dict(cwd='\\', dirs=[], font=0x0202, size=10, style=0, tcol=(0,0,0), acol=(0,0,0), lcol=(0,0,0),
             win=(0, 0, 619, 459), tx=0, ty=0)
files = {}; next_handle = [100]
ops = []; ui = {'log': [], 'text': {}, 'open': None, 'queue': []}; pc = {'log': []}
FONTPATH = '\\GEOWORKS\\FONT'
PAL = [(0,0,0),(0,0,170),(0,170,0),(0,170,170),(170,0,0),(170,0,170),(170,85,0),(170,170,170),
       (85,85,85),(85,85,255),(85,255,85),(85,255,255),(255,85,85),(255,85,255),(255,255,85),(255,255,255)]
def colour(ax, bx): return (ax & 0xff, bx & 0xff, bx >> 8) if (ax >> 8) == 0x80 else PAL[ax & 15]
PAPER = (595, 842, 36, 36, 36, 36)   # Breite, Höhe, Ränder l o r u

def kernel(n):
    ax, bx, cx, dx = r(UC_X86_REG_AX), r(UC_X86_REG_BX), r(UC_X86_REG_CX), r(UC_X86_REG_DX)
    ds, si, di, bp = r(UC_X86_REG_DS), r(UC_X86_REG_SI), r(UC_X86_REG_DI), r(UC_X86_REG_BP)
    setcf(False)
    if n == 0:
        seg = heap[0]; heap[0] += (ax + 15) // 16 + 1
        mu.mem_write(seg * 16, b'\0' * ax)
        w(UC_X86_REG_BX, seg); w(UC_X86_REG_AX, seg)
    elif n in (2, 6): pass
    elif n == 5: w(UC_X86_REG_AX, bx)
    elif n == 73: state['dirs'].append(state['cwd'])
    elif n == 74: state['cwd'] = state['dirs'].pop()
    elif n == 76:
        if ax == 4: state['cwd'] = FONTPATH
        elif ax == 0: state['cwd'] = '\\GEOWORKS'
        else: setcf(True)
    elif n == 75:
        p = state['cwd']
        mu.mem_write(lin(ds, si), p.encode() + b'\0'); w(UC_X86_REG_BX, 1)
    elif n == 51:
        p = cstr(ds, dx)
        np = norm(p if p.startswith('\\') else state['cwd'] + '\\' + p)
        if os.path.isdir(real(np)): state['cwd'] = np
        else: setcf(True); w(UC_X86_REG_AX, 3)
    elif n == 52:
        name = cstr(ds, dx); p = os.path.join(real(state['cwd']), name.upper())
        if os.path.isfile(p):
            h = next_handle[0]; next_handle[0] += 1
            files[h] = [p, bytearray(open(p, 'rb').read()), 0, False]
            w(UC_X86_REG_AX, h)
        else: setcf(True); w(UC_X86_REG_AX, 2)
    elif n == 53:
        name = cstr(ds, dx); p = os.path.join(real(state['cwd']), name.upper())
        if state.get('readonly'): setcf(True); w(UC_X86_REG_AX, 5); return
        h = next_handle[0]; next_handle[0] += 1
        old = bytearray(open(p,'rb').read()) if (ax >> 8) == 1 and os.path.isfile(p) else bytearray()
        files[h] = [p, old, 0, True]; open(p, 'wb').write(old)
        w(UC_X86_REG_AX, h)
    elif n == 54:
        f = files.pop(bx, None)
        if f and f[3]: open(f[0], 'wb').write(f[1])
    elif n == 56:
        name = cstr(ds, dx); p = os.path.join(real(state['cwd']), name.upper())
        if state.get('inuse'): setcf(True); w(UC_X86_REG_AX, 0x51); return
        if os.path.isfile(p): os.remove(p)
        else: setcf(True); w(UC_X86_REG_AX, 2)
    elif n == 58:
        f = files[bx]; chunk = bytes(f[1][f[2]:f[2] + cx]); f[2] += len(chunk)
        mu.mem_write(lin(ds, dx), chunk)
        if len(chunk) < cx: setcf(True); w(UC_X86_REG_CX, len(chunk))
    elif n == 59:
        f = files[bx]; data = bytes(mu.mem_read(lin(ds, dx), cx))
        f[1][f[2]:f[2] + cx] = data; f[2] += cx
    elif n == 60:
        f = files[bx]; off = (cx << 16) | dx
        if off & 0x80000000: off -= 1 << 32
        base = {0: 0, 1: f[2], 2: len(f[1])}[ax & 0xff]
        f[2] = base + off
        w(UC_X86_REG_AX, f[2] & 0xffff); w(UC_X86_REG_DX, f[2] >> 16)
    elif n == 65:                                   # FileEnum, Block auf dem Stapel
        sp = r(UC_X86_REG_SP); ss = r(UC_X86_REG_SS)
        b = bytes(mu.mem_read(lin(ss, sp + 4), 0x30))
        poff, pseg, disk = struct.unpack_from('<HHH', b, 4)
        boff, bseg, mx = struct.unpack_from('<HHH', b, 0x12)
        skip = struct.unpack_from('<H', b, 0x2a)[0]
        path = norm(cstr(pseg, poff)); rp = real(path)
        if not os.path.isdir(rp): setcf(True); w(UC_X86_REG_AX, 3); state['enum_pop'] = True; return
        names = sorted(os.listdir(rp))
        part = names[skip:skip + mx]
        for i, nm in enumerate(part):
            ent = bytearray(22)
            ent[0] = 0x10 if os.path.isdir(os.path.join(rp, nm)) else 0
            ent[9:9 + len(nm)] = nm.encode()
            mu.mem_write(lin(bseg, boff + 22 * i), bytes(ent))
        w(UC_X86_REG_BX, len(part)); w(UC_X86_REG_DX, max(0, len(names) - skip - len(part)))
        state['enum_pop'] = True
    elif n == 150: assert bx == 3; w(UC_X86_REG_BX, 0x3333)
    elif n == 169:
        if bx == 0x3333:
            ui['log'].append((ax, si))
            if ax == 0x2200: ui['text'][si] = cstr(dx, bp, 600)
            elif ax == 0x4197: ui['open'] = si
            elif ax == 0x419a: ui['open'] = None
            elif ax == 0x6005: pass
            elif ax == 0x4203: ui['fs_path'] = (bp, cstr(cx, dx, 128))
            elif ax == 0x419b: ui['open'] = None
            elif ax == 0x421a: ui['fs_opened'] = cx
            elif ax == 0x4200:                      # aktueller Eintrag der Dateiauswahl
                nm, flags = ui.get('fs_sel', ('', 0x1000))
                if cx: mu.mem_write(lin(cx, dx), (nm.encode() + b'\0' * 36)[:36])
                w(UC_X86_REG_BP, flags)
            elif ax == 0x4202:
                d, pth = ui.get('fs_dir', (1, ''))
                mu.mem_write(lin(cx, dx), (pth.encode() + b'\0' * 104)[:104]); w(UC_X86_REG_BP, d)
            else: raise Exception('UI %x' % ax)
        elif bx == 0x4444:                          # eigene Warteschlange
            ui['queue'].append((ax, cx, dx))
        else:                                       # PrintControl
            pc['log'].append(ax)
            if ax == 0x6016: w(UC_X86_REG_AX, PAPER[2]); w(UC_X86_REG_CX, PAPER[3]); w(UC_X86_REG_DX, PAPER[4]); w(UC_X86_REG_BP, PAPER[5])
            elif ax == 0x6012: w(UC_X86_REG_CX, PAPER[0]); w(UC_X86_REG_DX, PAPER[1])
            elif ax == 0x6009: pass
            elif ax == 0x25a: pc['ops'] = list(ops)
            else: pc['name'] = cstr(cx, dx)
    elif n == 149: w(UC_X86_REG_BX, 0x4444)
    elif n == 326: ops.append(('bitmap', s16(ax) + state['tx'], s16(bx) + state['ty']))
    elif n == 211: w(UC_X86_REG_DI, 0x5151)
    elif n in (212, 446, 447, 489): pass
    elif n == 310: state['tx'], state['ty'] = s16(dx), s16(bx)
    elif n == 330:
        t = bytes(mu.mem_read(lin(ds, si), 400)).split(b'\0')[0] if cx == 0 else bytes(mu.mem_read(lin(ds, si), cx))
        ops.append(('text', s16(ax) + state['tx'], s16(bx) + state['ty'], state['font'], state['size'], state['tcol'], t))
        w(UC_X86_REG_ES, 0x7777)
    elif n == 336: ops.append(('fill', s16(ax) + state['tx'], s16(bx) + state['ty'], s16(cx) + state['tx'], s16(dx) + state['ty'], state['acol']))
    elif n == 316: ops.append(('rect', s16(ax) + state['tx'], s16(bx) + state['ty'], s16(cx) + state['tx'], s16(dx) + state['ty'], state['lcol']))
    elif n == 355: state['acol'] = colour(ax, bx)
    elif n == 346: state['lcol'] = colour(ax, bx)
    elif n == 359: state['tcol'] = colour(ax, bx)
    elif n == 362: state['style'] = ax & 0xff
    elif n == 366: state['size'] = dx; state['font'] = cx; w(UC_X86_REG_ES, 0x7777)
    elif n == 440:
        x0, y0, x1, y1 = state['win']
        w(UC_X86_REG_AX, x0); w(UC_X86_REG_BX, y0); w(UC_X86_REG_CX, x1); w(UC_X86_REG_DX, y1)
    else: raise Exception('Kernel %d nicht nachgebildet' % n)

def hook(uc, address, size, user):
    if address < 0x1000:
        if address in (212,326,310,316,330,336,346,355,359,362,366,440,446,447) and r(UC_X86_REG_DI) not in (0x5151, 0x4444):
            raise Exception('Grafikaufruf %d mit DI=%04x (keine GState)' % (address, r(UC_X86_REG_DI)))
        sp = r(UC_X86_REG_SP); ss = r(UC_X86_REG_SS)
        ip, cs = struct.unpack('<HH', bytes(mu.mem_read(lin(ss, sp), 4)))
        state['enum_pop'] = False
        kernel(address)
        w(UC_X86_REG_SP, sp + 4 + (0x30 if state['enum_pop'] else 0))
        mu.reg_write(UC_X86_REG_CS, cs); mu.reg_write(UC_X86_REG_IP, ip)
mu.hook_add(UC_HOOK_CODE, hook, begin=0, end=0xfff)

def call(msg, **regs):
    off = methods[msg]
    w(UC_X86_REG_SS, SSEG); sp = 0xfff0 - 4
    mu.mem_write(lin(SSEG, sp), struct.pack('<HH', 0, SENT))
    w(UC_X86_REG_SP, sp)
    w(UC_X86_REG_DS, DG); w(UC_X86_REG_ES, DG); w(UC_X86_REG_CS, CS)
    for k, v in regs.items(): w(getattr(sys.modules['unicorn.x86_const'], 'UC_X86_REG_' + k.upper()), v)
    del ops[:]
    state['tx'] = state['ty'] = 0
    mu.emu_start(lin(CS, off), lin(SENT, 0), count=200_000_000)
    assert r(UC_X86_REG_SP) == 0xfff0, 'Stapel %x' % r(UC_X86_REG_SP)
    return r(UC_X86_REG_AX)

def dg(off): return struct.unpack('<H', bytes(mu.mem_read(DG * 16 + off, 2)))[0]
def blk(off): return struct.unpack('<H', bytes(mu.mem_read(dg(0xAC) * 16 + off, 2)))[0]
def blks(off, n=200): return cstr(dg(0xAC), off, n)

def make_alb(path, name):
    """Startblock wie GeoManager: Bytes 9Fh.. = Laufwerk, Pfad, Name"""
    seg = (heap[0] + 0x10) & ~0xf; heap[0] = seg + 0x30
    b = bytearray(0x200)
    struct.pack_into('<H', b, 0x9f, 1)
    b[0xa1:0xa1 + len(path)] = path.encode()
    b[0x109:0x109 + len(name)] = name.encode()
    mu.mem_write(seg * 16, bytes(b))
    return seg

def start(alb=0):
    call(0x0a01, dx=alb, es=DG)
    expose()

def expose():
    call(0x0049, cx=0x500)
def key(cl, ch=0): call(0x007b, cx=(ch << 8) | cl, dx=0)
def click(x, y): call(0x00c3, cx=x, dx=y); call(0x00c3, cx=x, dx=y)
def single(x, y): call(0x00c3, cx=x, dx=y)
def yes(): call(0x0c07); expose()
def no(): ui['open'] = None; expose()            # Nein schließt nur (ESC)
def choose(path, name, disk=1):
    """Dateiauswahl: Doppelklick auf name im Ordner path"""
    assert ui['open'] == 0xB8, 'Dateiauswahl nicht offen'
    ui['fs_dir'] = (disk, path); ui['fs_sel'] = (name, 0x2000)
    call(0x0c09, cx=0x1234, dx=0x5678, bp=0x2000)
    for m, c, d in ui['queue']: call(m, cx=c, dx=d)
    ui['queue'][:] = []
    expose()
def texts(): return [o[6].decode('mac_roman') for o in ops if o[0] == 'text']

# Schriftbilder für das Nachmalen: aus den FNT-Dateien des Testordners
FNTS = {}
def load_fnts(paths):
    for p in paths:
        d = open(p, 'rb').read()
        fid = struct.unpack_from('<H', d, 8)[0]
        pst, pse = struct.unpack_from('<HH', d, 0x21)
        for q in range(pst + 6, pse + 6, 10):
            st, fr, pt, ds, off = struct.unpack_from('<BBHHI', d, q)
            if st == 0: FNTS.setdefault((fid, pt), d[off:off + ds])
def draw_fnt(im, x, y, blk, col, raw):
    first, last = blk[0x28], blk[0x29]
    for c in raw:
        if not first <= c <= last: x += blk[5]; continue
        o, fr, wi, hi, fl = struct.unpack_from('<HBBBB', blk, 0x47 + 8 * (c - first))
        if o >= 0x47 and not fl & 8:
            pw, nr, yo, xo = struct.unpack_from('<BBbb', blk, o); bpr = (pw + 7) // 8
            for rr in range(nr):
                row = blk[o + 4 + rr * bpr:o + 4 + (rr + 1) * bpr]
                for b in range(pw):
                    if row[b // 8] & (0x80 >> (b % 8)):
                        px, py = x + xo + b, y + yo + rr
                        if 0 <= px < im.width and 0 <= py < im.height: im.putpixel((px, py), col)
        x += wi

def picture(path, size=None):
    from PIL import Image, ImageDraw, ImageFont
    W, H = size or (state['win'][2] + 1, state['win'][3] + 1)
    im = Image.new('RGB', (W, H), (255, 255, 255)); d = ImageDraw.Draw(im)
    for o in ops:
        if o[0] == 'fill':
            _, a, b, c, e, col = o
            if c > a and e > b: d.rectangle([a, b, c - 1, e - 1], fill=col)
        elif o[0] == 'rect':
            _, a, b, c, e, col = o; d.rectangle([a, b, c, e], outline=col)
        elif o[0] == 'bitmap':                      # JME-Logo: nur der Platz
            _, a, b = o; d.rectangle([a, b, a + 71, b + 71], outline=(0, 0, 160)); d.text((a + 20, b + 30), 'Logo', fill=(0, 0, 160))
        else:
            _, x, y, fid, size_, col, t = o
            sizes = [s for (f, s) in FNTS if f == fid]
            if sizes:
                best = min(sizes, key=lambda s: abs(s - size_))
                if abs(best - size_) <= 2 or fid == 0x0202:
                    draw_fnt(im, x, y, FNTS[(fid, best)], col, t); continue
            f = ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSerif.ttf', max(6, size_))
            d.text((x, y), t.decode('mac_roman'), fill=col, font=f)
    im.save(path)
