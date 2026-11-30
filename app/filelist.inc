; SPDX-License-Identifier: Apache-2.0
; Font-Installer: Dateiliste (Datei > Öffnen), übernommen aus GeoMaler
; (dort aus dem PDF-Betrachter) und auf *.FNT umgestellt.
;
; FileEnum-Block auf dem Stapel (FileEnum nimmt die 30h Bytes wieder ab):
;   +0 Suchart  +1 0x4000  +3 0x20  +4 fptr Ordner  +8 Laufwerk
;   +12h fptr Ergebnis  +16h höchstens  +2Ah überspringen
; zurück: CF Fehler, BX Einträge (je ENT_SIZE Bytes), DX = es gibt mehr

; Liste von GEOWORKS\FONT
list_fontdir:
 mov es,[V_BSEG]
 mov ax,[es:K_FDISK]
 mov [V_DISK],ax
 mov si,K_FDIR
 mov di,K_DIR
.c:
 mov al,[es:si]
 mov [es:di],al
 inc si
 inc di
 or al,al
 jnz .c
 mov word [V_MODE],1
 call list_dir
 ret

; Datei > Öffnen: Liste im Ordner der gezeigten Schrift, sonst FONT
start_list:
 mov es,[V_BSEG]
 cmp word [es:K_HAVE],0
 je list_fontdir
 mov ax,[es:K_CDISK]
 mov [V_DISK],ax
 mov si,K_CDIR
 mov di,K_DIR
.c:
 mov al,[es:si]
 mov [es:di],al
 inc si
 inc di
 or al,al
 jnz .c
 mov word [V_MODE],1
 call list_dir
 jnc .r
 jmp list_fontdir
.r:
 ret

; K_DIR auflisten: "[..]", Ordner, dann die .FNT-Dateien, je sortiert
list_dir:
 mov es,[V_BSEG]
 mov word [es:K_LCLK],0xffff
 mov word [V_NROW],0
 mov word [V_LSEL],0
 mov word [V_LTOP],0
 mov es,[V_BSEG]
 mov si,K_DIR
.ln:
 cmp byte [es:si],0
 je .le
 inc si
 jmp .ln
.le:
 sub si,K_DIR
 cmp si,1
 jbe .noparent
 mov di,K_NAMES
 mov word [es:di],'[.'
 mov word [es:di+2],'.]'
 mov byte [es:di+4],0
 mov byte [es:di+NAME_TY],2
 mov word [V_NROW],1
.noparent:
 mov al,1
 call enum_pass
 jc .r
 mov al,2
 call enum_pass
 ; die gezeigte Schrift vorwählen
 call preselect
 clc
.r:
 ret

preselect:
 mov es,[V_BSEG]
 cmp word [es:K_HAVE],0
 je .r
 xor dx,dx
.l:
 cmp dx,[V_NROW]
 jae .r
 mov ax,dx
 mov cl,4
 shl ax,cl
 add ax,K_NAMES
 mov si,ax
 cmp byte [es:si+NAME_TY],0
 jne .n
 mov di,K_NAME
 call streq_es
 jne .n
 mov [V_LSEL],dx
 ret
.n:
 inc dx
 jmp .l
.r:
 ret

; AL = Durchgang (1 Ordner, 2 Schriften)
enum_pass:
 mov es,[V_BSEG]
 mov [es:K_PASS],al
 push word [V_NROW]
 mov word [es:K_SKIP],0
 call file_enum
 jc .err
.more:
 mov [V_NENT],bx
 push dx
 call collect_rows
 pop dx
 or dx,dx
 jz .sort
 cmp word [V_NENT],0              ; Schutz: nichts mehr gekommen
 je .sort
 cmp word [V_NENT],MAX_ENT
 ja .sort
 mov es,[V_BSEG]
 mov ax,[es:K_SKIP]
 add ax,[V_NENT]
 mov [es:K_SKIP],ax
 call file_enum
 jnc .more
.sort:
 pop bx
 mov dx,[V_NROW]
 call sort_rows
 clc
 ret
.err:
 pop bx
 stc
 ret

; Zeilen BX .. DX-1 nach Namen sortieren
sort_rows:
 push ds
 mov ds,[V_BSEG]
 push ds
 pop es
.outer:
 mov ax,bx
 inc ax
 cmp ax,dx
 jae .done
.inner:
 cmp ax,dx
 jae .next
 push ax
 push bx
 push dx
 mov cl,4
 shl ax,cl
 shl bx,cl
 add ax,K_NAMES
 add bx,K_NAMES
 mov si,bx
 mov di,ax
