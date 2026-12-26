; SPDX-License-Identifier: Apache-2.0
; Font-Installer: GEOWORKS\FONT finden, vergleichen, kopieren, löschen.

; Leseführung: get_fontdir findet GEOWORKS\FONT, where_is_it klärt
; die Lage der geladenen Datei (darin, gleiche Datei dort, andere
; Fassung, gleiche ID unter anderem Namen, Systemschrift).
; choose_offer entscheidet nach dem Laden, was angeboten wird;
; want_install/want_delete prüfen vor der Frage, do_copy/do_delete
; führen aus. Alle Ordnerwechsel sind in PushDir/PopDir geklammert.
s_fontname: db 'FONT',0

; K_FDIR/K_FDISK = GEOWORKS\FONT. Standardpfad 4 = FONT (so benutzt ihn
; NINFNT.GEO von GeoWorks 1.28); passt das nicht, GEOWORKS + "FONT".
; FONT-Ordner finden: zuerst über den Standardpfad 4, wie es das
; GeoWorks-eigene NINFNT tut, und prüfen, ob der Ordner wirklich
; auf FONT endet. Passt das nicht, über den GeoWorks-Ordner plus
; FONT. Gemerkt werden Laufwerk und kanonischer Pfad, damit der
; Vergleich mit dem Ordner der Datei nicht an Schreibweisen hängt.
get_fontdir:
 KCALL 73                         ; FilePushDir
 mov ax,4
 KCALL 76                         ; FileSetStandardPath FONT
 jc .top
 call cur_to_fdir
 jc .top
 call fdir_is_font
 jnc .pop
.top:
 mov ax,0
 KCALL 76                         ; SP_TOP (GEOWORKS)
 jc .pop
 push ds
 push cs
 pop ds
 xor bx,bx
 mov dx,s_fontname
 KCALL 51                         ; FileSetCurrentPath FONT
 pop ds
 jc .pop
 call cur_to_fdir
.pop:
 KCALL 74                         ; FilePopDir
 ret
cur_to_fdir:
 push ds
 mov ds,[V_BSEG]
 mov si,K_FDIR
 mov byte [si],0
 mov cx,128
 KCALL 75                         ; FileGetCurrentPath -> BX Laufwerk
 pop ds
 jc .r
 mov es,[V_BSEG]
 mov [es:K_FDISK],bx
.r:
 ret
; endet K_FDIR auf "FONT"? -> CF = nein
fdir_is_font:
 mov es,[V_BSEG]
 mov di,K_FDIR
.e:
 cmp byte [es:di],0
 je .f
 inc di
 jmp .e
.f:
 cmp byte [es:di-1],'\'
 jne .g
 dec di
.g:
 sub di,4
 cmp di,K_FDIR
 jb .no
 mov ax,[es:di]
 and ax,0xdfdf
 cmp ax,'FO'
 jne .no
 mov ax,[es:di+2]
 and ax,0xdfdf
 cmp ax,'NT'
 jne .no
 clc
 ret
.no:
 stc
 ret

; Liegt die Datei in FONT? Sonst: gibt es dort denselben Namen (gleiche
; oder andere Fassung) oder dieselbe Font-ID unter anderem Namen?
; (Datei 1 ist offen; der Vergleich holt sich kurz einen 8-KB-Puffer)
; Lage klären: Liegt die Datei selbst in FONT (Laufwerk und Pfad
; gleich), ist sie installiert. Sonst wird in FONT nach demselben
; Namen gesucht und byteweise verglichen (gleiche Datei oder andere
; Fassung) und danach alle .FNT-Dateien nach derselben Font-ID
; durchsucht. Systemschrift wird in jedem Fall geprüft, weil sie
; auch außerhalb von FONT nicht zum Löschen angeboten werden darf.
; Der Vergleichspuffer wird nur für den Vergleich geholt; fehlt der
; Speicher, bleibt K_SAME unbekannt statt falsch gleich zu melden.
where_is_it:
 mov es,[V_BSEG]
 mov word [es:K_INST],0
 mov word [es:K_SAME],0
 mov byte [es:K_IDF],0
 mov ax,[es:K_CDISK]
 cmp ax,[es:K_FDISK]
 jne .other
 mov si,K_CDIR
 mov di,K_FDIR
 call streq_es
 jne .other
 mov word [es:K_INST],1
 call check_system
 ret
