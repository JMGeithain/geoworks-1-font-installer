; SPDX-License-Identifier: Apache-2.0
; Font-Installer: Zeichnen (DI = GState). Grundhilfen aus GeoZeit.

; Leseführung: Grundhilfen für Farben, Flächen, Berkeley-Text und
; Umbruch, dann die Seite (paint), Kopf mit allen Angaben
; (draw_info) und darunter Zeichenprüfung und Alphabet. Die
; Schriftprobe selbst steht in glyph.inc. DI ist überall der
; GState und bleibt erhalten; V_CY ist die laufende Schreibzeile,
; V_PW die Breite (Fenster oder Papier), V_GXR die rechte Grenze.
area_rgb:                         ; AL,BL,BH = rot, grün, blau
 push di
 mov ah,0x80
 KCALL 355                        ; GrSetAreaColor
 pop di
 ret
text_rgb:
 push di
 mov ah,0x80
 KCALL 359                        ; GrSetTextColor
 pop di
 ret
line_rgb:
 push di
 mov ah,0x80
 KCALL 346                        ; GrSetLineColor
 pop di
 ret
; Fläche und Rahmen über den Kernel; die Farbe wurde vorher mit
; area_rgb/line_rgb als RGB gesetzt (AH 80h heißt RGB-Werte in
; AL, BL, BH statt Farbnummer).
fill:                             ; AX,BX,CX,DX = links,oben,rechts,unten
 push di
 KCALL 336                        ; GrFillRect
 pop di
 ret
frame:
 push di
 KCALL 316                        ; GrDrawRect
 pop di
 ret

; AX = Größe (Berkeley 9, 10, 12, 14, 18), BL = Stil
; Berkeley in der gewünschten Größe setzen und die passende
; Breitabelle wählen, damit char_w und Umbruch ohne Kernelmessung
; rechnen können. set_ffont setzt dagegen die Schrift der Datei
; über ihre Font-ID; das geht nur, wenn GeoWorks sie schon kennt.
; char_w gibt die Breite eines Zeichens; Steuerzeichen zählen null.
set_font:
 push es
 push di
 push bx
 mov [V_SIZE],ax
 mov bx,bw9
 cmp ax,10
 jb .t
 mov bx,bw10
 cmp ax,12
 jb .t
 mov bx,bw12
 cmp ax,14
 jb .t
 mov bx,bw14
 cmp ax,18
 jb .t
 mov bx,bw18
.t:
 mov [V_WTAB],bx
 mov dx,ax
 mov cx,FONT_ID
 xor ah,ah
 KCALL 366                        ; GrSetFont
 pop bx
 pop di
 push di
 mov al,bl
 mov ah,0xff
 KCALL 362                        ; GrSetTextStyle
 pop di
 pop es
 ret

; Schrift der Datei: DX = Punkt
set_ffont:
 push es
 push di
 mov es,[V_BSEG]
 mov cx,[es:K_ID]
 xor ah,ah
 KCALL 366
 pop di
 push di
 xor al,al
 mov ah,0xff
 KCALL 362
 pop di
 pop es
 ret

; AL = Zeichen -> AX = Breite in Punkten (Berkeley-Tabelle)
char_w:
 push bx
 mov bl,al
 xor bh,bh
 sub bx,0x20
 jb .z
 add bx,[V_WTAB]
 mov al,[cs:bx]
 xor ah,ah
 pop bx
 ret
.z:
 xor ax,ax
 pop bx
 ret

; CS:SI an AX,BX -> V_TMP = Breite
; Text zeichnen und zugleich seine Breite in V_TMP merken, für
; Anschlüsse an derselben Zeile. text_cs liest aus dem Codesegment,
; text_es aus dem Arbeitsblock, text_n eine feste Zeichenzahl
; (für umgebrochene Zeilen ohne Abschlussnull an der Bruchstelle).
text_cs:
 push ax
 push bx
 push si
 xor dx,dx
.w:
 mov al,[cs:si]
 or al,al
 jz .we
 call char_w
 add dx,ax
 inc si
 jmp .w
.we:
 mov [V_TMP],dx
 pop si
 pop bx
 pop ax
 push es
 push si
 push ds
 push cs
 pop ds
 push di
 xor cx,cx
 KCALL 330                        ; GrDrawText
 pop di
 pop ds
 pop si
 pop es
 ret

