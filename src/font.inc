; SPDX-License-Identifier: Apache-2.0
; Font-Installer: Schriftdatei lesen und prüfen.
;
; Aufbau einer .FNT-Datei von GeoWorks 1.x (geprüft an den Dateien von
; GeoWorks 1.2, siehe auch GWTEST fonts.inc und GeoZeit gen_berk.py):
;   +0  "BSWF"   +4 Version 0,1   +6 Größe des Kopfes
;   +8  Font-ID  +0Ah Hersteller (0 Bitmap, 1000h Nimbus/URW, F000h Drucker)
;   +0Ch Familie +0Dh Name (20 Bytes)
;   +21h/+23h Anfang/Ende der Bitmap-Tabelle, +25h/+27h der Umriss-Tabelle
;        (jeweils +6 = Lage in der Datei)
;   Bitmap-Eintrag (10): Stil, Größe (Bruch-Byte, Wort), Datengröße, Lage
;   Umriss-Eintrag (26): Stil, Gewicht, Kopf (Lage dword, Größe, 0),
;        Teil 1 (Zeichen 20h..7Fh), Teil 2 (Zeichen 80h..FFh)
;   Bitmap-Block = FontBuf: +28h erstes, +29h letztes Zeichen,
;        +47h Zeichentabelle (8 Bytes: Datenlage, Breite (Bruch, Wort), Flags, 0)
;        Zeichendaten: Bildbreite, Zeilen, y-Versatz, x-Versatz, Zeilenbits
;   Umriss-Kopf: +16h erstes, +17h letztes Zeichen, +2Bh Breiten (3 Bytes:
;        Breite, Flags; 08h = keine Daten)
;   Umriss-Teil: Tabelle der Lagen (Wörter), Zeichen: Rahmen (4 Wörter),
;        x- und y-Hinweise (Zahl + 6 Bytes je), Befehle (Nimbus):
;        0 move x,y  1 line x,y  2 bezier 6 Wörter  3 Ende  5 Akzent
;        6 senkrecht d  7 waagrecht d  8 rel. Linie y,x (Bytes)
;        9 rel. Kurve 3 * (y,x) (Bytes)
;
; Das Euro-Zeichen liegt auf Platz DBh, wo früher „(alt: Waehrungszeichen)“ stand. Erkennung:
; „(alt: Waehrungszeichen)“ ist links/rechts spiegelgleich, „€“ nicht (Bogen links, offen rechts).

; Leseführung: load_font ist der Ablauf (öffnen, Kopf auswerten,
; Zeichen und Euro prüfen, Lage klären, Vorschau holen). Darunter
; stehen die Einzelprüfungen: parse_header für den Dateikopf,
; bmp_has/out_has für einzelne Zeichen, check_chars für die ganze
; Zeichenliste, check_euro mit Spiegelprobe für Platz DBh und
; load_preview für den Bitmap-Block der Vorschau.
; chk_chars ist die Prüfliste in fester Reihenfolge: erst die acht
; Sonderzeichen, dann Groß-, Kleinbuchstaben und Ziffern. K_CHK
; hat dieselbe Reihenfolge; Anzeige und Euro-Prüfung (Platz 7)
; verlassen sich darauf.
chk_chars: db 0x80,0x85,0x86,0x8a,0x9a,0x9f,0xa7,0xdb   ; Ä Ö Ü ä ö ü ß €
           db 'ABCDEFGHIJKLMNOPQRSTUVWXYZ'
           db 'abcdefghijklmnopqrstuvwxyz'
           db '0123456789'

; K_NAME in K_LPATH (leer = aktueller Ordner), Laufwerk K_LDISK
; -> CF = nicht geladen (Meldung gesetzt)
; Schrift laden: Ordnerwechsel ist in FilePushDir/FilePopDir
; geklammert, damit der aktuelle Ordner des Programms danach
; wieder gilt, auch bei Fehlern. Nach dem Öffnen werden alle alten
; Angaben gelöscht, der Ordner kanonisch gemerkt (für den Vergleich
; mit GEOWORKS\FONT), Größe und Kopf gelesen und geprüft. Erst
; wenn Kopf, Zeichen, Euro, Lage und Vorschau stehen, gilt die
; Schrift als geladen (K_HAVE) und choose_offer entscheidet, was
; angeboten wird. Fehler setzen eine Meldung und CF; die bisherige
; Anzeige wird dann nicht als neue Schrift ausgegeben.
; Die Datei bleibt während aller Prüfungen offen (V_FH1), weil
; Zeichentabellen und Vorschau an verschiedenen Stellen gelesen
; werden; geschlossen wird sie in jedem Ausgang genau einmal.
load_font:
 TRACE 'load_font'
 KCALL 73                         ; FilePushDir
 mov es,[V_BSEG]
 cmp byte [es:K_LPATH],0
 je .nopath
 push ds
 mov bx,[es:K_LDISK]
 mov ds,[V_BSEG]
 mov dx,K_LPATH
 KCALL 51                         ; FileSetCurrentPath
 pop ds
 jnc .nopath
 jmp .epath
