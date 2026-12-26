; SPDX-License-Identifier: Apache-2.0
; Font-Installer: Schriftprobe. Kennt GeoWorks die Schrift, zeichnet sie
; GeoWorks selbst (GrSetFont mit der Font-ID); sonst zeichnet das Programm
; die Bitmap-Zeichen aus der Datei (Größe in V_GSEG) Zeile für Zeile.

%ifdef ENGLISH
s_pangram: db 'The quick brown fox jumps over the lazy dog.',0
%else
s_pangram: db 'Franz jagt im komplett verwahrlosten Taxi quer durch Bayern.',0
%endif
s_upper:   db 'ABCDEFGHIJKLMNOPQRSTUVWXYZ ',0x80,0x85,0x86,0
s_lower:   db 'abcdefghijklmnopqrstuvwxyz ',0x8a,0x9a,0x9f,0xa7,0
s_digits:  db '0123456789 ',0xdb,' $ % & ( ) ! ? ',0xe3,0xd2,' @ * + = /',0
s_euro1:   db 0xdb,0
out_sizes: db 10,12,14,18,24,36,0
%ifdef ENGLISH
s_pang18:  db 'The quick brown fox jumps over',0
%else
s_pang18:  db 'Franz jagt im komplett verwahrlosten Taxi',0
%endif
%ifdef ENGLISH
s_pang24:  db 'The quick brown fox',0
%else
s_pang24:  db 'Franz jagt im Taxi',0
%endif
%ifdef ENGLISH
s_pang36:  db 'Quick fox',0
%else
s_pang36:  db 'Franz jagt',0
%endif
s_ptlab:   db ' Pt',0
%ifdef ENGLISH
s_fromfile: db 'Drawn from the file (bitmap ',0
%else
s_fromfile: db 'Aus der Datei gezeichnet (Bitmap ',0
%endif
%ifdef ENGLISH
s_fromf2:  db ' point). GeoWorks shows all sizes after installing and a restart.',0
%else
s_fromf2:  db ' Punkt). Alle Gr',0x9a,0xa7,'en zeigt GeoWorks nach dem Installieren und einem Neustart.',0
%endif
%ifdef ENGLISH
s_nopre:   db 'Outline only: GeoWorks shows the preview once the font is installed and GeoWorks has been restarted.',0
%else
s_nopre:   db 'Nur Outline: Die Vorschau zeigt GeoWorks erst, wenn die Schrift installiert ist und GeoWorks neu gestartet wurde.',0
%endif
%ifdef ENGLISH
s_box:     db 'Place DBh',0
%else
s_box:     db 'Platz DBh',0
%endif

; ab V_CY bis V_GY, Breite V_PW (DI = GState)
; Schriftprobe: Rechts steht der Kasten für das große Zeichen DBh,
; die Zeilen enden davor. Kennt GeoWorks die Schrift, zeichnet es
; selbst (pre_geos); sonst zeichnet das Programm die Bitmap-Zeichen
; aus der Datei (pre_file). Gibt es weder das eine noch das andere
; (nur Umriss, nicht installiert), steht ein Hinweis statt einer
; leeren Fläche. Die Texte oben sind die Probezeilen je Größe;
; kürzere Sätze für große Grade, damit sie in die Breite passen.
draw_preview:
 TRACE 'draw_preview'
 ; Kasten rechts für das große Zeichen DBh
 mov ax,[V_PW]
 sub ax,PAD+130
 mov [V_BEST],ax                  ; linker Rand des Kastens
 sub ax,12
 mov [V_GXR],ax                   ; rechte Grenze der Zeilen
 cmp word [V_LOADED],0
 je .own
 jmp pre_geos
.own:
 cmp word [V_PSZ],0
 jne .file
 TEXT_RGB C_SOFT
 mov ax,12
 xor bl,bl
 call set_font
 mov word [V_LH],16
 mov ax,[V_PW]
 sub ax,PAD+8
 mov [V_GXR],ax
 mov es,[V_BSEG]
 push di
 mov di,K_TXT
 mov si,s_nopre
 call copy_cs
 mov byte [es:di],0
 pop di
 mov si,K_TXT
 mov ax,PAD+4
 mov bx,[V_CY]
 call draw_wrapped
 ret
