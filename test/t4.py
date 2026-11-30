import emu, struct
from unicorn import *
from unicorn.x86_const import *
G='/mnt/user-data/uploads/freeGEOS/GEOWORKS'
import os
allf=[G+'/FONT/'+f for f in ('BERKELEY.FNT','BISON.FNT','ROMAN.FNT','UNIVERSI.FNT','AERO1202.FNT','LED.FNT','DINGBATS.FNT','HEBREW.FNT','COCACOLA.FNT','PR_SERIF.FNT')]
emu.fs_reset({'\\GEOWORKS\\FONT':allf})
blocks=[]
orig=emu.kernel
def k(n):
    ax=emu.r(UC_X86_REG_AX)
    orig(n)
    if n==0: blocks.append((emu.r(UC_X86_REG_AX)*16, ax))
emu.kernel=k
bad=[]
def wr(uc,acc,addr,size,val,ud):
    if addr<0x1000 and addr>=0x400: return
    ok = (emu.DG*16<=addr<emu.DG*16+0x100) or (emu.SSEG*16<=addr<emu.SSEG*16+0x10000) or (emu.CS*16<=addr<emu.CS*16+0x10000)
    ok = ok or any(b<=addr<b+s for b,s in blocks)
    if not ok and len(bad)<20: bad.append((hex(addr),hex(uc.reg_read(UC_X86_REG_CS)),hex(uc.reg_read(UC_X86_REG_IP))))
emu.mu.hook_add(UC_HOOK_MEM_WRITE, wr)
emu.start(0)
names=[emu.blks(6000+16*i,16) for i in range(emu.dg(0xD8))]
for nm in names[1:]:
    emu.call(0x0c00)
    names=[emu.blks(6000+16*i,16) for i in range(emu.dg(0xD8))]
    emu.click(30,44+16*names.index(nm)+4)
    if bad: print(nm,bad); break
print('ok' if not bad else 'FEHLER', 'maxSP?')
mins=[0xffff]
def cod(uc,a,s,u):
    sp=uc.reg_read(UC_X86_REG_SP)
    if uc.reg_read(UC_X86_REG_SS)==emu.SSEG and sp<mins[0]: mins[0]=sp
emu.mu.hook_add(UC_HOOK_CODE, cod)
emu.call(0x0c00); names=[emu.blks(6000+16*i,16) for i in range(emu.dg(0xD8))]
emu.click(30,44+16*names.index('AERO1202.FNT')+4); emu.expose()
print('Stapel benutzt', 0xfff0-mins[0])