; ES:SI an AX,BX -> V_TMP = Breite
text_es:
 push ax
 push bx
 push si
 xor dx,dx
.w:
 mov al,[es:si]
 or al,al
 jz .we
 call char_w
 add dx,ax
 inc si
 jmp .w
.we:
 mov [V_TMP],dx
 pop si
 pop bx
 pop ax
 push es
 push si
 push ds
 push es
 pop ds
 push di
 xor cx,cx
 KCALL 330
 pop di
 pop ds
 pop si
 pop es
 ret

; ES:SI, CX Zeichen an AX,BX
text_n:
 push es
 push si
 push ds
 push es
 pop ds
 push di
 KCALL 330
 pop di
 pop ds
 pop si
 pop es
 ret

; ES:SI umbrechen zwischen AX und V_GXR ab Zeile BX, Zeilenhöhe V_LH
; -> BX = nächste Zeile
; Umbruch: Wörter werden bis zur rechten Grenze gesammelt und an
; der letzten Lücke umgebrochen. Ein Wort, das allein zu lang ist,
; wird hart getrennt, damit es nicht über den Rand läuft; führende
; Leerzeichen einer Zeile fallen weg. Rückgabe ist die nächste
; Schreibzeile. Benutzt für Lage, Meldung und Hinweise.
draw_wrapped:
 mov [V_GX],ax
 mov [V_CY],bx
.line:
 cmp byte [es:si],0
 je .done
 cmp byte [es:si],' '
 jne .ls
 inc si
 jmp .line
.ls:
 mov bx,si                        ; Lauf
 xor dx,dx                        ; Breite
 xor cx,cx                        ; letzte Lücke (0 = keine)
.scan:
 mov al,[es:bx]
 or al,al
 jz .end
 cmp al,' '
 jne .ns
 mov cx,bx
.ns:
 call char_w
 add dx,ax
 mov ax,[V_GX]
 add ax,dx
 cmp ax,[V_GXR]
 jle .fits
 jcxz .hard
 mov bx,cx                        ; an der Lücke umbrechen
 jmp .emit
.hard:
 cmp bx,si
 jne .emit
 inc bx
 jmp .emit
.fits:
 inc bx
 jmp .scan
.end:
.emit:
 mov cx,bx
 sub cx,si
 push bx
 mov ax,[V_GX]
 mov bx,[V_CY]
 call text_n
 mov ax,[V_LH]
 add [V_CY],ax
 pop si
 jmp .line
.done:
 mov bx,[V_CY]
 ret

; ======================================================================
; Seite
; ======================================================================
; Seite zeichnen: Hintergrund, dann entweder Titel und Hinweis
; ohne geladene Schrift oder paint_font mit Kopf, Vorschau-Feld
; und Meldung unten. Ohne Arbeitsblock wird nichts gezeichnet.
; paint_font setzt die Bildschirmgrenzen (V_PW, V_PRN null, untere
; Vorschau-Grenze über der Meldungszeile) und ruft draw_info und
; draw_preview; dieselben Routinen laufen beim Drucken mit
; Papiergrenzen. Die Meldung unten ist farbig nach K_MSGC und
; wird umgebrochen, damit lange Hinweise ganz lesbar sind.
paint:
 cmp word [V_BSEG],0
 jne .ok
 ret
.ok:
 AREA_RGB C_BG
 xor ax,ax
 xor bx,bx
 mov cx,[V_FW]
 mov dx,[V_FH]
 call fill
 mov es,[V_BSEG]
 cmp word [es:K_HAVE],0
 jne paint_font
 ; noch nichts geladen
 TEXT_RGB C_HEAD
 mov ax,18
 xor bl,bl
 call set_font
 mov si,s_title
 mov ax,PAD
 mov bx,PAD
 call text_cs
 TEXT_RGB C_TEXT
 mov ax,12
 xor bl,bl
 call set_font
 mov si,s_empty
 mov ax,PAD
 mov bx,PAD+34
 call text_cs
 jmp paint_msg_bottom

%ifdef ENGLISH
s_title: db 'Font Installer',0
%else
s_title: db 'Font-Installer',0
%endif
%ifdef ENGLISH
s_empty: db 'File > Open',0xc9,' selects a font file (*.FNT).',0
%else
s_empty: db 'Datei > ',0x85,'ffnen',0xc9,' w',0x8a,'hlt eine Schriftdatei (*.FNT).',0
%endif