.nopath:
 push ds
 mov ds,[V_BSEG]
 mov dx,K_NAME
 mov al,0x40                      ; lesen, andere dürfen auch
 KCALL 52                         ; FileOpen
 pop ds
 jnc .op
 jmp .epath
.op:
 mov [V_FH1],ax
 TRACE 'geoeffnet'
 ; neue Schrift: alte Angaben löschen
 mov es,[V_BSEG]
 mov di,K_HAVE
 mov cx,(K_SZ+160)-K_HAVE
 xor al,al
.clr:
 mov [es:di],al
 inc di
 loop .clr
 mov word [es:K_OHSZ],0
 mov word [V_PSZ],0
 mov word [V_LOADED],0
 ; Ordner kanonisch
 push ds
 mov ds,[V_BSEG]
 mov si,K_CDIR
 mov byte [si],0
 mov cx,128
 KCALL 75                         ; FileGetCurrentPath -> BX Laufwerk
 pop ds
 TRACE 'getpath'
 mov es,[V_BSEG]
 mov [es:K_CDISK],bx
 ; Größe
 mov bx,[V_FH1]
 mov al,2
 xor cx,cx
 xor dx,dx
 KCALL 60                         ; FilePos: Ende -> DX:AX
 mov es,[V_BSEG]
 mov [es:K_FSZ],ax
 mov [es:K_FSZ+2],dx
 ; Kopf
 mov bx,[V_FH1]
 xor ax,ax
 xor dx,dx
 mov si,K_HDR
 mov cx,HDR_MAX
 call read_at
 jc .bad
 call parse_header
 jc .bad
 TRACE 'kopf ok'
 call check_chars
 TRACE 'chars'
 call check_euro
 TRACE 'euro'
 call where_is_it                 ; liegt sie in FONT? gleiche Datei/ID dort?
 TRACE 'where'
 call load_preview
 TRACE 'preview'
 mov bx,[V_FH1]
 mov al,0
 KCALL 54                         ; FileClose
 KCALL 74                         ; FilePopDir
 TRACE 'zu'
 mov es,[V_BSEG]
 mov word [es:K_HAVE],1
 mov word [es:K_MSG],0
 call set_loaded
 mov word [V_MODE],0
 mov word [V_SCR],0
 call choose_offer
 clc
 ret
.bad:
 mov bx,[V_FH1]
 mov al,0
 KCALL 54
 KCALL 74
 mov si,s_nofnt
 mov ax,1
 call set_msg
 mov es,[V_BSEG]
 mov di,K_MSG
.e:
 cmp byte [es:di],0
 je .e2
 inc di
 jmp .e
.e2:
 mov si,K_NAME
 call cat_es
 mov byte [es:di],0
 stc
 ret
.epath:
 KCALL 74
 mov si,s_lfail
 mov ax,1
 call set_msg
 stc
 ret
%ifdef ENGLISH
s_nofnt: db 'Not a GeoWorks font file (BSWF signature missing): ',0
%else
s_nofnt: db 'Keine GeoWorks-Schriftdatei (Kennung BSWF fehlt): ',0
%endif

; V_LOADED: GeoWorks kennt genau diese Schrift (Vorschau mit GrSetFont)
; Kennt GeoWorks die Schrift schon? Nur wenn sie in FONT liegt
; oder dort dieselbe Datei liegt und nicht erst in dieser Sitzung
; kopiert wurde. Eine frisch kopierte Schrift kennt GeoWorks erst
; nach einem Neustart; die Vorschau zeichnet dann das Programm.
set_loaded:
 mov es,[V_BSEG]
 mov word [V_LOADED],0
 cmp word [es:K_COPIED],0
 jne .r
 cmp word [es:K_INST],1
 je .y
 cmp word [es:K_SAME],1
 jne .r
.y:
 mov word [V_LOADED],1
.r:
 ret

; BX = Handle, DX:AX = Lage, SI = Puffer im Arbeitsblock, CX = Bytes
; -> CX = gelesen, CF = nichts gelesen
; An einer Dateistelle lesen: FilePos und FileRead in einem Schritt,
; Ziel ist immer der Arbeitsblock. Kurz gelesen ist kein Fehler,
; solange etwas kam; die Aufrufer prüfen die Länge gegen das, was
; sie mindestens brauchen. Nichts gelesen meldet CF.
read_at:
 mov [V_TMP],cx
 mov [V_TMP2],bx
 push si
 mov cx,dx
 mov dx,ax
 mov al,0
 KCALL 60                         ; FilePos vom Anfang
 pop dx
 mov bx,[V_TMP2]
 mov cx,[V_TMP]
 push ds
 mov ds,[V_BSEG]
 mov al,0
 KCALL 58                         ; FileRead
 pop ds
 mov bx,[V_TMP2]
 jnc .full
 cmp cx,[V_TMP]                   ; kurz gelesen: CX = Bytes
 ja .err
 jcxz .err
 clc
 ret