.file:
 jmp pre_file

; ---- GeoWorks zeichnet ----
; GeoWorks zeichnet: Umriss in festen Größen, Bitmap in ihren
; eigenen Größen aufsteigend; jede Zeile nur, wenn sie noch über
; die untere Grenze passt (sample_line meldet CF). Danach Alphabet
; in 18 Punkt oder nächster Bitmap-Größe und das große Zeichen DBh
; im Kasten, beim Umriss in 48 Punkt, sonst in der größten Größe.
; alpha_size und max_size wählen diese Größen aus den Einträgen.
pre_geos:
 mov es,[V_BSEG]
 cmp word [es:K_NOUT],0
 je .bmp
 ; Umriss: feste Größen
 xor si,si
.ol:
 mov al,[cs:out_sizes+si]
 or al,al
 jz .after
 xor ah,ah
 push si
 call sample_line
 pop si
 jc .after
 inc si
 jmp .ol
.bmp:
 ; Bitmap: die eigenen Größen aufsteigend
 xor dx,dx
.bn:
 mov bx,0xffff
 xor si,si
.bl:
 mov es,[V_BSEG]
 cmp si,[es:K_NSZ]
 jae .bg
 push dx
 mov ax,10
 mul si
 pop dx
 push si
 mov si,ax
 mov ax,[es:K_SZ+si+SZ_PT]
 pop si
 cmp ax,dx
 jbe .bx
 cmp ax,bx
 jae .bx
 mov bx,ax
.bx:
 inc si
 jmp .bl
.bg:
 cmp bx,0xffff
 je .after
 push bx
 mov ax,bx
 call sample_line
 pop dx
 jc .after
 jmp .bn
.after:
 TRACE 'alpha'
 ; Alphabet in 18 Punkt (Bitmap: nächste Größe)
 call alpha_size                  ; AX
 mov [V_SIZE],ax
 mov dx,ax
 call set_ffont
 TEXT_RGB C_TEXT
 add word [V_CY],4
 mov si,s_upper
 call alpha_line
 mov si,s_lower
 call alpha_line
 mov si,s_digits
 call alpha_line
.box:
 TRACE 'box'
 ; großes Zeichen DBh
 call box_frame
 mov es,[V_BSEG]
 cmp byte [es:K_CHK+7],0
 je .r
 mov es,[V_BSEG]
 mov dx,48
 cmp word [es:K_NOUT],0
 jne .big
 call max_size
 mov dx,ax
.big:
 TRACE 'big font'
 call set_ffont
 TEXT_RGB C_TEXT
 mov si,s_euro1
 mov ax,[V_BEST]
 add ax,30
 mov bx,[V_TMP2]
 add bx,22
 call text_cs
.r:
 ret

; eine Probezeile in Größe AX (GeoWorks zeichnet) -> CF = kein Platz mehr
; Eine Probezeile mit Größenangabe links: Zeilenhöhe aus dem Grad
; plus Luft; passt sie nicht mehr in die Vorschau, endet die Probe
; hier statt abgeschnitten weiterzulaufen. Der Probesatz wird mit
; wachsendem Grad kürzer gewählt.
sample_line:
 TRACE 'sample_line'
 mov [V_SMP],ax
 mov bx,ax
 shr bx,1
 shr bx,1
 add bx,ax
 add bx,4
 mov [V_LH],bx
 add bx,[V_CY]
 cmp bx,[V_GY]
 jbe .ok
 stc
 ret