paint_font:
 TRACE 'paint_font'
 mov ax,[V_FW]
 mov [V_PW],ax
 mov word [V_PRN],0
 mov word [V_CY],PAD-4
 call draw_info
 TRACE 'info fertig'
 ; Vorschau-Feld
 mov ax,[V_CY]
 add ax,8
 mov [V_TMP2],ax
 AREA_RGB C_PANEL
 mov ax,PAD-4
 mov bx,[V_TMP2]
 mov cx,[V_FW]
 sub cx,PAD-4
 mov dx,[V_FH]
 sub dx,40
 call fill
 LINE_RGB C_LINE
 mov ax,PAD-4
 mov bx,[V_TMP2]
 mov cx,[V_FW]
 sub cx,PAD-4
 mov dx,[V_FH]
 sub dx,40
 call frame
 mov ax,[V_TMP2]
 add ax,8
 mov [V_CY],ax
 mov ax,[V_FH]
 sub ax,44
 mov [V_GY],ax                    ; untere Grenze der Vorschau
 call draw_preview
 TRACE 'preview fertig'
 jmp paint_msg_bottom

; Meldung unten (zweizeilig)
paint_msg_bottom:
 mov es,[V_BSEG]
 cmp byte [es:K_MSG],0
 je .r
 mov ax,[es:K_MSGC]
 cmp ax,1
 je .red
 cmp ax,2
 je .blue
 TEXT_RGB C_OK
 jmp .t
.red:
 TEXT_RGB C_BAD
 jmp .t
.blue:
 TEXT_RGB C_HEAD
.t:
 mov ax,10
 xor bl,bl
 call set_font
 mov word [V_LH],13
 mov ax,[V_FW]
 sub ax,PAD
 mov [V_GXR],ax
 mov es,[V_BSEG]
 mov si,K_MSG
 mov ax,PAD
 mov bx,[V_FH]
 sub bx,34
 call draw_wrapped
.r:
 ret

; ----------------------------------------------------------------------
; Kopf mit allen Angaben ab V_CY (Bildschirm und Papier), Breite V_PW
; ----------------------------------------------------------------------
; Kopf der Seite und des Probeblatts: Schriftname groß, Datei mit
; Pfad und Größe, Art mit Font-ID und Größen, Lage farbig
; (grün installiert, orange nicht oder andere Fassung, rot
; gelöscht) und darunter Zeichenprüfung und Alphabet.
; Die Zeilen werden erst in K_TXT gebaut (info_file, info_kind,
; info_where) und dann gezeichnet; so teilen sich Bildschirm und
; Papier denselben Text. cat_es_lim begrenzt den Pfad, damit eine
; lange Angabe den Puffer nicht sprengt.
draw_info:
 TEXT_RGB C_HEAD
 mov ax,18
 xor bl,bl
 call set_font
 mov es,[V_BSEG]
 mov si,K_FACE
 mov ax,PAD
 mov bx,[V_CY]
 call text_es
 TRACE 'name'
 add word [V_CY],26
 ; Datei
 push di
 call info_file
 pop di
 TRACE 'info_file'
 TEXT_RGB C_TEXT
 mov ax,10
 xor bl,bl
 call set_font
 mov es,[V_BSEG]
 mov si,K_TXT
 mov ax,PAD
 mov bx,[V_CY]
 TRACE 'vor zeile 2'
 call text_es
 add word [V_CY],15
 ; Art
 push di
 call info_kind
 pop di
 TRACE 'info_kind'
 mov es,[V_BSEG]
 mov si,K_TXT
 mov ax,PAD
 mov bx,[V_CY]
 call text_es
 add word [V_CY],17
 ; Lage
 push di
 call info_where                  ; K_TXT, AX = Farbe
 pop di
 TRACE 'info_where'
 cmp ax,1
 je .red
 cmp ax,2
 je .orange
 TEXT_RGB C_OK
 jmp .w
.red:
 TEXT_RGB C_BAD
 jmp .w
.orange:
 TEXT_RGB C_WARN
