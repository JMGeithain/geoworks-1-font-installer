; SPDX-License-Identifier: Apache-2.0
; Font-Installer: Probeblatt drucken (PrintControl der Spool-Bibliothek,
; wie GWTEST und der PDF-Betrachter). Der Druckdialog schickt 0x0C02 mit
; CX:DX = PrintControl, BP = GString.

%define PC_CHUNK  0x40      ; PrintControl im Oberflächenblock (postbuild.pl)

%ifdef ENGLISH
s_ptitle: db 'Font sample',0
%else
s_ptitle: db 'Schriftprobe',0
%endif
%ifdef ENGLISH
s_pdone:  db 'The sample sheet was sent to the printer.',0
%else
s_pdone:  db 'Das Probeblatt ging an den Drucker.',0
%endif
%ifdef ENGLISH
s_tab:    db 'Character table (20h to FFh)',0
%else
s_tab:    db 'Zeichentabelle (20h bis FFh)',0
%endif
%ifdef ENGLISH
s_docname: db 'Font sample',0
%else
s_docname: db 'Schriftprobe',0
%endif

; Seitenbereich 1..1 für den Druckdialog
; Probeblatt über den PrintControl: Seitenbereich eins bis eins,
; pc_call schickt Nachrichten an den gemerkten PrintControl.
; print_docname beantwortet die Frage nach dem Dokumentnamen mit
; Schriftprobe plus Schriftname, begrenzt auf den Puffer.
; menu_print holt Ränder und Papiergröße, rechnet die bedruckbare
; Fläche, setzt den Ursprung auf die Ränder und zeichnet mit
; denselben Routinen wie der Bildschirm (V_PRN, V_PW, V_GY als
; Papiergrenzen). Ohne geladene Schrift endet der Auftrag leer.
; Fertig wird dem PrintControl immer gemeldet, auch wenn das
; Programm noch nicht bereit war, damit der Druckdialog nicht hängt.
set_print_range:
 push si
 push di
 mov bx,UI_RES
 KCALL 150
 mov si,PC_CHUNK
 mov cx,1
 mov dx,1
 mov ax,0x6005
 xor di,di                        ; senden, keine Antwort
 KCALL 169
 pop di
 pop si
 ret

; ObjMessage (call) an den PrintControl: AX Nachricht, CX DX BP Werte
pc_call:
 push si
 push di
 mov es,[V_BSEG]
 mov bx,[es:K_PCH]
 mov si,[es:K_PCC]
 mov di,0x8080
 KCALL 169
 pop di
 pop si
 ret

; der PrintControl fragt nach dem Namen des Dokuments
print_docname:
 call ready
 jnc .go
 retf
.go:
 mov es,[V_BSEG]
 mov [es:K_PCH],cx
 mov [es:K_PCC],dx
 push bp
 mov di,K_DOCN
 mov si,s_docname
 call copy_cs
 cmp word [es:K_HAVE],0
 je .z
 mov al,' '
 stosb
 mov si,K_FACE
.c:
 mov al,[es:si]
 or al,al
 jz .z
 cmp di,K_DOCN+30
 jae .z
 stosb
 inc si
 jmp .c
.z:
 mov byte [es:di],0
 pop ax                           ; Antwort-Nachricht
 mov cx,[V_BSEG]
 mov dx,K_DOCN
 call pc_call
 retf

menu_print:
 call ready
 jnc .go
 mov bx,cx                        ; nicht bereit: Auftrag nur beenden
 mov si,dx
 mov ax,0x25a
 mov di,0x8080
 KCALL 169
 retf
.go:
 mov es,[V_BSEG]
 mov [es:K_PCH],cx
 mov [es:K_PCC],dx
 mov [es:K_PGS],bp
 mov ax,0x6016                    ; Ränder -> AX links, CX oben, DX rechts, BP unten
 call pc_call
 mov es,[V_BSEG]
 mov [es:K_PML],ax
 mov [es:K_PMT],cx
 add dx,ax
 add bp,cx
 push dx                          ; links + rechts
 push bp                          ; oben + unten
 mov ax,0x6012                    ; Papier -> CX, DX
 call pc_call
 pop bp
 pop bx
 mov es,[V_BSEG]
 mov [es:K_PPW],cx
 mov [es:K_PPH],dx
 sub cx,bx
 mov [V_PW],cx                    ; bedruckbare Breite
 sub dx,bp
 mov [V_GY],dx                    ; bedruckbare Höhe
 mov cx,[es:K_PPW]
 mov dx,[es:K_PPH]
 mov ax,0x6009                    ; Dokumentgröße: ein Blatt
 call pc_call
 mov es,[V_BSEG]
 mov di,[es:K_PGS]
 mov dx,[es:K_PML]
 xor cx,cx
 mov bx,[es:K_PMT]
 xor ax,ax
 KCALL 310                        ; GrApplyTranslation
 mov es,[V_BSEG]
 mov di,[es:K_PGS]
 mov word [V_PRN],1
 cmp word [es:K_HAVE],0
 je .end
 call print_sheet