.other:
 call check_system
 KCALL 73
 push ds
 mov es,[V_BSEG]
 mov bx,[es:K_FDISK]
 mov ds,[V_BSEG]
 mov dx,K_FDIR
 KCALL 51                         ; FileSetCurrentPath FONT
 pop ds
 jc .pop
 call alloc_cbuf
 jc .noc
 call compare_same                ; gleicher Name?
 call free_cbuf
.noc:
 call scan_ids                    ; gleiche ID?
.pop:
 KCALL 74
 ret

; Systemschriften nicht löschen: Berkeley, Bison, URW Roman, URW Sans,
; URW Mono, LED und alle Druckerschriften (Hersteller F000h)
sys_ids: dw 0x0202,0x0a00,0x1000,0x1200,0x1a00,0x0600,0
; Systemschriften: bekannte IDs und alle Druckerschriften
; (Hersteller F000h) werden nie gelöscht, weil GeoWorks sie zum
; Laufen braucht. Die Liste steht hier fest; eine Schrift mit
; einer dieser IDs gilt als Systemschrift, auch als Kopie.
check_system:
 mov es,[V_BSEG]
 mov word [es:K_SYS],0
 cmp word [es:K_MAKER],0xf000
 je .y
 mov ax,[es:K_ID]
 mov si,sys_ids
.l:
 mov bx,[cs:si]
 or bx,bx
 jz .r
 cmp ax,bx
 je .y
 add si,2
 jmp .l
.y:
 mov word [es:K_SYS],1
.r:
 ret

; im aktuellen Ordner (FONT) K_NAME öffnen und mit Datei 1 vergleichen
; Gleicher Name in FONT: erst die Größe vergleichen, dann beide
; Dateien stückweise in den beiden Pufferhälften byteweise.
; K_SAME steht auf andere Fassung, bis die Gleichheit bewiesen ist;
; jeder Lesefehler oder Unterschied beendet den Vergleich so.
; read_g liest ein Stück und meldet kurzes Lesen am Dateiende
; nicht als Fehler, damit das letzte Stück zählt.
compare_same:
 push ds
 mov ds,[V_BSEG]
 mov dx,K_NAME
 mov al,0x40
 KCALL 52                         ; FileOpen
 pop ds
 jc .r
 mov [V_FH2],ax
 mov es,[V_BSEG]
 mov word [es:K_SAME],2           ; andere Fassung, bis gleich bewiesen
 mov bx,ax
 mov al,2
 xor cx,cx
 xor dx,dx
 KCALL 60                         ; FilePos Ende
 mov es,[V_BSEG]
 cmp ax,[es:K_FSZ]
 jne .close
 cmp dx,[es:K_FSZ+2]
 jne .close
 ; beide an den Anfang
 mov bx,[V_FH1]
 call rewind
 mov bx,[V_FH2]
 call rewind
.chunk:
 ; Datei 1 -> Puffer 0, Datei 2 -> Puffer 16384
 mov bx,[V_FH1]
 xor dx,dx
 call read_g
 jc .close
 mov [V_GX],cx
 mov bx,[V_FH2]
 mov dx,CHUNK
 call read_g
 jc .close
 cmp cx,[V_GX]
 jne .close
 push ds
 push es
 mov ds,[V_CSEG]
 push ds
 pop es
 xor si,si
 mov di,CHUNK
 repe cmpsb
 pop es
 pop ds
 jne .close
 cmp word [V_GX],CHUNK
 je .chunk
 mov es,[V_BSEG]
 mov word [es:K_SAME],1           ; gleiche Datei