.ok:
 ; Größe links
 TEXT_RGB C_SOFT
 mov ax,9
 xor bl,bl
 call set_font
 mov es,[V_BSEG]
 push di
 mov di,K_TXT+190
 mov ax,[V_SMP]
 call put_num
 mov si,s_ptlab
 call copy_cs
 mov byte [es:di],0
 pop di
 mov si,K_TXT+190
 mov ax,PAD
 mov bx,[V_CY]
 mov cx,[V_SMP]
 shr cx,1
 add bx,cx
 sub bx,4
 call text_es
 ; Probe
 mov dx,[V_SMP]
 call set_ffont
 TEXT_RGB C_TEXT
 mov si,s_pangram
 mov ax,[V_SMP]
 cmp ax,18
 jb .t
 mov si,s_pang18
 cmp ax,24
 jb .t
 mov si,s_pang24
 cmp ax,36
 jb .t
 mov si,s_pang36
.t:
 mov ax,PAD+48
 mov bx,[V_CY]
 call text_cs
 mov ax,[V_LH]
 add [V_CY],ax
 clc
 ret

; Zeile CS:SI in der Schrift (Größe V_SIZE, GeoWorks) an PAD+48
alpha_line:
 mov ax,[V_SIZE]
 mov bx,ax
 shr bx,1
 shr bx,1
 add bx,ax
 add bx,4
 mov [V_LH],bx
 add bx,[V_CY]
 cmp bx,[V_GY]
 ja .r
 mov ax,PAD+48
 mov bx,[V_CY]
 call text_cs
 mov ax,[V_LH]
 add [V_CY],ax
.r:
 ret

; Größe für die Alphabetzeilen: Umriss 18, sonst Bitmap nahe 18 -> AX
alpha_size:
 mov es,[V_BSEG]
 mov ax,18
 cmp word [es:K_NOUT],0
 jne .r
 mov word [V_ACCL],0xffff         ; kleinster Abstand
 mov cx,18
 xor si,si
.l:
 cmp si,[es:K_NSZ]
 jae .e
 mov ax,10
 mul si
 mov bx,ax
 mov ax,[es:K_SZ+bx+SZ_PT]
 mov dx,ax
 sub dx,18
 jge .p
 neg dx
.p:
 cmp dx,[V_ACCL]
 jae .n
 mov [V_ACCL],dx
 mov cx,ax
.n:
 inc si
 jmp .l
.e:
 mov ax,cx
.r:
 ret

; größte Bitmap-Größe -> AX
max_size:
 mov es,[V_BSEG]
 xor ax,ax
 xor si,si
.l:
 cmp si,[es:K_NSZ]
 jae .r
 push ax
 mov ax,10
 mul si
 mov bx,ax
 pop ax
 cmp ax,[es:K_SZ+bx+SZ_PT]
 jae .n
 mov ax,[es:K_SZ+bx+SZ_PT]
.n:
 inc si
 jmp .l
.r:
 ret

; Kasten für das große Zeichen: oben bei V_TMP2 (Feldanfang)
; Kasten für das große Zeichen: nur bei genug Breite, sonst gar
; nicht, damit schmale Fenster die Probezeilen behalten.
box_frame:
 mov ax,[V_BEST]
 cmp ax,PAD+200
 jge .ok
 ret
.ok:
 AREA_RGB C_BG
 mov ax,[V_BEST]
 mov bx,[V_TMP2]
 add bx,8
 mov cx,ax
 add cx,120
 mov dx,bx
 add dx,128
 call fill
 LINE_RGB C_LINE
 mov ax,[V_BEST]
 mov bx,[V_TMP2]
 add bx,8
 mov cx,ax
 add cx,120
 mov dx,bx
 add dx,128
 call frame
 TEXT_RGB C_SOFT
 mov ax,9
 xor bl,bl
 call set_font
 mov si,s_box
 mov ax,[V_BEST]
 add ax,6
 mov bx,[V_TMP2]
 add bx,10
 jmp text_cs

