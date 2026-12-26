; SPDX-License-Identifier: Apache-2.0
; Font-Installer: Fenster "Info über Font-Installer" (Muster: BeispielApp 2.4,
; wie in Translator und Net). Ein GenSummons mit einer kleinen GenView fester
; Größe; der Prozess zeichnet Name, Version, JME-Logo und Copyright selbst,
; jede Zeile mit den Berkeley-Breiten mittig. Schließen: OK (Zustand 0x80
; schließt), Eingabe oder ESC (OK-Beschriftung mit Byte 0xFE).

%define D_INFO    0xA6      ; GenSummons "Info über Font-Installer" (postbuild.pl)
%define INFO_W    260       ; Zeichenfläche im Fenster
%define INFO_H    258

; Methode 0x0C05 (Menü Datei und Knopf Info)
; Info-Fenster: öffnen und schließen über den GenSummons, V_INFO
; merkt den Zustand für view_exposed und ESC. info_exposed zeichnet
; nur, wenn das Fenster zur festen Info-Größe passt; ein deutlich
; größeres Fenster gilt als neues Hauptfenster und zeichnet die
; Seite. Hauptmaße werden gerettet und wiederhergestellt, damit
; die Hauptansicht danach unverändert weiterzeichnet.
; paint_info zeichnet Name, Version, Logo und Zeilen mittig mit den
; Berkeley-Breiten (center_cs); die Maße sind von Hand gesetzt.
menu_info:
 call open_info
 retf

open_info:
 mov word [V_INFO],1
 mov ax,0x4197                    ; MSG_GEN_INTERACTION_INITIATE
 jmp info_dlg
close_info:
 mov word [V_INFO],0
 mov ax,0x419a                    ; MSG_GEN_INTERACTION_DISMISS
info_dlg:
 push si
 mov si,D_INFO
 call ui_call
 pop si
 ret

; CX = Fenster der Info-Ansicht (die Maße der Hauptansicht bleiben)
info_exposed:
 push word [V_FW]
 push word [V_FH]
 push word [V_OX]
 push word [V_OY]
 push cx
 mov di,cx
 KCALL 211                        ; GrCreateState
 KCALL 446                        ; GrBeginUpdate
 call get_bounds
 pop cx
 cmp word [V_FW],INFO_W+8
 ja .big
 cmp word [V_FH],INFO_H+8
 ja .big
 call paint_info
 pop word [V_OY]
 pop word [V_OX]
 pop word [V_FH]
 pop word [V_FW]
 jmp .end
.big:                             ; zu groß: doch ein neues Hauptfenster
 add sp,8
 mov [V_WIN],cx
 call paint
.end:
 KCALL 447                        ; GrEndUpdate
 KCALL 212                        ; GrDestroyState
 retf

paint_info:
 AREA_RGB 170,170,170             ; Dialoggrau (Motif)
 xor ax,ax
 xor bx,bx
 mov cx,[V_FW]
 mov dx,[V_FH]
 call fill
 TEXT_RGB 0,0,0
 mov ax,14
 xor bl,bl
 call set_font
 mov si,s_iname
 mov bx,6
 call center_cs
 mov ax,12
 xor bl,bl
 call set_font
 mov si,s_iver
 mov bx,28
 call center_cs
 ; Logo 72 x 72 in der Mitte
 mov ax,[V_FW]
 sub ax,72
 sar ax,1
 mov bx,52
 push di
 push ds
 push cs
 pop ds
 mov si,logo_bmp
 xor dx,dx                        ; kein Rückruf
 xor cx,cx
 KCALL 326                        ; GrDrawBitmap
 pop ds
 pop di
 mov si,s_icopy
 mov bx,132
 call center_cs
 mov si,s_iauth
 mov bx,150
 call center_cs
 mov ax,10
 xor bl,bl
 call set_font
 mov si,s_idesc1
 mov bx,180
 call center_cs
 mov si,s_idesc2
 mov bx,195
 call center_cs
 mov si,s_imodel
 mov bx,210
 call center_cs
 mov si,s_ilic
 mov bx,225
 jmp center_cs

; CS:SI mit Null am Ende, mittig in Zeile BX (Breiten der gesetzten Größe)
center_cs:
 push bx
 xor dx,dx
 push si
.w:
 mov al,[cs:si]
 or al,al
 jz .e
 call char_w
 add dx,ax
 inc si
 jmp .w
.e:
 pop si
 pop bx
 mov ax,[V_FW]
 sub ax,dx
 sar ax,1
 jns .x
 xor ax,ax
.x:
 jmp text_cs

%ifdef ENGLISH
s_iname:  db 'Font Installer',0
%else
s_iname:  db 'Font-Installer',0
%endif
s_iver:   db 'Version 1.6',0
s_icopy:  db '2026 ',0xA9,' by M',0x9A,'llerjaner',0
s_iauth:  db 'Johannes M',0x9A,'ller, Syhra',0
%ifdef ENGLISH
s_idesc1: db 'View, check, install and delete',0
%else
s_idesc1: db 'Schriften f',0x9f,'r GeoWorks 1 ansehen,',0
%endif
%ifdef ENGLISH
s_idesc2: db 'fonts for GeoWorks 1',0
%else
s_idesc2: db 'pr',0x9f,'fen, installieren und l',0x9a,'schen',0
%endif
%ifdef ENGLISH
s_imodel: db 'Model: Font Viewer (FreeGEOS)',0
%else
s_imodel: db 'Vorbild: Font Viewer (FreeGEOS)',0
%endif
%ifdef ENGLISH
s_ilic:   db 'Apache License 2.0',0
%else
s_ilic:   db 'Apache-Lizenz 2.0',0
%endif
