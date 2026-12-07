import emu, os
G='/mnt/user-data/uploads/freeGEOS/GEOWORKS'
font=[G+'/FONT/'+f for f in ('BERKELEY.FNT','BISON.FNT','ROMAN.FNT','UNIVERSI.FNT','LED.FNT')]
org=[G+'/ORG_font/ROMAN.FNT',G+'/FONT/COCACOLA.FNT',G+'/FONT/AERO1202.FNT','/home/claude/eur/SANS.FNT']
emu.fs_reset({'\\GEOWORKS\\FONT':font,'\\NEU':org})
emu.load_fnts(font)
FD=emu.real('\\GEOWORKS\\FONT')
def st(): print('  ask',emu.dg(0xC6),'dlg',hex(emu.ui['open'] or 0),'loaded',emu.dg(0xF4),'msg:',emu.blks(800))
print('1) ohne Datei -> Dateiauswahl in FONT'); emu.start(0); st(); print('  Pfad gesetzt:',emu.ui.get('fs_path')); print('  ',emu.texts()[:4]); emu.picture('/tmp/empty.png')
print('2) UNIVERSI waehlen'); emu.choose('\\GEOWORKS\\FONT','UNIVERSI.FNT'); st()
print('  Frage:',repr(emu.ui['text'].get(0x96)))
emu.state['inuse']=True; emu.yes(); st(); emu.state['inuse']=False
emu.call(0x0c03); st(); print('  Frage:',repr(emu.ui['text'].get(0x96))); emu.yes(); st(); print('  noch da?',os.path.exists(FD+'/UNIVERSI.FNT'))
print('3) Systemschrift loeschen?'); emu.call(0x0c00); print('  Pfad:',emu.ui.get('fs_path')); emu.choose('\\GEOWORKS\\FONT','ROMAN.FNT'); st(); emu.call(0x0c03); st()
print('4) NEU\\COCACOLA kopieren'); emu.call(0x0c00); emu.choose('\\NEU','COCACOLA.FNT'); st(); print('  Frage:',repr(emu.ui['text'].get(0x96))); emu.yes(); st()
print('  kopiert gleich?', open(FD+'/COCACOLA.FNT','rb').read()==open(G+'/FONT/COCACOLA.FNT','rb').read())
print('  ', emu.texts()[:5]); emu.picture('/tmp/copied.png')
print('5) Kopie wieder loeschen'); emu.call(0x0c03); st(); emu.yes(); st(); print('  noch da?',os.path.exists(FD+'/COCACOLA.FNT'))
print('6) ORG ROMAN (andere Fassung)'); emu.call(0x0c00); print('  Pfad:',emu.ui.get('fs_path')); emu.choose('\\NEU','ROMAN.FNT'); st(); print('  ',repr(emu.ui['text'].get(0x96))); emu.no(); print('  ',emu.texts()[:22]); emu.picture('/tmp/orgroman.png')
print('7) SANS'); emu.call(0x0c00); emu.choose('\\NEU','SANS.FNT'); st(); emu.no(); print('  ',emu.texts()[4:22])
print('8) Drucken'); emu.call(0x0259, cx=0x5555, dx=0x22, bp=0x1234); print('  Name',emu.pc.get('name'))
emu.call(0x0c02, cx=0x5555, dx=0x22, bp=0x4444); print('  pc',[hex(x) for x in emu.pc['log']]); emu.ops[:]=emu.pc['ops']; emu.picture('/tmp/print_sans.png',(595,842)); st()
print('9) Knopf Oeffnen auf Ordner'); emu.call(0x0c00); emu.ui['fs_sel']=('NEU',0x4000); emu.call(0x0c09,cx=0x3333,dx=0xC8); print('  0x421a cx=',hex(emu.ui.get('fs_opened',0)),'dlg',hex(emu.ui['open'] or 0))
print('10) Info'); emu.call(0x0c05); print('  offen',hex(emu.ui['open'] or 0),'V_INFO',emu.dg(0xD4))
w0=emu.state['win']; emu.state['win']=(0,0,260,258); emu.call(0x0049, cx=0x600); emu.state['win']=w0; print('  ',[o for o in emu.ops if o[0]!='text'][:6]); print('  ',emu.texts())
emu.picture('/tmp/info.png',(260,258))
emu.key(0x1b); print('  ESC -> offen',hex(emu.ui['open'] or 0),'V_INFO',emu.dg(0xD4))