; ---- das Programm zeichnet aus der Datei ----
; Aus der Datei zeichnen: Hinweis, welche Bitmap-Größe benutzt wird
; und dass GeoWorks alle Größen erst nach Installieren und Neustart
; zeigt. Dann Probezeilen einfach und, wenn Platz ist, doppelt so
; groß, und das große Zeichen DBh im Kasten mit Vergrößerung aus
; der Zeichenhöhe, begrenzt auf eins bis acht. own_lh rechnet die
; Zeilenhöhe aus der FontBuf-Höhe, own_line zeichnet nur Zeilen,
; die noch in die Vorschau passen.
pre_file:
 TRACE 'pre_file'
 TEXT_RGB C_SOFT
 mov ax,10
 xor bl,bl
 call set_font
 mov es,[V_BSEG]
 push di
 mov di,K_TXT
 mov si,s_fromfile
 call copy_cs
 mov ax,[V_PSZ]
 call put_num
 mov si,s_fromf2
 call copy_cs
 mov byte [es:di],0
 pop di
 mov si,K_TXT
 mov word [V_LH],13
 mov ax,PAD+4
 mov bx,[V_CY]
 call draw_wrapped
 mov [V_CY],bx
 add word [V_CY],6
 ; Schwarz
 AREA_RGB C_TEXT
 mov word [V_GZ],1
 call own_lh                      ; V_LH
 mov si,s_pangram
 call own_line
 mov si,s_upper
 call own_line
 mov si,s_lower
 call own_line
 mov si,s_digits
 call own_line
 ; doppelt so groß, wenn Platz
 mov word [V_GZ],2
 call own_lh
 mov si,s_pangram
 call own_line
 mov si,s_upper
 call own_line
 ; großes Zeichen DBh
 call box_frame
 mov ax,[V_BEST]
 cmp ax,PAD+200
 jl .r
 mov es,[V_BSEG]
 cmp byte [es:K_CHK+7],0
 je .r
 push ds
 mov ds,[V_GSEG]
 mov ax,[0x42]                    ; Höhe in Punkten
 pop ds
 or ax,ax
 jnz .h
 mov ax,16
.h:
 mov bx,ax
 mov ax,100
 xor dx,dx
 div bx
 cmp ax,1
 jge .z1
 mov ax,1
.z1:
 cmp ax,8
 jle .z2
 mov ax,8
.z2:
 mov [V_GZ],ax
 AREA_RGB C_TEXT
 mov ax,[V_BEST]
 add ax,120
 mov [V_GXR],ax
 mov ax,[V_BEST]
 add ax,20
 mov bx,[V_TMP2]
 add bx,26
 mov si,s_euro1
 call render_str
.r:
 ret

; Zeilenhöhe beim eigenen Zeichnen -> V_LH
own_lh:
 push ds
 mov ds,[V_GSEG]
 mov ax,[0x42]
 pop ds
 or ax,ax
 jnz .h
 mov ax,[V_PSZ]
.h:
 add ax,3
 mul word [V_GZ]
 mov [V_LH],ax
 ret

; Zeile CS:SI aus der Datei an PAD+4, V_CY (wenn Platz)
own_line:
 mov bx,[V_CY]
 add bx,[V_LH]
 cmp bx,[V_GY]
 ja .r
 mov ax,PAD+4
 mov bx,[V_CY]
 call render_str
 mov ax,[V_LH]
 add [V_CY],ax
.r:
 ret

; CS:SI mit den Bitmap-Zeichen aus V_GSEG an AX,BX (oben), Vergrößerung
; V_GZ, nicht über V_GXR hinaus. Füllfarbe vorher setzen.
; Zeile aus der Datei zeichnen: Jedes Zeichen wird aus dem Vorschau-
; Block geholt (render_char) und als Rechtecke gemalt (draw_bits).
; Fehlende Zeichen rücken um die mittlere Breite weiter, damit die
; Zeile nicht zusammenfällt. Alle Lagen werden gegen die Blockgröße
; geprüft, bevor gelesen wird; eine kaputte Zeichentabelle malt
; dann nichts statt fremden Speicher. x- und y-Versatz des Zeichens
; werden mitgerechnet, die Vergrößerung V_GZ vervielfacht Punkte
; zu Rechtecken. draw_bits fasst gesetzte Punkte einer Zeile zu
; Läufen zusammen, damit es wenige GrFillRect-Aufrufe gibt.
render_str:
 mov [V_GX],ax
 mov [V_CONTH],bx                 ; Oberkante dieser Zeile
