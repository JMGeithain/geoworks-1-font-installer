; SPDX-License-Identifier: Apache-2.0
; Font-Installer: das echte Fragefenster (zeichnet Motif oder CUA selbst).
; Aufbau wie das Eingabefenster von GeoZeit (dort nach GeoPlanner):
; GenSummons mit einer Textanzeige für die Frage und den Knöpfen Ja/Nein.
; Die Chunk-Nummern müssen zu tools/postbuild.pl passen.
;   0x2200  Text ersetzen, DX:BP = Text mit Null am Ende, CX = 0
;   0x4197  Fenster öffnen
;   0x419A  Fenster schließen
; ObjMessage = Kernel 169 (AX Nachricht, BX:SI Objekt, DI 0x80C0 = call),
; GeodeGetResourceHandle = Kernel 150.

%define UI_RES     3        ; Oberflächenblock
%define D_DLG      0xA8     ; Fragefenster (GenSummons, Klasse 84)
%define D_PROMPT   0xAE     ; Frage (GenTextDisplay, Klasse 85)

; AX Nachricht, SI Chunk im Oberflächenblock, CX/DX/BP Werte
ui_call:
 push bx
 push di
 push ax
 mov bx,UI_RES
 KCALL 150                        ; GeodeGetResourceHandle -> BX
 pop ax
 mov di,0x80c0
 KCALL 169                        ; ObjMessage (call)
 pop di
 pop bx
 ret

; Frage V_ASK stellen
open_ask:
 mov es,[V_BSEG]
 mov di,K_ASKT
 mov ax,[V_ASK]
 cmp ax,Q_COPY
 je .copy
 cmp ax,Q_DELETE
 je .del
 ret
.copy:
 cmp word [es:K_SAME],2
 jne .c1
 mov si,q_repl1
 call copy_cs
 mov si,K_NAME
 call cat_es
 mov si,q_repl2
 call copy_cs
 call put_face
 mov si,q_repl3
 call copy_cs
 jmp .c2
.c1:
 mov si,q_copy1
 call copy_cs
 call put_face
 mov si,q_copy2
 call copy_cs
 mov si,K_NAME
 call cat_es
 mov si,q_copy3
 call copy_cs
.c2:
 cmp byte [es:K_IDF],0
 je .c3
 mov si,q_id1
 call copy_cs
 mov si,K_IDF
 call cat_es
 mov si,q_id2
 call copy_cs
.c3:
 mov si,q_restart
 call copy_cs
 jmp .go
.del:
 cmp word [es:K_INST],1
 je .d1
 mov si,q_delc1
 call copy_cs
 mov si,K_NAME
 call cat_es
 mov si,q_delc2
 call copy_cs
 jmp .d2
.d1:
 mov si,q_copy1
 call copy_cs
 call put_face
 mov si,q_copy2
 call copy_cs
 mov si,K_NAME
 call cat_es
 mov si,q_del1
 call copy_cs
.d2:
 mov si,q_del2
 call copy_cs
.go:
 mov byte [es:di],0
 mov dx,[V_BSEG]
 mov bp,K_ASKT
 mov si,D_PROMPT
 mov ax,0x2200
 xor cx,cx
 call ui_call
 mov ax,0x4197
 mov si,D_DLG
 jmp ui_call

; „Name“ an ES:DI
put_face:
 mov al,0xe3                      ; „
 stosb
 mov si,K_FACE
 call cat_es
 mov al,0xd2                      ; “
 stosb
 ret

q_copy1:   db 'Die Schrift ',0
q_copy2:   db ' (',0
q_copy3:   db ') ist nicht installiert.',13,'Jetzt nach GEOWORKS\FONT kopieren?',0
q_repl1:   db 'In GEOWORKS\FONT liegt schon eine andere Datei ',0
q_repl2:   db '.',13,'Soll sie durch diese Fassung von ',0
q_repl3:   db ' ersetzt werden?',0
q_id1:     db 13,'Achtung: Die Font-ID ist dort schon durch ',0
q_id2:     db ' belegt. GeoWorks benutzt dann nur eine der beiden Schriften.',0
q_restart: db 13,'(Wirksam nach einem Neustart von GeoWorks.)',0
q_del1:    db ') ist installiert.',13,'Soll sie aus GEOWORKS\FONT gel',0x9a,'scht werden?',0
q_delc1:   db 'In GEOWORKS\FONT liegt eine gleiche Kopie dieser Schrift (',0
q_delc2:   db ').',13,'Diese Kopie l',0x9a,'schen?',0
q_del2:    db 13,'Das l',0x8a,'sst sich nicht r',0x9f,'ckg',0x8a,'ngig machen.',0

close_ask:
 mov ax,0x419a
 mov si,D_DLG
 jmp ui_call

; Ja (Nachricht 0x0C07 vom Ja-Knopf)
dlg_ok:
 call ready
 jc .r
 call close_ask
 mov ax,[V_ASK]
 mov word [V_ASK],Q_NONE
 cmp ax,Q_COPY
 jne .n1
 call do_copy
 jmp .p
.n1:
 cmp ax,Q_DELETE
 jne .p
 call do_delete
.p:
 call repaint
.r:
 retf

; Nein (0x0C08; der Knopf schließt das Fenster selbst)
dlg_cancel:
 call ready
 jc .r
 mov word [V_ASK],Q_NONE
 call repaint
.r:
 retf