.cmp:
 mov cl,[si]
 cmp cl,[di]
 ja .swap
 jb .keep
 or cl,cl
 jz .keep
 inc si
 inc di
 jmp .cmp
.swap:
 mov si,bx
 mov di,ax
 mov cx,NAME_SZ/2
.sw:
 mov ax,[si]
 xchg ax,[di]
 mov [si],ax
 inc si
 inc si
 inc di
 inc di
 loop .sw
.keep:
 pop dx
 pop bx
 pop ax
 inc ax
 jmp .inner
.next:
 inc bx
 jmp .outer
.done:
 pop ds
 ret

; FileEnum von K_DIR nach K_ENT. CF = Fehler, BX = Einträge
file_enum:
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
 mov word [bp+4],K_DIR
 mov ax,[V_BSEG]
 mov [bp+6],ax
 mov ax,[V_DISK]
 mov [bp+8],ax
 mov word [bp+0x12],K_ENT
 mov ax,[V_BSEG]
 mov [bp+0x14],ax
 mov word [bp+0x16],MAX_ENT
 mov es,[V_BSEG]
 mov ax,[es:K_SKIP]
 mov [bp+0x2a],ax
 KCALL 65                         ; FileEnum (nimmt den Block ab)
 pop bp
 ret

; die FileEnum-Einträge dieses Durchgangs an die Liste hängen
collect_rows:
 push ds
 mov cx,[V_NENT]
 cmp cx,MAX_ENT
 jbe .c1
 xor cx,cx
.c1:
 mov dx,[V_NROW]
 mov ds,[V_BSEG]
 push ds
 pop es
 xor si,si
.e:
 cmp si,cx
 jae .d
 cmp dx,MAX_ROW
 jae .d
 push si
 push cx
 mov ax,si
 call name_ofs
 mov bx,ax
 cmp byte [bx],'.'
 je .no
 cmp byte [bx],0
 je .no
 mov ax,si
 push dx
 mov cx,ENT_SIZE
 mul cx
 pop dx
 mov di,ax
 xor ax,ax
 test byte [K_ENT+di],0x10
 jz .f
 inc al
.f:
 xor di,di
.n:
 cmp di,12
 jae .end
 cmp byte [bx+di],0
 je .end
 inc di
 jmp .n
.end:
 cmp byte [K_PASS],1
 jne .fnt
 or al,al
 jz .no
 jmp .take
.fnt:
 or al,al
 jnz .no
 push ax
 call is_fnt
 pop ax
 jc .no
 xor al,al
.take:
 push ax
 mov cx,di
 mov ax,dx
 push cx
 mov cl,4
 shl ax,cl
 pop cx
 add ax,K_NAMES
 mov di,ax
 pop ax
 mov [di+NAME_TY],al
 or al,al
 jz .cp
 mov byte [di],'['
 inc di
.cp:
 mov si,bx
 rep movsb
 or al,al
 jz .z
 mov byte [di],']'
 inc di
.z:
 mov byte [di],0
 inc dx
.no:
 pop cx
 pop si
 inc si
 jmp .e
.d:
 pop ds
 mov [V_NROW],dx
 ret

; ----------------------------------------------------------------------
; Zeichnen der Liste (DI = GState)
; ----------------------------------------------------------------------
paint_list:
 AREA_RGB C_PANEL
 mov ax,8
 mov bx,8
 mov cx,[V_FW]
 sub cx,8
 mov dx,[V_FH]
 sub dx,8
 call fill
 TEXT_RGB C_HEAD
 mov ax,12
 xor bl,bl
 call set_font
 mov si,s_ltitle
 mov ax,16
 mov bx,12
 call text_cs
 mov ax,[V_TMP]                   ; Breite des Titels (text_cs)
 add ax,22
 push ax
 TEXT_RGB C_TEXT
 pop ax
 mov es,[V_BSEG]
 mov si,K_DIR
 mov bx,12
 call text_es
 mov ax,9
 xor bl,bl
 call set_font
 TEXT_RGB C_SOFT
 mov si,s_lhint
 mov ax,16
 mov bx,28
 call text_cs
 mov ax,12
 xor bl,bl
 call set_font
 cmp word [V_NROW],0
 jne .rows
 TEXT_RGB C_TEXT
 mov si,s_none
 mov ax,16
 mov bx,LIST_Y
 call text_cs
 jmp .msg
.rows:
 call list_clamp
 mov si,[V_LTOP]