.close:
 mov bx,[V_FH2]
 mov al,0
 KCALL 54
.r:
 ret
rewind:
 xor cx,cx
 xor dx,dx
 mov al,0
 KCALL 60
 ret
; BX Datei -> V_CSEG:DX, höchstens CHUNK Bytes -> CX gelesen, CF = Fehler
read_g:
 mov cx,CHUNK
 mov [V_TMP],cx
 push ds
 mov ds,[V_CSEG]
 mov al,0
 KCALL 58                         ; FileRead
 pop ds
 jnc .full
 cmp cx,[V_TMP]
 ja .err
 clc                              ; kurz gelesen (auch 0 am Ende)
 ret
.full:
 mov cx,[V_TMP]
 clc
 ret
.err:
 stc
 ret

; alle *.FNT in FONT (aktueller Ordner): dieselbe Font-ID unter anderem
; Namen? -> Name nach K_IDF
; Gleiche Font-ID unter anderem Namen suchen: FONT wird mit
; FileEnum in Stücken von höchstens MAX_ENT Einträgen durchsucht
; (K_SKIP zählt weiter), nur .FNT-Dateien, der eigene Name aus-
; gelassen. Von jeder Datei werden nur die ersten zwölf Bytes
; gelesen; Kennung und ID darin genügen für den Vergleich.
; Erster Treffer gewinnt und steht in K_IDF für Frage und Anzeige.
; enum_here baut den FileEnum-Block auf dem Stapel; is_fnt prüft
; die Endung ohne Rücksicht auf Groß-/Kleinschreibung, name_ofs
; die Lage des Namens im Eintrag (mit oder ohne führende Null).
scan_ids:
 mov es,[V_BSEG]
 mov word [es:K_SKIP],0
.batch:
 call enum_here
 jc .r
 mov [V_NENT],bx
 mov [V_TMP2],dx                  ; noch mehr?
 xor si,si
.e:
 cmp si,[V_NENT]
 jae .more
 cmp si,MAX_ENT
 jae .more
 push si
 mov es,[V_BSEG]
 mov ax,si
 call name_ofs                    ; AX = Name im Block
 mov bx,ax
 call is_fnt
 jc .skip
 ; derselbe Name? (der wurde schon verglichen)
 push bx
 mov si,bx
 mov di,K_NAME
 call streq_es
 pop bx
 je .skip
 ; Namen merken, Kopf lesen
 mov si,bx
 mov di,K_SCANT
.cp:
 mov al,[es:si]
 mov [es:di],al
 inc si
 inc di
 or al,al
 jnz .cp
 push ds
 mov ds,[V_BSEG]
 mov dx,K_SCANT
 mov al,0x40
 KCALL 52
 pop ds
 jc .skip
 mov [V_FH2],ax
 mov bx,ax
 push ds
 mov ds,[V_BSEG]
 mov dx,K_TXT+100
 mov cx,12
 mov al,0
 KCALL 58
 pop ds
 mov bx,[V_FH2]
 mov al,0
 KCALL 54
 mov es,[V_BSEG]
 cmp word [es:K_TXT+100],'BS'
 jne .skip
 mov ax,[es:K_TXT+108]
 cmp ax,[es:K_ID]
 jne .skip
 mov si,K_SCANT
 mov di,K_IDF
.c2:
 mov al,[es:si]
 mov [es:di],al
 inc si
 inc di
 or al,al
 jnz .c2
 pop si
 jmp .r
.skip:
 pop si
 inc si
 jmp .e
.more:
 cmp word [V_TMP2],0
 je .r
 cmp word [V_NENT],0              ; Schutz: nichts mehr gekommen
 je .r
 cmp word [V_NENT],MAX_ENT
 ja .r
 mov es,[V_BSEG]
 mov ax,[es:K_SKIP]
 add ax,[V_NENT]
 mov [es:K_SKIP],ax
 jmp .batch