.end:
 mov word [V_PRN],0
 mov ax,0x25a                     ; fertig
 call pc_call
 mov si,s_pdone
 mov ax,0
 call set_msg
 call repaint
 retf

; DI = GString, V_PW Breite, V_GY Höhe
; Blattaufbau: Titel, Kopf mit allen Angaben, Schriftprobe und
; unten die Zeichentabelle; für die Tabelle wird Platz freigehalten,
; indem die Vorschau-Grenze vorher angehoben wird. char_table malt
; alle Zeichen von 20h bis FFh in 14 Reihen zu 16, durch GeoWorks,
; wenn es die Schrift kennt, sonst aus der Datei, sonst gar nicht.
; Zellenbreite aus der Papierbreite, höchstens 32 Punkte.
print_sheet:
 ; Kopf: "Schriftprobe" klein, dann alle Angaben
 TEXT_RGB C_SOFT
 mov ax,10
 xor bl,bl
 call set_font
 mov si,s_ptitle
 xor ax,ax
 xor bx,bx
 call text_cs
 LINE_RGB C_LINE
 xor ax,ax
 mov bx,14
 mov cx,[V_PW]
 mov dx,14
 call frame
 mov word [V_CY],20
 call draw_info
 ; Platz für die Zeichentabelle unten freihalten
 mov ax,[V_GY]
 sub ax,14*22+34
 push ax
 mov ax,[V_CY]
 add ax,6
 mov [V_TMP2],ax
 mov [V_CY],ax
 pop ax
 mov [V_GY],ax
 call draw_preview
 ; Zeichentabelle
 mov ax,[V_GY]
 add ax,10
 mov [V_CY],ax
 TEXT_RGB C_HEAD
 mov ax,12
 xor bl,bl
 call set_font
 mov si,s_tab
 xor ax,ax
 mov bx,[V_CY]
 call text_cs
 add word [V_CY],20
 call char_table
 ret

; 14 Reihen zu 16 Zeichen (20h..FFh) ab V_CY
char_table:
 mov ax,[V_PW]
 mov cl,4
 shr ax,cl
 cmp ax,32
 jbe .w
 mov ax,32
.w:
 mov [V_BPT],ax                   ; Zellenbreite
 cmp word [V_LOADED],0
 jne .geos
 cmp word [V_PSZ],0
 jne .own
 ret
.geos:
 call alpha_size
 cmp ax,14
 jbe .s
 mov ax,14
.s:
 mov dx,ax
 call set_ffont
 TEXT_RGB C_TEXT
 jmp .grid
.own:
 AREA_RGB C_TEXT
 mov word [V_GZ],1
 mov ax,[V_PW]
 mov [V_GXR],ax
.grid:
 mov word [V_BEST],0x20
.cell:
 mov ax,[V_BEST]
 cmp ax,0x100
 jae .r
 ; Spalte und Reihe
 sub ax,0x20
 mov bx,ax
 and ax,15
 mul word [V_BPT]
 mov [V_GX],ax
 mov ax,bx
 mov cl,4
 shr ax,cl
 mov cx,22
 mul cx
 add ax,[V_CY]
 mov bx,ax
 mov ax,[V_BEST]
 cmp word [V_LOADED],0
 je .ownc
 mov es,[V_BSEG]
 mov [es:K_TXT+196],al
 mov byte [es:K_TXT+197],0
 mov si,K_TXT+196
 mov ax,[V_GX]
 add ax,4
 call text_es
 jmp .n
.ownc:
 mov [V_CONTH],bx
 mov dx,[V_GX]
 add dx,4
 mov [V_GX],dx
 call render_char
.n:
 inc word [V_BEST]
 jmp .cell
.r:
 ret