.r:
 cmp si,[V_NROW]
 jae .msg
 mov ax,si
 sub ax,[V_LTOP]
 mov cx,ROW_H
 mul cx
 add ax,LIST_Y
 mov bx,ax
 mov dx,bx
 add dx,ROW_H+ROW_H+8
 cmp dx,[V_FH]
 ja .msg
 push si
 push bx
 cmp si,[V_LSEL]
 jne .plain
 AREA_RGB C_SEL
 pop bx
 push bx
 mov ax,12
 mov cx,[V_FW]
 sub cx,12
 mov dx,bx
 add dx,ROW_H
 call fill
 TEXT_RGB C_PANEL
 jmp .name
.plain:
 TEXT_RGB C_TEXT
.name:
 pop bx
 pop si
 push si
 mov ax,si
 mov cl,4
 shl ax,cl
 add ax,K_NAMES
 mov si,ax
 mov ax,20
 mov es,[V_BSEG]
 inc bx
 call text_es
 pop si
 inc si
 jmp .r
.msg:
 call paint_msg_bottom
 ret
s_ltitle: db 'Ordner:',0
s_none:   db 'Hier gibt es keine Ordner und keine Schriftdateien (*.FNT).',0
s_lhint:  db 'Doppelklick oder Eingabe ',0x9a,'ffnet  ',0xe1,'  [..] oder R',0x9f,'cktaste: Ordner h',0x9a,'her  ',0xe1,'  Esc: zur',0x9f,'ck',0

; Auswahl sichtbar halten
list_clamp:
 mov ax,[V_FH]
 sub ax,LIST_Y+ROW_H+ROW_H+8
 jg .p
 mov ax,ROW_H
.p:
 xor dx,dx
 mov cx,ROW_H
 div cx
 or ax,ax
 jnz .v
 inc ax
.v:
 mov bx,[V_LSEL]
 cmp bx,[V_LTOP]
 jae .t1
 mov [V_LTOP],bx
.t1:
 mov cx,[V_LTOP]
 add cx,ax
 cmp bx,cx
 jb .t2
 sub bx,ax
 inc bx
 mov [V_LTOP],bx
.t2:
 ret

; gewählten Eintrag öffnen: Schrift, Ordner oder Ordner darüber
open_selected:
 cmp word [V_NROW],0
 jne .go
 ret
.go:
 mov ax,[V_LSEL]
 mov cl,4
 shl ax,cl
 add ax,K_NAMES
 mov bx,ax
 mov es,[V_BSEG]
 mov al,[es:bx+NAME_TY]
 cmp al,1
 je .folder
 cmp al,2
 jne .file
 jmp go_parent
.file:
 mov si,bx
 mov di,K_NAME
.c1:
 mov al,[es:si]
 mov [es:di],al
 inc si
 inc di
 or al,al
 jnz .c1
 mov si,K_DIR
 mov di,K_LPATH
.c2:
 mov al,[es:si]
 mov [es:di],al
 inc si
 inc di
 or al,al
 jnz .c2
 mov ax,[V_DISK]
 mov [es:K_LDISK],ax
 call load_font                   ; Fehler: Meldung, Liste bleibt
 ret
.folder:
 mov di,K_DIR
.f1:
 cmp byte [es:di],0
 je .f2
 inc di
 jmp .f1
.f2:
 cmp di,K_DIR+110
 ja .r
 mov dx,di
 cmp byte [es:di-1],'\'
 je .f3
 mov byte [es:di],'\'
 inc di
.f3:
 inc bx
.f4:
 mov al,[es:bx]
 cmp al,']'
 je .f5
 or al,al
 je .f5
 mov [es:di],al
 inc di
 inc bx
 jmp .f4
.f5:
 mov byte [es:di],0
 push dx
 call list_dir
 pop dx
 jnc .r
 mov es,[V_BSEG]
 mov di,dx
 mov byte [es:di],0
 call list_dir
.r:
 ret

; K_DIR eine Ebene höher und auflisten
go_parent:
 mov es,[V_BSEG]
 mov di,K_DIR
 xor bx,bx
.p1:
 mov al,[es:di]
 or al,al
 jz .p2
 cmp al,'\'
 jne .p3
 mov bx,di
.p3:
 inc di
 jmp .p1
.p2:
 or bx,bx
 jnz .p5
 cmp byte [es:K_DIR],0
 je .r
 mov word [es:K_DIR],'\'
 jmp .p6
.p5:
 cmp bx,K_DIR
 jne .p4
 cmp byte [es:K_DIR+1],0
 je .r
 inc bx
.p4:
 mov byte [es:bx],0
.p6:
 call list_dir
.r:
 ret
