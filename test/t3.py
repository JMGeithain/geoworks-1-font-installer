import emu, os
G='/mnt/user-data/uploads/freeGEOS/GEOWORKS'
font=[G+'/FONT/'+f for f in ('BERKELEY.FNT','BISON.FNT','ROMAN.FNT','UNIVERSI.FNT','LED.FNT')]
org=[G+'/ORG_font/ROMAN.FNT',G+'/FONT/COCACOLA.FNT',G+'/FONT/AERO1202.FNT','/home/claude/eur/SANS.FNT']
emu.fs_reset({'\\GEOWORKS\\FONT':font,'\\NEU':org})
emu.load_fnts(font)
FD=emu.real('\\GEOWORKS\\FONT')
def st(): print('  ask',emu.dg(0xC6),'dlg',hex(emu.ui['open'] or 0),'loaded',emu.dg(0xF4),'msg:',emu.blks(800))
print('1) ohne Datei -> Liste FONT'); emu.start(0); print('  mode',emu.dg(0xC0),'rows',emu.dg(0xD8), [t for t in emu.texts()][:8]); emu.picture('/tmp/list.png')
print('2) Taste Ende, Klick auf UNIVERSI'); 
names=[emu.blks(6000+16*i,16) for i in range(emu.dg(0xD8))]; print('  ',names)
i=names.index('UNIVERSI.FNT'); emu.click(30, 44+16*i+4); emu.expose(); st()
print('  Frage:',repr(emu.ui['text'].get(0xAE)))
emu.state['inuse']=True; emu.yes(); st(); emu.state['inuse']=False
emu.call(0x0c03); st(); print('  Frage:',repr(emu.ui['text'].get(0xAE))); emu.yes(); st(); print('  noch da?',os.path.exists(FD+'/UNIVERSI.FNT'))
print('3) Systemschrift löschen?'); emu.call(0x0c00); names=[emu.blks(6000+16*i,16) for i in range(emu.dg(0xD8))]
emu.click(30,44+16*names.index('ROMAN.FNT')+4); emu.expose(); st(); emu.call(0x0c03); st()
print('4) NEU\\COCACOLA kopieren'); emu.call(0x0c00); key=emu.key
emu.key(0x08); emu.key(0x08); names=[emu.blks(6000+16*i,16) for i in range(emu.dg(0xD8))]; print('  ',names)
emu.click(30,44+16*names.index('[NEU]')+4); names=[emu.blks(6000+16*i,16) for i in range(emu.dg(0xD8))]; print('  ',names)
emu.click(30,44+16*names.index('COCACOLA.FNT')+4); emu.expose(); st(); emu.yes(); st()
print('  kopiert gleich?', open(FD+'/COCACOLA.FNT','rb').read()==open(G+'/FONT/COCACOLA.FNT','rb').read())
print('  ', emu.texts()[:5]); emu.picture('/tmp/copied.png')
print('5) Kopie wieder löschen'); emu.call(0x0c03); st(); emu.yes(); st(); print('  noch da?',os.path.exists(FD+'/COCACOLA.FNT'))
print('6) ORG ROMAN (andere Fassung)'); emu.call(0x0c00); names=[emu.blks(6000+16*i,16) for i in range(emu.dg(0xD8))]
emu.click(30,44+16*names.index('ROMAN.FNT')+4); emu.expose(); st(); print('  ',repr(emu.ui['text'].get(0xAE))); emu.no(); print('  ',emu.texts()[:22]); emu.picture('/tmp/orgroman.png')
print('7) SANS (Euro-Umriss), ID wie in FONT? nein'); emu.call(0x0c00); names=[emu.blks(6000+16*i,16) for i in range(emu.dg(0xD8))]
emu.click(30,44+16*names.index('SANS.FNT')+4); emu.expose(); st(); emu.no(); print('  ',emu.texts()[4:22])
print('8) Drucken'); emu.call(0x0259, cx=0x5555, dx=0x22, bp=0x1234); print('  Name',emu.pc.get('name'))
emu.call(0x0c02, cx=0x5555, dx=0x22, bp=0x4444); print('  pc',[hex(x) for x in emu.pc['log']]); emu.ops[:]=emu.pc['ops']; emu.picture('/tmp/print_sans.png',(595,842)); st()

print('9) Druck Berkeley installiert')
emu.call(0x0c00); emu.key(0x08); names=[emu.blks(6000+16*i,16) for i in range(emu.dg(0xD8))]
emu.click(30,44+16*names.index('[GEOWORKS]')+4); names=[emu.blks(6000+16*i,16) for i in range(emu.dg(0xD8))]
emu.click(30,44+16*names.index('[FONT]')+4); names=[emu.blks(6000+16*i,16) for i in range(emu.dg(0xD8))]
emu.click(30,44+16*names.index('ROMAN.FNT')+4); emu.expose(); st()
emu.call(0x0c02, cx=0x5555, dx=0x22, bp=0x4444); emu.ops[:]=emu.pc['ops']; emu.picture('/tmp/print_roman.png',(595,842))