.r:
 ret

; FileEnum des aktuellen Ordners (Pfad ".") nach K_ENT
; -> CF Fehler, BX Einträge, DX mehr
enum_here:
 push bp
 sub sp,0x30
 mov bp,sp
 push ss
 pop es
 mov di,sp
 cld
 xor ax,ax
 mov cx,0x18
 rep stosw
 mov byte [bp+0],0xfc             ; alle Dateien
 mov word [bp+1],0x4000
 mov byte [bp+3],0x20
 mov word [bp+4],K_FDIR
 mov ax,[V_BSEG]
 mov [bp+6],ax
 mov es,ax
 mov ax,[es:K_FDISK]
 mov [bp+8],ax
 mov word [bp+0x12],K_ENT
 mov ax,[V_BSEG]
 mov [bp+0x14],ax
 mov word [bp+0x16],MAX_ENT
 mov ax,[es:K_SKIP]
 mov [bp+0x2a],ax
 KCALL 65                         ; FileEnum (nimmt den Block vom Stapel)
 pop bp
 ret

; ES:BX = Dateiname -> CF = nicht "*.FNT"
is_fnt:
 push ax
 push si
 mov si,bx
.l:
 cmp byte [es:si],0
 je .e
 inc si
 jmp .l
.e:
 mov ax,si
 sub ax,bx
 cmp ax,5
 jb .no
 cmp byte [es:si-4],'.'
 jne .no
 mov ax,[es:si-3]
 and ax,0xdfdf
 cmp ax,'FN'
 jne .no
 mov al,[es:si-1]
 and al,0xdf
 cmp al,'T'
 jne .no
 pop si
 pop ax
 clc
 ret
.no:
 pop si
 pop ax
 stc
 ret

; AX = Eintrag, ES = Arbeitsblock -> AX = Lage seines Namens
name_ofs:
 push bx
 push cx
 push dx
 mov cx,ENT_SIZE
 mul cx
 add ax,K_ENT+ENT_NAME
 mov bx,ax
 cmp byte [es:bx],0
 jne .k
 inc ax
.k:
 pop dx
 pop cx
 pop bx
 ret

; ----------------------------------------------------------------------
; was anbieten? (nach dem Laden)
; ----------------------------------------------------------------------
; Nach dem Laden anbieten: In FONT und keine Systemschrift heißt
; Löschen fragen, Systemschrift heißt Hinweis, gleiche Datei schon
; in FONT heißt installiert melden, sonst Kopieren fragen.
; Die Frage wird vorgemerkt (V_ASK ab 100h) und erst nach dem
; Zeichnen gestellt; want_install/want_delete sind dieselben
; Prüfungen für Menü, Knopf und Taste und stellen sofort.
choose_offer:
 mov es,[V_BSEG]
 cmp word [es:K_INST],1
 jne .notin
 cmp word [es:K_SYS],0
 je .del
 mov si,m_sysfont
 mov ax,2
 jmp set_msg
.del:
 mov ax,0x100+Q_DELETE
 mov [V_ASK],ax
 ret
.notin:
 cmp word [es:K_SAME],1
 jne .copy
 mov si,m_already
 mov ax,0
 jmp set_msg
.copy:
 mov ax,0x100+Q_COPY
 mov [V_ASK],ax
 ret

%ifdef ENGLISH
m_sysfont: db 'This is a GeoWorks system font. It stays installed.',0
%else
m_sysfont: db 'Das ist eine Systemschrift von GeoWorks. Sie bleibt installiert.',0
%endif
%ifdef ENGLISH
m_already: db 'This font is already installed: the same file is in GEOWORKS\FONT.',0
%else
m_already: db 'Diese Schrift ist schon installiert: die gleiche Datei liegt in GEOWORKS\FONT.',0
%endif