.w:
 mov ax,12
 xor bl,bl
 call set_font
 mov word [V_LH],15
 mov ax,[V_PW]
 sub ax,PAD
 mov [V_GXR],ax
 mov es,[V_BSEG]
 mov si,K_TXT
 mov ax,PAD
 mov bx,[V_CY]
 call draw_wrapped
 mov [V_CY],bx
 add word [V_CY],4
 ; Zeichenprüfung
 call draw_checks
 call draw_abc
 TRACE 'checks'
 ret

; "Datei: C:\...\NAME.FNT  ·  26.521 Bytes" -> K_TXT
info_file:
 mov es,[V_BSEG]
 mov di,K_TXT
 mov si,s_file
 call copy_cs
 mov si,K_CDIR
 call cat_es_lim
 cmp byte [es:di-1],'\'
 je .n
 mov al,'\'
 stosb
.n:
 mov si,K_NAME
 call cat_es_lim
 mov si,s_dot
 call copy_cs
 mov ax,[es:K_FSZ]
 mov dx,[es:K_FSZ+2]
 call put_n32
 mov si,s_bytes
 call copy_cs
 mov byte [es:di],0
 ret
; ES:SI anhängen, höchstens bis K_TXT+180
cat_es_lim:
 mov al,[es:si]
 or al,al
 jz .d
 cmp di,K_TXT+180
 jae .d
 mov [es:di],al
 inc si
 inc di
 jmp cat_es_lim
.d:
 ret
%ifdef ENGLISH
s_file:  db 'File: ',0
%else
s_file:  db 'Datei: ',0
%endif
s_dot:   db '   ',0xe1,'   ',0
%ifdef ENGLISH
s_bytes: db ' bytes',0
%else
s_bytes: db ' Bytes',0
%endif

; "Font-ID 0202h  ·  Bitmap-Schrift: 9, 10, 12 Punkt" -> K_TXT
; Art der Schrift: Druckerschrift, Umriss mit oder ohne Bitmaps
; oder reine Bitmap-Schrift, dazu die Punktgrößen aufsteigend und
; ohne Doppel (list_sizes sucht immer die nächstgrößere). Welche
; Stile in der Liste stehen, entscheidet list_sizes selbst; hier
; steht nur die Beschriftung davor.
info_kind:
 mov es,[V_BSEG]
 mov di,K_TXT
 mov si,s_fid
 call copy_cs
 mov ax,[es:K_ID]
 call put_hex4
 mov al,'h'
 stosb
 mov si,s_dot
 call copy_cs
 cmp word [es:K_MAKER],0xf000
 jne .nprn
 mov si,s_prn
 call copy_cs
 jmp .sizes
.nprn:
 cmp word [es:K_NOUT],0
 je .bmp
 mov si,s_outl
 call copy_cs
 cmp word [es:K_NSZ],0
 je .end
 mov si,s_plus
 call copy_cs
 jmp .sizes
.bmp:
 mov si,s_bmp
 call copy_cs
.sizes:
 ; Größen mit Stil 0 (oder alle), jede nur einmal, aufsteigend
 call list_sizes
 mov si,s_pt
 call copy_cs
.end:
 mov byte [es:di],0
 ret
%ifdef ENGLISH
s_fid:  db 'Font ID ',0
%else
s_fid:  db 'Font-ID ',0
%endif
%ifdef ENGLISH
s_prn:  db 'Printer font: ',0
%else
s_prn:  db 'Druckerschrift: ',0
%endif
%ifdef ENGLISH
s_outl: db 'Outline (Nimbus), any size',0
%else
s_outl: db 'Outline (Nimbus), jede Gr',0x9a,0xa7,'e',0
%endif
%ifdef ENGLISH
s_plus: db ', plus bitmaps: ',0
%else
s_plus: db ', dazu Bitmaps: ',0
%endif
%ifdef ENGLISH
s_bmp:  db 'Bitmap font: ',0
%else
s_bmp:  db 'Bitmap-Schrift: ',0
%endif
%ifdef ENGLISH
s_pt:   db ' point',0
%else
s_pt:   db ' Punkt',0
%endif

; Punktgrößen aufsteigend ohne Doppel an ES:DI
list_sizes:
 xor dx,dx                        ; zuletzt ausgegeben
 mov word [V_GX],0                ; schon eine?
.next:
 mov bx,0xffff                    ; kleinste > DX
 xor si,si