.full:
 mov cx,[V_TMP]
 clc
 ret
.err:
 xor cx,cx
 stc
 ret

; Kopf in K_HDR (CX Bytes gelesen) prüfen und auswerten -> CF = kaputt
; Kopf prüfen und auswerten: Kennung BSWF, Font-ID, Hersteller,
; Familie und Name übernehmen, dann Bitmap- und Umriss-Tabelle.
; Jede Tabelle wird gegen die gelesene Kopflänge und ihre Eintrags-
; größe (10 bzw. 26 Bytes) geprüft, damit eine kaputte Datei keine
; Werte außerhalb des Puffers liefert. Mehr als 16 Bitmap-Größen
; werden abgeschnitten (K_SZ fasst nicht mehr). Beim Umriss wird
; der Eintrag mit Stil 0 gewählt, sonst der erste; nur dieser eine
; Umriss wird weiter geprüft und gezeigt. CF heißt: keine gültige
; Schriftdatei, load_font meldet das mit dem Dateinamen.
parse_header:
 mov es,[V_BSEG]
 cmp cx,0x29
 jb .bad
 mov [V_TMP2],cx
 cmp word [es:K_HDR],'BS'
 jne .bad
 cmp word [es:K_HDR+2],'WF'
 jne .bad
 mov ax,[es:K_HDR+8]
 mov [es:K_ID],ax
 mov ax,[es:K_HDR+10]
 mov [es:K_MAKER],ax
 mov al,[es:K_HDR+12]
 xor ah,ah
 mov [es:K_FAM],ax
 mov si,K_HDR+13
 mov di,K_FACE
 mov cx,20
.nm:
 mov al,[es:si]
 or al,al
 jz .nme
 mov [es:di],al
 inc si
 inc di
 loop .nm
.nme:
 mov byte [es:di],0
 ; Bitmap-Tabelle
 mov si,[es:K_HDR+0x21]
 mov dx,[es:K_HDR+0x23]
 cmp dx,si
 jb .bad
 mov ax,dx
 add ax,6
 cmp ax,[V_TMP2]
 ja .bad
 mov ax,dx
 sub ax,si
 xor dx,dx
 mov bx,10
 div bx
 or dx,dx
 jnz .bad
 cmp ax,16
 jbe .n1
 mov ax,16
.n1:
 mov [es:K_NSZ],ax
 mov cx,ax
 add si,K_HDR+6
 mov di,K_SZ
.sz:
 jcxz .szd
 mov al,[es:si]
 xor ah,ah
 mov [es:di+SZ_STYLE],ax
 mov ax,[es:si+2]
 mov [es:di+SZ_PT],ax
 mov ax,[es:si+4]
 mov [es:di+SZ_DSZ],ax
 mov ax,[es:si+6]
 mov [es:di+SZ_POSL],ax
 mov ax,[es:si+8]
 mov [es:di+SZ_POSH],ax
 add si,10
 add di,10
 dec cx
 jmp .sz
.szd:
 ; Umriss-Tabelle
 mov si,[es:K_HDR+0x25]
 mov dx,[es:K_HDR+0x27]
 or si,si
 jz .noout
 cmp dx,si
 jb .bad
 mov ax,dx
 add ax,6
 cmp ax,[V_TMP2]
 ja .bad
 mov ax,dx
 sub ax,si
 xor dx,dx
 mov bx,26
 div bx
 or dx,dx
 jnz .bad
 mov [es:K_NOUT],ax
 or ax,ax
 jz .noout
 ; Eintrag mit Stil 0 suchen, sonst der erste
 mov cx,ax
 add si,K_HDR+6
 mov bx,si
.os:
 cmp byte [es:si],0
 je .of
 add si,26
 loop .os
 mov si,bx
.of:
 mov al,[es:si]
 xor ah,ah
 mov [es:K_OSTY],ax
 mov ax,[es:si+2]
 mov [es:K_OHOL],ax
 mov ax,[es:si+4]
 mov [es:K_OHOH],ax
 mov ax,[es:si+6]
 mov [es:K_OHSZ],ax
 mov ax,[es:si+10]
 mov [es:K_OP1L],ax
 mov ax,[es:si+12]
 mov [es:K_OP1H],ax
 mov ax,[es:si+18]
 mov [es:K_OP2L],ax
 mov ax,[es:si+20]
 mov [es:K_OP2H],ax
.noout:
 clc
 ret
.bad:
 stc
 ret