.c:
 mov al,[cs:si]
 or al,al
 jz .r
 push si
 call render_char
 pop si
 inc si
 mov ax,[V_GX]
 cmp ax,[V_GXR]
 jl .c
.r:
 ret

; AL = Zeichen an V_GX, V_CONTH; V_GX weiter
render_char:
 push ds
 mov ds,[V_GSEG]
 mov dx,[0]                       ; Datengröße des Blocks
 mov cl,[0x28]
 mov ch,[0x29]
 mov bx,[5]                       ; mittlere Breite
 cmp al,cl
 jb .adv
 cmp al,ch
 ja .adv
 sub al,cl
 xor ah,ah
 mov si,ax
 shl si,1
 shl si,1
 shl si,1
 add si,0x47
 lea ax,[si+8]
 cmp ax,dx
 ja .adv
 mov bx,[si+3]                    ; Breite
 mov ax,[si]                      ; Lage der Daten
 test byte [si+5],0x08
 jnz .adv
 cmp ax,0x47
 jb .adv
 mov si,ax
 mov al,[si]                      ; Bildbreite
 xor ah,ah
 mov cx,ax
 add ax,7
 shr ax,1
 shr ax,1
 shr ax,1
 mov [cs:g_bpr],ax
 mov [cs:g_pw],cx
 mov al,[si+1]
 xor ah,ah
 mov [cs:g_nr],ax
 mul word [cs:g_bpr]
 add ax,si
 add ax,4
 cmp ax,[0]                       ; Datengröße des Blocks
 ja .adv
 mov al,[si+2]
 cbw
 mov [cs:g_yo],ax
 mov al,[si+3]
 cbw
 mov [cs:g_xo],ax
 add si,4
 pop ds
 push bx
 call draw_bits                   ; ES:SI? nein: V_GSEG:SI
 pop bx
 jmp .adv2
.adv:
 pop ds
.adv2:
 mov ax,bx
 mul word [V_GZ]
 add [V_GX],ax
 ret

g_bpr: dw 0
g_pw:  dw 0
g_nr:  dw 0
g_yo:  dw 0
g_xo:  dw 0
g_row: dw 0
g_x:   dw 0

; Zeilenbits ab V_GSEG:SI als Rechtecke
draw_bits:
 mov word [cs:g_row],0
.row:
 mov ax,[cs:g_row]
 cmp ax,[cs:g_nr]
 jae .r
 mov word [cs:g_x],0
.scan:
 mov ax,[cs:g_x]
 cmp ax,[cs:g_pw]
 jae .nextrow
 call gbit
 jnz .run
 inc word [cs:g_x]
 jmp .scan
.run:
 mov bx,[cs:g_x]                  ; Anfang
.rl:
 inc word [cs:g_x]
 mov ax,[cs:g_x]
 cmp ax,[cs:g_pw]
 jae .re
 call gbit
 jnz .rl
.re:
 ; Rechteck: x von BX bis g_x, Zeile g_row
 push si
 mov ax,bx
 add ax,[cs:g_xo]
 imul word [V_GZ]
 add ax,[V_GX]
 push ax                          ; links
 mov ax,[cs:g_x]
 add ax,[cs:g_xo]
 imul word [V_GZ]
 add ax,[V_GX]
 mov cx,ax                        ; rechts
 mov ax,[cs:g_row]
 add ax,[cs:g_yo]
 imul word [V_GZ]
 add ax,[V_CONTH]
 mov bx,ax                        ; oben
 mov dx,ax
 add dx,[V_GZ]                    ; unten
 pop ax
 call fill
 pop si
 jmp .scan
.nextrow:
 add si,[cs:g_bpr]
 inc word [cs:g_row]
 jmp .row
.r:
 ret

; Bit g_x der Zeile V_GSEG:SI -> ZF = 0 wenn gesetzt
gbit:
 push bx
 push cx
 push ds
 mov ds,[V_GSEG]
 mov bx,ax
 mov cl,3
 shr bx,cl
 mov cl,al
 and cl,7
 mov al,0x80
 shr al,cl
 test [si+bx],al
 pop ds
 pop cx
 pop bx
 ret
