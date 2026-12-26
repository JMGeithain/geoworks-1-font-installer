; SPDX-License-Identifier: Apache-2.0
; Testfassung: jeder TRACE-Punkt hängt eine Zeile mit allen Registern an
; GEOWORKS\FITRACE.TXT an (Datei wird jedes Mal geschlossen, übersteht also
; einen Absturz). Abschalten: %define TRACE_ON entfernen.

%ifdef TRACE_ON
tr_name: db 'FITRACE.TXT',0
tr_hex:  db '0123456789ABCDEF'
tr_buf:  times 80 db 0

; Spurhilfe nur für die Testfassung (TRACE_ON): trace_reset leert
; die Spurdatei, trace_cs hängt je TRACE-Punkt eine Zeile mit Text
; und Registern an und schließt die Datei jedes Mal, damit die Spur
; einen Absturz übersteht. Der Text steht hinter dem Aufruf im Code;
; die Rücksprungadresse wird hinter ihn gestellt. In der normalen
; Fassung ist TRACE leer und diese Datei enthält keinen Code.
trace_reset:
 push ax
 push bx
 push cx
 push dx
 push ds
 KCALL 73
 mov ax,0
 KCALL 76
 push cs
 pop ds
 mov dx,tr_name
 mov ax,0x00c1                    ; anlegen/kürzen
 xor cx,cx
 KCALL 53
 jc .p
 mov bx,ax
 mov al,0
 KCALL 54
.p:
 KCALL 74
 pop ds
 pop dx
 pop cx
 pop bx
 pop ax
 ret

trace_cs:
 push bp
 mov bp,sp
 pushf
 push ax
 push bx
 push cx
 push dx
 push si
 push di
 push ds
 push es
 ; Text aus CS hinter dem Aufruf
 mov si,[bp+2]
 mov di,si
.l:
 cmp byte [cs:di],0
 je .e
 inc di
 jmp .l
.e:
 mov cx,di
 sub cx,si
 inc di
 mov [bp+2],di
 ; Zeile bauen: Text + " AX=.... BX=.... CX=.... DX=.... SI=.... DI=.... DS=.... ES=.... SP=...."
 push cs
 pop es
 mov di,tr_buf
.c:
 jcxz .cd
 mov al,[cs:si]
 mov [cs:di],al
 inc si
 inc di
 dec cx
 cmp di,tr_buf+30
 jb .c
.cd:
 mov bx,bp
 sub bx,4                         ; AX
 mov cx,8
.r:
 mov byte [cs:di],' '
 inc di
 mov ax,[ss:bx]
 call tr_h4
 sub bx,2
 loop .r
 mov byte [cs:di],' '
 inc di
 mov ax,bp
 call tr_h4
 mov word [cs:di],0x0a0d
 add di,2
 sub di,tr_buf
 mov [cs:tr_len],di
 ; anhängen
 KCALL 73
 mov ax,0
 KCALL 76
 push cs
 pop ds
 mov dx,tr_name
 mov ax,0x01c1                    ; anlegen ohne Kürzen
 xor cx,cx
 KCALL 53
 jc .pop
 mov bx,ax
 push bx
 mov al,2
 xor cx,cx
 xor dx,dx
 KCALL 60                         ; ans Ende
 pop bx
 push bx
 push cs
 pop ds
 mov dx,tr_buf
 mov cx,[cs:tr_len]
 mov al,0
 KCALL 59
 pop bx
 mov al,0
 KCALL 54
.pop:
 KCALL 74
 pop es
 pop ds
 pop di
 pop si
 pop dx
 pop cx
 pop bx
 pop ax
 popf
 pop bp
 ret
tr_len: dw 0
tr_h4:
 push cx
 mov cx,4
.h:
 push cx
 mov cl,4
 rol ax,cl
 pop cx
 push ax
 push bx
 mov bx,ax
 and bx,15
 mov al,[cs:tr_hex+bx]
 mov [cs:di],al
 inc di
 pop bx
 pop ax
 loop .h
 pop cx
 ret
%endif