; ----------------------------------------------------------------------
; Kopieren nach FONT
; ----------------------------------------------------------------------
; Frage stellen (Knopf, Menü, Taste)
want_install:
 mov es,[V_BSEG]
 cmp word [es:K_HAVE],0
 jne .h
 mov si,m_nofont
 mov ax,1
 jmp set_msg
.h:
 cmp word [es:K_INST],1
 jne .n1
 mov si,m_isinst
 mov ax,2
 jmp set_msg
.n1:
 cmp word [es:K_SAME],1
 jne .ask
 mov si,m_already
 mov ax,0
 jmp set_msg
.ask:
 mov word [V_ASK],Q_COPY
 jmp open_ask
%ifdef ENGLISH
m_nofont: db 'Open a font first (File > Open).',0
%else
m_nofont: db 'Zuerst eine Schrift ',0x9a,'ffnen (Datei > ',0x85,'ffnen).',0
%endif
%ifdef ENGLISH
m_isinst: db 'This file is already in GEOWORKS\FONT.',0
%else
m_isinst: db 'Diese Datei liegt schon in GEOWORKS\FONT.',0
%endif

; Kopieren: Quelle im eigenen Ordner öffnen, Ziel in FONT anlegen
; oder kürzen und stückweise schreiben. Gezählt wird, wie viel
; geschrieben wurde; am Ende muss es die Dateigröße sein, sonst
; gilt die Kopie als unvollständig und wird so gemeldet. Jeder
; Fehler schließt die offenen Dateien, stellt den Ordner wieder
; her und meldet mit Fehlercode, statt eine halbe Kopie als Erfolg
; zu zeigen. Nach Erfolg wird die Datei neu geladen, damit Anzeige
; und Lage stimmen; K_COPIED merkt, dass GeoWorks sie erst nach
; einem Neustart kennt, und die Meldung sagt das auch.
do_copy:
 mov es,[V_BSEG]
 cmp word [es:K_HAVE],0
 jne .go
 ret
.go:
 KCALL 73
 ; Quelle
 push ds
 mov bx,[es:K_CDISK]
 mov ds,[V_BSEG]
 mov dx,K_CDIR
 KCALL 51
 pop ds
 jc .esrc
 push ds
 mov ds,[V_BSEG]
 mov dx,K_NAME
 mov al,0x40
 KCALL 52
 pop ds
 jc .esrc
 mov [V_FH1],ax
 ; Ziel in FONT
 push ds
 mov es,[V_BSEG]
 mov bx,[es:K_FDISK]
 mov ds,[V_BSEG]
 mov dx,K_FDIR
 KCALL 51
 pop ds
 jc .edst0
 push ds
 mov ds,[V_BSEG]
 mov dx,K_NAME
 mov ax,0x00c1                    ; anlegen/kürzen, schreiben
 xor cx,cx
 KCALL 53                         ; FileCreate
 pop ds
 jc .edst0
 mov [V_FH2],ax
 call alloc_cbuf
 jnc .cb
 mov ax,8                         ; kein Speicher
 jmp .ewr
.cb:
 mov word [V_ACCL],0              ; geschrieben (dword)
 mov word [V_ACCH],0
.loop:
 mov bx,[V_FH1]
 xor dx,dx
 call read_g
 jc .erd
 jcxz .done
 mov [V_GX],cx
 mov bx,[V_FH2]
 push ds
 mov ds,[V_CSEG]
 xor dx,dx
 mov al,0
 KCALL 59                         ; FileWrite
 pop ds
 jc .ewr
 mov ax,[V_GX]
 add [V_ACCL],ax
 adc word [V_ACCH],0
 cmp word [V_GX],CHUNK
 je .loop