; Bitmap-Eintrag BX (Index) mit Stil 0? -> ZF
; Stil 0 ist die normale Schriftlage; fette und kursive Einträge
; zählen für Prüfung und Vorschau nicht mit, wenn es normale gibt.
; read_fontbuf holt Kopf und Zeichentabelle einer Bitmap-Größe,
; begrenzt auf das, was K_TAB fasst (Kopf plus 224 Einträge).
size_plain:
 push bx
 mov ax,10
 mul bx
 mov bx,ax
 cmp word [es:K_SZ+bx+SZ_STYLE],0
 pop bx
 ret

; FontBuf-Kopf und Zeichentabelle der Größe BX nach K_TAB
; -> CX = Bytes, CF = Fehler
read_fontbuf:
 push bx
 mov es,[V_BSEG]
 mov ax,10
 mul bx
 mov si,ax
 mov cx,[es:K_SZ+si+SZ_DSZ]
 cmp cx,0x747
 jbe .c
 mov cx,0x747                     ; 47h + 224 * 8
.c:
 mov ax,[es:K_SZ+si+SZ_POSL]
 mov dx,[es:K_SZ+si+SZ_POSH]
 mov bx,[V_FH1]
 mov si,K_TAB
 call read_at
 pop bx
 ret

; AL = Zeichen, K_TAB = FontBuf, CX = Bytes davon -> CF = fehlt,
; sonst SI = Lage der Zeichendaten im Block
; Zeichen in einer Bitmap-Größe vorhanden? Bereich aus dem FontBuf-
; Kopf, Eintrag in der Zeichentabelle, Flag 08h heißt keine Daten
; und eine Datenlage vor der Tabelle ist ungültig. SI gibt die Lage
; der Zeichendaten zurück, die Euro-Prüfung und Zeichnen brauchen.
; out_has ist dasselbe für den Umriss-Kopf mit seinen drei Bytes
; je Zeichen; out_nonempty prüft zusätzlich den Rahmen des Zeichens,
; weil manche Schriften alle Zeichen melden, viele aber leer sind.
bmp_has:
 mov es,[V_BSEG]
 cmp cx,0x47
 jb .no
 cmp al,[es:K_TAB+0x28]
 jb .no
 cmp al,[es:K_TAB+0x29]
 ja .no
 push ax
 push bx
 sub al,[es:K_TAB+0x28]
 xor ah,ah
 mov bx,ax
 shl bx,1
 shl bx,1
 shl bx,1
 add bx,0x47
 lea ax,[bx+8]
 cmp ax,cx
 ja .no2
 mov si,[es:K_TAB+bx]
 test byte [es:K_TAB+bx+5],0x08   ; keine Daten
 jnz .no2
 cmp si,0x47
 jb .no2
 pop bx
 pop ax
 clc
 ret
.no2:
 pop bx
 pop ax
.no:
 stc
 ret

; Umriss-Kopf nach K_TAB -> CX Bytes, CF = Fehler
read_outhdr:
 mov es,[V_BSEG]
 mov cx,[es:K_OHSZ]
 cmp cx,TAB_MAX
 jbe .c
 mov cx,TAB_MAX
.c:
 mov ax,[es:K_OHOL]
 mov dx,[es:K_OHOH]
 mov bx,[V_FH1]
 mov si,K_TAB
 jmp read_at

; AL = Zeichen, K_TAB = Umriss-Kopf (CX Bytes) -> CF = fehlt
out_has:
 mov es,[V_BSEG]
 cmp cx,0x2b
 jb .no
 cmp al,[es:K_TAB+0x16]
 jb .no
 cmp al,[es:K_TAB+0x17]
 ja .no
 push ax
 push bx
 sub al,[es:K_TAB+0x16]
 xor ah,ah
 mov bx,ax
 shl bx,1
 add bx,ax
 add bx,0x2b
 lea ax,[bx+3]
 cmp ax,cx
 ja .no2
 test byte [es:K_TAB+bx+2],0x08
 jnz .no2
 pop bx
 pop ax
 clc
 ret
.no2:
 pop bx
 pop ax
.no:
 stc
 ret

; AL = Zeichen: hat der Umriss wirklich Linien? (manche Schriften wie
; CocaCola melden alle Zeichen, viele sind aber leer: Rahmen 0, keine Linien)
; -> CF = leer
out_nonempty:
 push ax
 push bx
 push dx
 push si
 push di
 mov es,[V_BSEG]
 mov bl,al
 xor bh,bh
 cmp bl,0x80
 jb .p1
 sub bx,0x80
 mov ax,[es:K_OP2L]
 mov dx,[es:K_OP2H]
 jmp .tab
.p1:
 sub bx,0x20
 mov ax,[es:K_OP1L]
 mov dx,[es:K_OP1H]
