import emu, os, glob
G='/mnt/user-data/uploads/freeGEOS/GEOWORKS'
font=[G+'/FONT/'+f for f in ('BERKELEY.FNT','BISON.FNT','ROMAN.FNT','UNIVERSI.FNT','AERO1202.FNT','LED.FNT')]
emu.fs_reset({'\\GEOWORKS\\FONT':font, '\\GEOWORKS\\ORG_FONT':[G+'/ORG_font/BERKELEY.FNT',G+'/ORG_font/ROMAN.FNT',G+'/FONT/COCACOLA.FNT',G+'/FONT/DINGBATS.FNT']})
emu.load_fnts(font)
alb=emu.make_alb('GEOWORKS\\ORG_FONT','COCACOLA.FNT')
emu.start(alb)
print('mode',emu.dg(0xC0),'ask',emu.dg(0xC6),'dialog',hex(emu.ui['open'] or 0))
print(emu.ui['text'].get(0xAE))
print(emu.texts()[:30])
emu.picture('/tmp/p1.png')