.l:
 cmp si,[es:K_NSZ]
 jae .got
 push dx
 mov ax,10
 mul si
 pop dx
 push si
 mov si,ax
 mov ax,[es:K_SZ+si+SZ_PT]
 pop si
 cmp ax,dx
 jbe .n
 cmp ax,bx
 jae .n
 mov bx,ax
.n:
 inc si
 jmp .l
.got:
 cmp bx,0xffff
 je .r
 cmp word [V_GX],0
 je .first
 mov al,','
 stosb
 mov al,' '
 stosb
.first:
 mov word [V_GX],1
 mov ax,bx
 call put_num
 mov dx,bx
 jmp .next
.r:
 ret

; Lage in Worten und Farbe: installiert, Systemschrift, gelöscht,
; gleiche Datei in FONT, eben kopiert, nicht installiert, andere
; Fassung dort oder Font-ID schon belegt. Diese Zeile ist die
; Zusammenfassung von where_is_it für den Benutzer; die Einzel-
; ergebnisse stehen in K_INST, K_SAME, K_IDF, K_SYS und K_GONE.
; Lage -> K_TXT, AX = Farbe (0 grün, 1 rot, 2 orange)
info_where:
 mov es,[V_BSEG]
 mov di,K_TXT
 cmp word [es:K_INST],1
 jne .ni
 cmp word [es:K_GONE],0
 jne .gone
 mov si,s_w_inst
 call copy_cs
 cmp word [es:K_SYS],0
 je .g
 mov si,s_w_sys
 call copy_cs
.g:
 mov byte [es:di],0
 xor ax,ax
 ret
.gone:
 mov si,s_w_gone
 call copy_cs
 mov byte [es:di],0
 mov ax,1
 ret
.ni:
 cmp word [es:K_SAME],1
 jne .ns
 mov si,s_w_same
 call copy_cs
 cmp word [es:K_COPIED],0
 je .g
 mov si,s_w_new
 call copy_cs
 jmp .g
.ns:
 cmp word [es:K_GONE],0
 jne .gone
 mov si,s_w_not
 call copy_cs
 cmp word [es:K_SAME],2
 jne .id
 mov si,s_w_other
 call copy_cs
 mov si,K_NAME
 call cat_es_lim
 mov si,s_w_other2
 call copy_cs
.id:
 cmp byte [es:K_IDF],0
 je .o
 mov si,s_w_id
 call copy_cs
 mov si,K_IDF
 call cat_es_lim
.o:
 mov byte [es:di],0
 mov ax,2
 ret
%ifdef ENGLISH
s_w_inst:   db 'Installed ',0xd0,' it is in GEOWORKS\FONT',0
%else
s_w_inst:   db 'Installiert ',0xd0,' liegt in GEOWORKS\FONT',0
%endif
%ifdef ENGLISH
s_w_sys:    db ' (system font, will not be deleted)',0
%else
s_w_sys:    db ' (Systemschrift, wird nicht gel',0x9a,'scht)',0
%endif
%ifdef ENGLISH
s_w_gone:   db 'Deleted ',0xd0,' gone after the next start of GeoWorks',0
%else
s_w_gone:   db 'Gel',0x9a,'scht ',0xd0,' fehlt nach dem n',0x8a,'chsten Start von GeoWorks',0
%endif
%ifdef ENGLISH
s_w_same:   db 'Installed ',0xd0,' the same file is in GEOWORKS\FONT',0
%else
s_w_same:   db 'Installiert ',0xd0,' die gleiche Datei liegt in GEOWORKS\FONT',0
%endif
%ifdef ENGLISH
s_w_new:    db ' (just copied: takes effect after restarting GeoWorks)',0
%else
s_w_new:    db ' (eben kopiert: wirksam nach einem Neustart von GeoWorks)',0
%endif
%ifdef ENGLISH
s_w_not:    db 'Not installed',0
%else
s_w_not:    db 'Nicht installiert',0
%endif
%ifdef ENGLISH
s_w_other:  db ' ',0xd0,' GEOWORKS\FONT holds a different version of ',0
%else
s_w_other:  db ' ',0xd0,' in GEOWORKS\FONT liegt eine andere Fassung von ',0
%endif
s_w_other2: db 0
%ifdef ENGLISH
s_w_id:     db ' ',0xd0,' the font ID is already used there by ',0
%else
s_w_id:     db ' ',0xd0,' die Font-ID ist dort schon belegt durch ',0
%endif