.done:
 call free_cbuf
 mov bx,[V_FH2]
 mov al,0
 KCALL 54
 jc .ewr2
 mov bx,[V_FH1]
 mov al,0
 KCALL 54
 KCALL 74
 ; vollständig?
 mov es,[V_BSEG]
 mov ax,[V_ACCL]
 cmp ax,[es:K_FSZ]
 jne .short
 mov ax,[V_ACCH]
 cmp ax,[es:K_FSZ+2]
 jne .short
 ; neu laden (zeigt dann: gleiche Datei in FONT)
 call reload
 mov es,[V_BSEG]
 mov word [es:K_COPIED],1
 call set_loaded
 mov si,m_copied
 mov ax,0
 call set_msg
 mov word [V_ASK],Q_NONE
 ret
.short:
 mov si,m_short
 mov ax,1
 jmp set_msg
.erd:
 push ax
 mov si,m_eread
 jmp .ecl
.ewr:
 push ax
 mov si,m_ewrite
.ecl:
 call free_cbuf
 mov bx,[V_FH2]
 mov al,0
 KCALL 54
 jmp .ecl2
.ewr2:
 push ax
 mov si,m_ewrite
.ecl2:
 mov bx,[V_FH1]
 mov al,0
 KCALL 54
 KCALL 74
 mov ax,1
 call set_msg
 pop ax
 jmp add_code
.edst0:
 push ax
 mov bx,[V_FH1]
 mov al,0
 KCALL 54
 KCALL 74
 mov si,m_edst
 mov ax,1
 call set_msg
 pop ax
 jmp add_code
.esrc:
 push ax
 KCALL 74
 mov si,m_esrc
 mov ax,1
 call set_msg
 pop ax
 jmp add_code

; dieselbe Datei noch einmal laden (Merker der Sitzung bleiben)
reload:
 mov es,[V_BSEG]
 mov ax,[es:K_CDISK]
 mov [es:K_LDISK],ax
 mov si,K_CDIR
 mov di,K_LPATH
.c:
 mov al,[es:si]
 mov [es:di],al
 inc si
 inc di
 or al,al
 jnz .c
 call load_font
 mov word [V_ASK],Q_NONE
 ret

%ifdef ENGLISH
m_copied: db 'Copied to GEOWORKS\FONT. Restart GeoWorks, then the font is available in all programs.',0
%else
m_copied: db 'Kopiert nach GEOWORKS\FONT. GeoWorks neu starten, dann ist die Schrift in allen Programmen da.',0
%endif
%ifdef ENGLISH
m_short:  db 'The copy is incomplete. Please check the free space on the drive.',0
%else
m_short:  db 'Die Kopie ist unvollst',0x8a,'ndig. Bitte Platz auf dem Laufwerk pr',0x9f,'fen.',0
%endif
%ifdef ENGLISH
m_eread:  db 'Error reading the font file',0
%else
m_eread:  db 'Fehler beim Lesen der Schriftdatei',0
%endif
%ifdef ENGLISH
m_ewrite: db 'Error writing to GEOWORKS\FONT',0
%else
m_ewrite: db 'Fehler beim Schreiben in GEOWORKS\FONT',0
%endif
%ifdef ENGLISH
m_edst:   db 'GEOWORKS\FONT could not be written',0
%else
m_edst:   db 'GEOWORKS\FONT lie',0xa7,' sich nicht beschreiben',0
%endif
%ifdef ENGLISH
m_esrc:   db 'The font file could not be opened again',0
%else
m_esrc:   db 'Die Schriftdatei lie',0xa7,' sich nicht mehr ',0x9a,'ffnen',0
%endif

; ----------------------------------------------------------------------
; Löschen aus FONT
; ----------------------------------------------------------------------
; Löschen: Geprüft wird, ob überhaupt eine Schrift da ist, ob sie
; schon gelöscht wurde, ob sie oder eine gleiche Kopie in FONT
; liegt und ob sie eine Systemschrift ist. Erst dann kommt die
; Frage. do_delete löscht in FONT mit FileDelete und merkt sich
; K_GONE; war es die Kopie einer Datei von anderswo, gilt sie als
; nicht mehr installiert und die Vorschau wechselt zurück auf das
; eigene Zeichnen. Fehler werden mit Code gemeldet, etwa wenn
; GeoWorks die Schrift gerade benutzt.
want_delete:
 mov es,[V_BSEG]
 cmp word [es:K_HAVE],0
 jne .h
 mov si,m_nofont
 mov ax,1
 jmp set_msg