.tab:
 mov [V_BEST],ax                  ; Anfang des Teils
 mov [V_BPT],dx
 shl bx,1
 add ax,bx
 adc dx,0
 mov bx,[V_FH1]
 mov si,K_PTS
 mov cx,2
 call read_at
 jc .empty
 mov es,[V_BSEG]
 mov ax,[V_BEST]
 mov dx,[V_BPT]
 add ax,[es:K_PTS]
 adc dx,0
 mov bx,[V_FH1]
 mov si,K_PTS
 mov cx,8
 call read_at
 jc .empty
 mov es,[V_BSEG]
 mov ax,[es:K_PTS]
 or ax,[es:K_PTS+2]
 or ax,[es:K_PTS+4]
 or ax,[es:K_PTS+6]
 jz .empty
 clc
 jmp .r
.empty:
 stc
.r:
 pop di
 pop si
 pop dx
 pop bx
 pop ax
 ret

; K_CHK: für jedes der N_CHK Zeichen (Ä..€, A-Z, a-z, 0-9) 2 = in allen Quellen, 1 = in manchen,
; 0 = fehlt. Quellen: Bitmap-Größen mit Stil 0 (gibt es keine: alle) und
; der Umriss.
; Zeichenprüfung über alle Quellen: Jede Bitmap-Größe mit Stil 0
; (gibt es keine, alle) und der Umriss zählen mit. Für jedes der
; 70 Zeichen wird gezählt, in wie vielen Quellen es wirklich da ist;
; daraus wird 2 überall, 1 teilweise oder 0 fehlt. So zeigt die
; Anzeige auch, wenn ein Umlaut nur in manchen Größen vorhanden ist.
; Leere Umriss-Zeichen zählen als fehlend (out_nonempty). Die Zähler
; stehen vorübergehend in K_TXT, das Ergebnis in K_CHK/K_ABC.
check_chars:
 mov es,[V_BSEG]
 mov di,K_TXT                     ; N_CHK Zähler
 mov cx,N_CHK
.z:
 mov word [es:di],0
 add di,2
 loop .z
 mov word [V_ACCL],0              ; Zahl der Quellen
 ; gibt es Stil 0?
 mov word [V_ACCH],0
 xor bx,bx
.s0:
 cmp bx,[es:K_NSZ]
 jae .s0e
 call size_plain
 jnz .s0n
 mov word [V_ACCH],1
.s0n:
 inc bx
 jmp .s0
.s0e:
 xor bx,bx
.size:
 mov es,[V_BSEG]
 cmp bx,[es:K_NSZ]
 jae .out
 cmp word [V_ACCH],0
 je .take
 call size_plain
 jnz .next
.take:
 push bx
 call read_fontbuf
 jc .skip
 inc word [V_ACCL]
 xor di,di
.ch:
 mov al,[cs:chk_chars+di]
 call bmp_has
 jc .chn
 mov es,[V_BSEG]
 push di
 shl di,1
 inc word [es:K_TXT+di]
 pop di
.chn:
 inc di
 cmp di,N_CHK
 jb .ch
.skip:
 pop bx
.next:
 inc bx
 jmp .size
.out:
 mov es,[V_BSEG]
 cmp word [es:K_OHSZ],0
 je .eval
 call read_outhdr
 jc .eval
 inc word [V_ACCL]
 xor di,di
.oc:
 mov al,[cs:chk_chars+di]
 call out_has
 jc .ocn
 push cx
 call out_nonempty                ; leere Zeichen zählen als fehlend
 pop cx
 jc .ocn
 mov es,[V_BSEG]
 push di
 shl di,1
 inc word [es:K_TXT+di]
 pop di
.ocn:
 inc di
 cmp di,N_CHK
 jb .oc
.eval:
 mov es,[V_BSEG]
 xor di,di
.ev:
 mov bx,di
 shl bx,1
 mov ax,[es:K_TXT+bx]
 xor dl,dl
 or ax,ax
 jz .set
 inc dl
 cmp ax,[V_ACCL]
 jb .set
 inc dl
.set:
 mov [es:K_CHK+di],dl
 inc di
 cmp di,N_CHK
 jb .ev
 ret

; K_EURO aus der Form des Zeichens DBh: zuerst der Umriss (Stil 0),
; sonst die größte Bitmap-Größe mit Stil 0, die das Zeichen hat.
; Euro-Erkennung: Fehlt Platz DBh ganz, ist das Ergebnis 0. Ist er
; da, gilt erst einmal 3 (Form unklar), bis eine Spiegelprobe
; entscheidet: Das alte Währungszeichen ist links/rechts gleich,
; das Euro-Zeichen nicht. Geprüft wird zuerst der Umriss, sonst die
; größte Bitmap-Größe mit Stil 0, die das Zeichen hat; K_ESZ merkt,
; woher das Ergebnis stammt (0 heißt Umriss). Bleibt die Form
; unklar, sagt die Anzeige ehrlich prüfen statt Euro ja zu raten.
check_euro:
 mov es,[V_BSEG]
 mov word [es:K_EURO],0
 cmp byte [es:K_CHK+7],0
 jne .has
 ret