; Zeichenprüfung anzeigen: Die acht Sonderzeichen mit Ergebnis
; darunter (ja, fehlt, teils; beim Euro Euro ja, nein oder prüfen).
; Das Euro-Zeichen bekommt mehr Platz, weil sein Ergebniswort
; länger ist. Steht auf Platz DBh noch das alte Währungszeichen,
; kommt ein erklärender Satz darunter. check_word übersetzt
; K_CHK und K_EURO in Wort und Farbe; Euro ja in Orange heißt:
; Euro-Form erkannt, aber nur in manchen Quellen vorhanden.
; ----------------------------------------------------------------------
; Zeichenprüfung: Ä Ö Ü ä ö ü ß €
; ----------------------------------------------------------------------
draw_checks:
 TEXT_RGB C_TEXT
 mov ax,12
 xor bl,bl
 call set_font
 mov si,s_chk
 mov ax,PAD
 mov bx,[V_CY]
 add bx,6
 call text_cs
 mov ax,PAD+80
 mov [V_GX],ax
 xor si,si
.l:
 push si
 ; Zeichen
 TEXT_RGB C_HEAD
 mov ax,14
 xor bl,bl
 call set_font
 pop si
 push si
 mov al,[cs:chk_chars+si]
 mov es,[V_BSEG]
 mov [es:K_TXT+190],al
 mov byte [es:K_TXT+191],0
 mov si,K_TXT+190
 mov ax,[V_GX]
 mov bx,[V_CY]
 call text_es
 ; Ergebnis
 pop si
 push si
 call check_word                  ; CS:SI Wort, AX Farbe
 push si
 cmp ax,1
 je .r
 cmp ax,2
 je .o
 TEXT_RGB C_OK
 jmp .t
.r:
 TEXT_RGB C_BAD
 jmp .t
.o:
 TEXT_RGB C_WARN
.t:
 mov ax,9
 xor bl,bl
 call set_font
 pop si
 mov ax,[V_GX]
 mov bx,[V_CY]
 add bx,18
 call text_cs
 pop si
 mov ax,40
 cmp si,7
 jne .adv
 mov ax,70
.adv:
 add [V_GX],ax
 inc si
 cmp si,8
 jb .l
 add word [V_CY],32
 mov es,[V_BSEG]
 cmp word [es:K_EURO],1
 jne .ret
 TEXT_RGB C_BAD
 mov ax,10
 xor bl,bl
 call set_font
 mov si,s_oldcur
 mov ax,PAD
 mov bx,[V_CY]
 call text_cs
 add word [V_CY],15
.ret:
 ret
%ifdef ENGLISH
s_chk: db 'Special:',0
%else
s_chk: db 'Zeichen:',0
%endif
%ifdef ENGLISH
s_oldcur: db 'The Euro sign',39,'s place (DBh) still holds the old currency sign (circle with four strokes).',0
%else
s_oldcur: db 'Auf dem Platz des Euro-Zeichens (DBh) steht noch das alte W',0x8a,'hrungszeichen (Kreis mit vier Strichen).',0
%endif

; SI = Nummer des Zeichens -> CS:SI Wort, AX Farbe (0 gut, 1 fehlt, 2 teils)
check_word:
 mov es,[V_BSEG]
 cmp si,7
 je .euro
 mov al,[es:K_CHK+si]
 cmp al,2
 je .yes
 cmp al,1
 je .part
 mov si,w_no
 mov ax,1
 ret
.yes:
 mov si,w_yes
 xor ax,ax
 ret
.part:
 mov si,w_part
 mov ax,2
 ret
.euro:
 mov ax,[es:K_EURO]
 cmp ax,2
 je .eur
 cmp ax,1
 je .cur
 cmp ax,3
 je .unk
 mov si,w_no
 mov ax,1
 ret
.eur:
 mov si,w_euro
 xor ax,ax
 cmp byte [es:K_CHK+7],1
 jne .r
 mov ax,2
.r:
 ret
.cur:
 mov si,w_cur
 mov ax,1
 ret
.unk:
 mov si,w_unk
 mov ax,2
 ret
