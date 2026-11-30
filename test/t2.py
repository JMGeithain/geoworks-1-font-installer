import emu, sys
G='/mnt/user-data/uploads/freeGEOS/GEOWORKS'
font=[G+'/FONT/'+f for f in ('BERKELEY.FNT','BISON.FNT','ROMAN.FNT','UNIVERSI.FNT','AERO1202.FNT','LED.FNT')]
emu.fs_reset({'\\GEOWORKS\\FONT':font, '\\GEOWORKS\\ORG_FONT':[G+'/ORG_font/BERKELEY.FNT',G+'/ORG_font/ROMAN.FNT',G+'/ORG_font/UNIVERSI.FNT',G+'/FONT/COCACOLA.FNT',G+'/FONT/DINGBATS.FNT','/home/claude/eur/SANS.FNT']})
emu.load_fnts(font+[G+'/ORG_font/BERKELEY.FNT'])
which=sys.argv[1]; d,n=which.rsplit('\\',1)
emu.start(emu.make_alb(d,n))
print('ask',emu.dg(0xC6),'dialog',hex(emu.ui['open'] or 0), 'loaded',emu.dg(0xF4),'psz',emu.dg(0xF6))
print(repr(emu.ui['text'].get(0xAE)) if emu.ui['open'] else '')
t=emu.texts(); print(t[:24])
emu.picture('/tmp/%s.png'%sys.argv[2])