.has:
 mov word [es:K_EURO],3
 cmp word [es:K_OHSZ],0
 je .bmp
 call euro_outline
 jnc .r
.bmp:
 call euro_bitmap
.r:
 ret

; ---- Bitmap: Spiegelprobe ----
; Spiegelprobe an der Bitmap: Zeichendaten der größten passenden
; Größe lesen, Breite und Zeilen aus dem Zeichenkopf, dann jeden
; Punkt mit seinem Spiegelpunkt vergleichen. Ist mehr als ein
; Viertel der gesetzten Punkte ungleich zum Spiegel, ist es ein
; Euro-Zeichen (2), sonst das alte Zeichen (1). Die Schwelle ist
; ein Erfahrungswert aus den geprüften Schriften; ihre genaue
; Herkunft ist im Code nicht weiter belegt. bit_at liest ein Bit
; aus einer Zeile, von links gezählt.
euro_bitmap:
 mov es,[V_BSEG]
 ; größte Größe mit Stil 0 und Zeichen DBh
 mov word [V_BEST],0xffff
 mov word [V_BPT],0                ; beste Punktgröße
 xor bx,bx
.l:
 mov es,[V_BSEG]
 cmp bx,[es:K_NSZ]
 jae .chosen
 call size_plain
 jnz .n
 mov ax,10
 push bx
 mul bx
 mov si,ax
 pop bx
 mov ax,[es:K_SZ+si+SZ_PT]
 cmp ax,[V_BPT]
 jbe .n
 push ax
 push bx
 call read_fontbuf
 mov al,0xdb
 call bmp_has
 pop bx
 pop ax
 jc .n
 mov [V_BPT],ax
 mov [V_BEST],bx
.n:
 inc bx
 jmp .l
.chosen:
 mov bx,[V_BEST]
 cmp bx,0xffff
 jne .go
 stc
 ret
.go:
 mov es,[V_BSEG]
 mov ax,[V_BPT]
 mov [es:K_ESZ],ax
 push bx
 call read_fontbuf
 mov al,0xdb
 call bmp_has                     ; SI = Lage der Daten im Block
 pop bx
 jnc .rd
 stc
 ret
.rd:
 ; Zeichendaten lesen: Lage des Blocks + SI
 mov es,[V_BSEG]
 mov ax,10
 mul bx
 mov bx,ax
 mov ax,[es:K_SZ+bx+SZ_POSL]
 mov dx,[es:K_SZ+bx+SZ_POSH]
 add ax,si
 adc dx,0
 mov bx,[V_FH1]
 mov si,K_TAB
 mov cx,TAB_MAX
 call read_at
 jnc .ok
 stc
 ret
.ok:
 mov es,[V_BSEG]
 mov al,[es:K_TAB]                ; Bildbreite in Punkten
 xor ah,ah
 mov [V_GX],ax
 add ax,7
 mov cl,3
 shr ax,cl
 mov [V_GY],ax                    ; Bytes je Zeile
 mov al,[es:K_TAB+1]
 xor ah,ah
 mov [V_GZ],ax                    ; Zeilen
 mul word [V_GY]
 add ax,4
 cmp ax,TAB_MAX
 jbe .fits
 stc
 ret
.fits:
 mov word [V_ACCL],0              ; ungleiche Punkte
 mov word [V_ACCH],0              ; gesetzte Punkte
 mov si,K_TAB+4
 mov cx,[V_GZ]
.row:
 jcxz .eval
 push cx
 xor dx,dx                        ; x
.px:
 cmp dx,[V_GX]
 jae .rowe
 mov ax,dx
 call bit_at
 mov bl,al
 mov ax,[V_GX]
 dec ax
 sub ax,dx
 call bit_at
 add [V_ACCH],bl
 adc byte [V_ACCH+1],0
 cmp al,bl
 je .same
 inc word [V_ACCL]
.same:
 inc dx
 jmp .px
.rowe:
 add si,[V_GY]
 pop cx
 dec cx
 jmp .row
.eval:
 mov ax,[V_ACCL]
 shl ax,1
 shl ax,1                         ; ungleich * 4 > gesetzt -> €
 mov es,[V_BSEG]
 mov word [es:K_EURO],1
 cmp ax,[V_ACCH]
 jbe .r
 mov word [es:K_EURO],2
.r:
 clc
 ret

; ES:SI = Zeile, AX = x -> AL = Bit (0/1)
bit_at:
 push bx
 push cx
 mov bx,ax
 mov cl,3
 shr bx,cl
 mov cl,al
 and cl,7
 mov al,[es:si+bx]
 shl al,cl
 rol al,1
 and al,1
 pop cx
 pop bx
 ret