.h:
 cmp word [es:K_GONE],0
 je .h2
 mov si,m_gone
 mov ax,2
 jmp set_msg
.h2:
 cmp word [es:K_INST],1
 je .in
 cmp word [es:K_SAME],1
 je .in
 mov si,m_notin
 mov ax,2
 jmp set_msg
.in:
 cmp word [es:K_SYS],0
 je .ask
 mov si,m_sysfont
 mov ax,1
 jmp set_msg
.ask:
 mov word [V_ASK],Q_DELETE
 jmp open_ask
%ifdef ENGLISH
m_notin: db 'This font is not in GEOWORKS\FONT - there is nothing to delete there.',0
%else
m_notin: db 'Diese Schrift liegt nicht in GEOWORKS\FONT - dort ist nichts zu l',0x9a,'schen.',0
%endif
%ifdef ENGLISH
m_gone:  db 'The font has already been deleted.',0
%else
m_gone:  db 'Die Schrift wurde schon gel',0x9a,'scht.',0
%endif

do_delete:
 mov es,[V_BSEG]
 cmp word [es:K_SYS],0
 je .go
 ret
.go:
 KCALL 73
 push ds
 mov bx,[es:K_FDISK]
 mov ds,[V_BSEG]
 mov dx,K_FDIR
 KCALL 51
 pop ds
 jc .err
 push ds
 mov ds,[V_BSEG]
 mov dx,K_NAME
 KCALL 56                         ; FileDelete (DS:DX), wie NINFNT.GEO
 pop ds
 jc .err
 KCALL 74
 mov es,[V_BSEG]
 mov word [es:K_GONE],1
 cmp word [es:K_INST],1
 je .self
 mov word [es:K_SAME],0           ; die Kopie in FONT ist weg
 mov word [es:K_COPIED],0
 call set_loaded
.self:
 mov si,m_deleted
 mov ax,0
 call set_msg
 mov word [V_ASK],Q_NONE
 ret
.err:
 push ax
 KCALL 74
 mov si,m_edel
 mov ax,1
 call set_msg
 pop ax
 jmp add_code
%ifdef ENGLISH
m_deleted: db 'Deleted. After the next start of GeoWorks the font is no longer in the list.',0
%else
m_deleted: db 'Gel',0x9a,'scht. Nach dem n',0x8a,'chsten Start von GeoWorks ist die Schrift nicht mehr in der Liste.',0
%endif
%ifdef ENGLISH
m_edel:    db 'Deleting failed - maybe GeoWorks is using the font right now',0
%else
m_edel:    db 'L',0x9a,'schen ging nicht - vielleicht benutzt GeoWorks die Schrift gerade',0
%endif

; Puffer 2 * CHUNK zum Kopieren und Vergleichen -> V_CSEG, CF = kein Speicher
; Kopier-/Vergleichspuffer: zwei Stücke zu CHUNK, gesperrt geholt
; und nach Gebrauch freigegeben, damit er nicht dauerhaft Speicher
; belegt. free_cbuf ist auch ohne Puffer gefahrlos aufrufbar,
; was die Fehlerausgänge von do_copy einfach macht.
alloc_cbuf:
 mov ax,2*CHUNK
 mov cx,0x4000                    ; gesperrt
 KCALL 0
 jc .r
 mov [V_CSEG],ax
 mov es,[V_BSEG]
 mov [es:K_CHAN],bx
.r:
 ret
free_cbuf:
 mov es,[V_BSEG]
 mov bx,[es:K_CHAN]
 or bx,bx
 jz .r
 KCALL 2
 mov es,[V_BSEG]
 mov word [es:K_CHAN],0
 mov word [V_CSEG],0
.r:
 ret