%ifdef ENGLISH
w_yes:  db 'yes',0
%else
w_yes:  db 'ja',0
%endif
%ifdef ENGLISH
w_no:   db 'missing',0
%else
w_no:   db 'fehlt',0
%endif
%ifdef ENGLISH
w_part: db 'partly',0
%else
w_part: db 'teils',0
%endif
%ifdef ENGLISH
w_euro: db 'Euro yes',0
%else
w_euro: db 'Euro ja',0
%endif
%ifdef ENGLISH
w_cur:  db 'no',0
%else
w_cur:  db 'nein',0
%endif
%ifdef ENGLISH
w_unk:  db 'check',0
%else
w_unk:  db 'pr',0x9f,'fen',0
%endif

; Alphabet und Ziffern: Jedes Zeichen in Grün, Orange oder Rot nach
; K_ABC, damit man fehlende Buchstaben auf einen Blick sieht.
; Fehlt oder fehlt teilweise etwas, erklärt eine Fußzeile die
; Farben; ist alles da, bleibt sie weg. abc_rows ordnet die drei
; Reihen den Abschnitten der Prüfliste zu.
; ----------------------------------------------------------------------
; Alphabet: jeder Buchstabe grün (da), orange (teils) oder rot (fehlt)
; ----------------------------------------------------------------------
abc_rows: dw s_abc1, 0, 26
          dw s_abc2, 26, 26
          dw s_abc3, 52, 10
%ifdef ENGLISH
s_abc1: db 'Upper case:',0
%else
s_abc1: db 'Gro',0xa7,'buchstaben:',0
%endif
%ifdef ENGLISH
s_abc2: db 'Lower case:',0
%else
s_abc2: db 'Kleinbuchstaben:',0
%endif
%ifdef ENGLISH
s_abc3: db 'Digits:',0
%else
s_abc3: db 'Ziffern:',0
%endif
%ifdef ENGLISH
s_miss: db 'Red = missing in the file, orange = only in some sizes.',0
%else
s_miss: db 'Rot = fehlt in der Datei, orange = nur in manchen Gr',0x9a,0xa7,'en.',0
%endif
draw_abc:
 mov word [V_BEST],0              ; Zeile 0..2
 mov word [V_BPT],0               ; fehlt etwas?
.row:
 mov bx,[V_BEST]
 cmp bx,3
 jae .end
 mov ax,6
 mul bx
 mov bx,ax
 mov si,[cs:abc_rows+bx]
 mov ax,[cs:abc_rows+bx+2]
 mov [V_ACCL],ax                  ; erstes Zeichen in K_ABC
 mov ax,[cs:abc_rows+bx+4]
 mov [V_ACCH],ax                  ; Anzahl
 TEXT_RGB C_TEXT
 push si
 mov ax,10
 xor bl,bl
 call set_font
 pop si
 mov ax,PAD
 mov bx,[V_CY]
 inc bx
 call text_cs
 mov ax,12
 xor bl,bl
 call set_font
 mov word [V_GX],PAD+112
.ch:
 cmp word [V_ACCH],0
 je .nr
 mov si,[V_ACCL]
 mov es,[V_BSEG]
 mov al,[es:K_ABC+si]
 cmp al,2
 je .g
 mov word [V_BPT],1
 cmp al,1
 je .o
 TEXT_RGB C_BAD
 jmp .t
.o:
 TEXT_RGB C_WARN
 jmp .t
.g:
 TEXT_RGB C_OK
.t:
 mov si,[V_ACCL]
 mov al,[cs:chk_chars+8+si]
 mov es,[V_BSEG]
 mov [es:K_TXT+196],al
 mov byte [es:K_TXT+197],0
 mov si,K_TXT+196
 mov ax,[V_GX]
 mov bx,[V_CY]
 call text_es
 add word [V_GX],15
 inc word [V_ACCL]
 dec word [V_ACCH]
 jmp .ch
.nr:
 add word [V_CY],16
 inc word [V_BEST]
 jmp .row
.end:
 cmp word [V_BPT],0
 je .r
 TEXT_RGB C_SOFT
 mov ax,9
 xor bl,bl
 call set_font
 mov si,s_miss
 mov ax,PAD+112
 mov bx,[V_CY]
 call text_cs
 add word [V_CY],12
.r:
 ret