; ---- Umriss: Punkte sammeln, Spiegelprobe ----
; Spiegelprobe am Umriss: Zeichenbeschreibung aus Teil 2 holen,
; Hinweise überspringen und die Nimbus-Befehle der Reihe nach
; abarbeiten; jeder Endpunkt wird gesammelt (höchstens PTS_MAX).
; Akzent oder unbekannter Befehl macht die Form unklar (3), statt
; falsch zu entscheiden. Danach sucht jeder Punkt einen Partner an
; der gespiegelten Stelle, mit Toleranz aus der Zeichenbreite.
; Finden weniger als drei Fünftel einen Partner, ist es ein Euro-
; Zeichen. Auch diese Schwelle ist ein Erfahrungswert ohne weitere
; Belegung. Weniger als drei Punkte gelten als unklar.
euro_outline:
 mov es,[V_BSEG]
 mov word [es:K_ESZ],0
 ; Lage aus der Tabelle von Teil 2: Wort für DBh-80h
 mov ax,[es:K_OP2L]
 mov dx,[es:K_OP2H]
 add ax,(0xdb-0x80)*2
 adc dx,0
 mov bx,[V_FH1]
 mov si,K_TAB
 mov cx,2
 call read_at
 jnc .t
 stc
 ret
.t:
 mov es,[V_BSEG]
 mov si,[es:K_TAB]
 mov ax,[es:K_OP2L]
 mov dx,[es:K_OP2H]
 add ax,si
 adc dx,0
 mov bx,[V_FH1]
 mov si,K_TAB
 mov cx,1024
 call read_at
 jnc .d
 stc
 ret
.d:
 add cx,K_TAB
 mov [V_GXR],cx                   ; Ende der gelesenen Daten
 mov es,[V_BSEG]
 mov ax,[es:K_TAB]
 mov [V_GX],ax                    ; x min
 mov ax,[es:K_TAB+4]
 add [V_GX],ax                    ; x min + x max (Spiegelachse * 2)
 sub ax,[es:K_TAB]
 jge .w
 neg ax
.w:
 xor dx,dx
 mov bx,20
 div bx
 add ax,2
 mov [V_GZ],ax                    ; Toleranz
 mov si,K_TAB+8
 mov al,[es:si]                   ; x-Hinweise überspringen
 call skip_tuples
 mov al,[es:si]
 call skip_tuples
 mov di,K_PTS
 mov word [V_ACCH],0              ; Punkte
 xor cx,cx                        ; aktueller Punkt x
 xor dx,dx                        ; y
.cmd:
 cmp si,[V_GXR]
 jae .bad
 mov al,[es:si]
 inc si
 cmp al,0
 je .abs
 cmp al,1
 je .abs
 cmp al,2
 je .bez
 cmp al,3
 je .done
 cmp al,6
 je .vert
 cmp al,7
 je .horz
 cmp al,8
 je .rel
 cmp al,9
 je .relc
.bad:
 stc                              ; Akzent oder unbekannt: Form unklar
 mov word [es:K_EURO],3
 clc
 ret
.abs:
 mov cx,[es:si]
 mov dx,[es:si+2]
 add si,4
 call add_pt
 jmp .cmd
.bez:
 mov cx,[es:si]
 mov dx,[es:si+2]
 call add_pt
 mov cx,[es:si+4]
 mov dx,[es:si+6]
 call add_pt
 mov cx,[es:si+8]
 mov dx,[es:si+10]
 call add_pt
 add si,12
 jmp .cmd
.vert:
 add dx,[es:si]
 add si,2
 call add_pt
 jmp .cmd
.horz:
 add cx,[es:si]
 add si,2
 call add_pt
 jmp .cmd
.rel:
 mov al,[es:si]
 cbw
 add dx,ax
 mov al,[es:si+1]
 cbw
 add cx,ax
 add si,2
 call add_pt
 jmp .cmd
.relc:
 mov bx,3
.rc:
 mov al,[es:si]
 cbw
 add dx,ax
 mov al,[es:si+1]
 cbw
 add cx,ax
 add si,2
 call add_pt
 dec bx
 jnz .rc
 jmp .cmd
.done:
 ; jeder Punkt: gibt es einen gespiegelten Partner?
 mov word [V_ACCL],0
 mov si,K_PTS
.p:
 cmp si,di
 jae .ev
 mov ax,[V_GX]
 sub ax,[es:si]                   ; gespiegeltes x
 mov dx,[es:si+2]
 mov bx,K_PTS
.q:
 cmp bx,di
 jae .np
 mov cx,ax
 sub cx,[es:bx]
 jge .q1
 neg cx
.q1:
 cmp cx,[V_GZ]
 ja .nq
 mov cx,dx
 sub cx,[es:bx+2]
 jge .q2
 neg cx
.q2:
 cmp cx,[V_GZ]
 ja .nq
 inc word [V_ACCL]
 jmp .np
.nq:
 add bx,4
 jmp .q
.np:
 add si,4
 jmp .p
.ev:
 ; Partner * 10 < Punkte * 6 -> €
 mov ax,[V_ACCL]
 mov bx,10
 mul bx
 push ax
 mov ax,[V_ACCH]
 mov bx,6
 mul bx
 pop bx
 mov word [es:K_EURO],1
 cmp bx,ax
 jae .r
 mov word [es:K_EURO],2
.r:
 cmp word [V_ACCH],3
 jae .ok
 mov word [es:K_EURO],3
.ok:
 clc
 ret

; AL = Zahl der Hinweise, ES:SI zeigt auf die Zahl -> SI dahinter
skip_tuples:
 xor ah,ah
 mov bx,ax
 shl ax,1
 add ax,bx
 shl ax,1
 inc ax
 add si,ax
 ret

; Punkt CX,DX nach ES:DI (höchstens PTS_MAX)
add_pt:
 cmp word [V_ACCH],PTS_MAX
 jae .r
 mov [es:di],cx
 mov [es:di+2],dx
 add di,4
 inc word [V_ACCH]
.r:
 ret

; Vorschau aus der Datei: Bitmap-Größe mit Stil 0 nahe 18 Punkt, höchstens
; PRE_MAX Bytes -> eigener Block genau dieser Größe in V_GSEG, V_PSZ (0 = keine)
; Vorschau-Block: Die Bitmap-Größe mit Stil 0 nahe 18 Punkt wird
; ganz in einen eigenen Block geladen, damit glyph.inc die Zeichen
; ohne Dateizugriff zeichnen kann. Kleinere Größen werden weniger
; gern genommen als größere (Abstand verdoppelt), weil die Probe
; sonst zu klein ausfällt. Größer als PRE_MAX oder ohne passende
; Größe gibt es keine Datei-Vorschau (V_PSZ null); Umriss-Schriften
; zeigen dann den Hinweis auf Installieren und Neustart.
; free_preview gibt den Block frei und löscht die Merker, damit
; keine alte Vorschau zur neuen Schrift gezeigt wird.
free_preview:
 mov word [V_PSZ],0
 mov bx,[V_GHAN]
 or bx,bx
 jz .r
 KCALL 2                          ; MemFree
 mov word [V_GHAN],0
 mov word [V_GSEG],0
.r:
 ret

load_preview:
 call free_preview
 mov es,[V_BSEG]
 mov word [V_TMP2],0xffff         ; beste
 mov word [V_GX],0xffff           ; Abstand
 xor bx,bx
.l:
 cmp bx,[es:K_NSZ]
 jae .ch
 call size_plain
 jnz .n
 mov ax,10
 push bx
 mul bx
 mov si,ax
 pop bx
 cmp word [es:K_SZ+si+SZ_DSZ],0x47
 jb .n
 cmp word [es:K_SZ+si+SZ_DSZ],PRE_MAX
 ja .n
 mov ax,[es:K_SZ+si+SZ_PT]
 sub ax,18
 jge .a
 neg ax
 add ax,ax                        ; kleinere Größen weniger gern
.a:
 cmp ax,[V_GX]
 jae .n
 mov [V_GX],ax
 mov [V_TMP2],bx
.n:
 inc bx
 jmp .l
.ch:
 mov bx,[V_TMP2]
 cmp bx,0xffff
 je .r
 mov ax,10
 mul bx
 mov si,ax
 mov ax,[es:K_SZ+si+SZ_PT]
 mov [V_GY],ax
 mov ax,[es:K_SZ+si+SZ_DSZ]
 mov [V_BEST],ax                  ; Größe des Blocks
 mov [V_TMP2],si
 mov cx,0x4000                    ; gesperrt
 KCALL 0                          ; MemAlloc
 jc .r
 mov [V_GHAN],bx
 mov [V_GSEG],ax
 mov es,[V_BSEG]
 mov si,[V_TMP2]
 mov ax,[es:K_SZ+si+SZ_POSL]
 mov dx,[es:K_SZ+si+SZ_POSH]
 mov cx,dx
 mov dx,ax
 mov bx,[V_FH1]
 mov al,0
 KCALL 60                         ; FilePos
 mov bx,[V_FH1]
 mov cx,[V_BEST]
 push ds
 mov ds,[V_GSEG]
 xor dx,dx
 mov al,0
 KCALL 58                         ; FileRead
 pop ds
 jnc .ok
 cmp cx,0x47
 jae .ok
 jmp free_preview
.ok:
 mov ax,[V_GY]
 mov [V_PSZ],ax
.r:
 ret
