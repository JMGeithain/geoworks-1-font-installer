; SPDX-License-Identifier: Apache-2.0
; Font-Installer: Tasten, Maus, Menüs und Knöpfe.

; neu zeichnen und eine anstehende Frage stellen
after_action:
 TRACE 'after_action'
 call repaint
 cmp word [V_ASK],0x100
 jb .r
 sub word [V_ASK],0x100
 TRACE 'open_ask'
 call open_ask
 TRACE 'ask offen'
.r:
 ret

ready:                            ; -> CF = noch nicht bereit
 cmp word [V_INIT],0
 je .no
 cmp word [V_BSEG],0
 je .no
 clc
 ret
.no:
 stc
 ret

; ---- Menüs und Knöpfe (Ausgabe: unser Prozess) ----
menu_open:
 call ready
 jc .r
 mov es,[V_BSEG]
 mov byte [es:K_MSG],0
 call start_list
 call after_action
.r:
 retf

menu_install:
 call ready
 jc .r
 call want_install
 call repaint
.r:
 retf

menu_delete:
 call ready
 jc .r
 call want_delete
 call repaint
.r:
 retf

; ---- Tastatur ----
kbd_char:
 test dl,0x81                     ; Loslassen / Umschalttaste
 jnz .pass
 call ready
 jc .pass
 cmp word [V_MODE],1
 jne .page
 call list_key
 jc .pass
 call after_action
 retf
.page:
 mov al,cl
 cmp ch,0
 je .ascii
 cmp al,0x9a                      ; Entf
 je .del
 jmp .pass
.ascii:
 or al,0x20
 cmp al,'o'
 je .open
 cmp al,'i'
 je .inst
 cmp al,'l'
 je .del
 jmp .pass
.open:
 mov es,[V_BSEG]
 mov byte [es:K_MSG],0
 call start_list
 call after_action
 retf
.inst:
 call want_install
 call repaint
 retf
.del:
 call want_delete
 call repaint
 retf
.pass:
 mov di,PROCESS_CLASS
 KCALL 489
 retf

; Taste in der Liste: CX Zeichen -> CF = nicht unsere
list_key:
 mov es,[V_BSEG]
 mov word [es:K_LCLK],0xffff
 mov al,cl
 cmp al,0x90
 jb .ch
 cmp al,0x97
 ja .ch
 cmp ch,0
 je .ch
 mov bx,[V_LSEL]
 cmp al,0x90
 je .up
 cmp al,0x91
 je .down
 cmp al,0x94
 je .home
 cmp al,0x95
 je .end
 cmp al,0x96
 je .pgup
 cmp al,0x97
 je .pgdn
 stc
 ret
.up:
 or bx,bx
 jz .ok
 dec bx
 jmp .set
.down:
 inc bx
 jmp .set
.home:
 xor bx,bx
 jmp .set
.end:
 mov bx,[V_NROW]
 jmp .set
.pgup:
 sub bx,10
 jge .set
 xor bx,bx
 jmp .set
.pgdn:
 add bx,10
.set:
 mov ax,[V_NROW]
 or ax,ax
 jz .ok
 dec ax
 cmp bx,ax
 jbe .s
 mov bx,ax
.s:
 mov [V_LSEL],bx
.ok:
 clc
 ret
.ch:
 cmp al,0x0d
 je .enter
 cmp al,0x08
 je .back
 cmp al,0x1b
 je .esc
 stc
 ret
.enter:
 call open_selected
 clc
 ret
.back:
 call go_parent
 clc
 ret
.esc:
 mov es,[V_BSEG]
 cmp word [es:K_HAVE],0
 je .e0
 mov word [V_MODE],0
 clc
 ret
.e0:
 mov word [V_MODE],2
 clc
 ret

; ---- Maus ----
mouse_select:
 TRACE 'mouse'
 call ready
 jc .done
 cmp word [V_MODE],1
 jne .done
 sub cx,[V_OX]                    ; Dokument -> Fenster
 sub dx,[V_OY]
 sub dx,LIST_Y
 jl .done
 mov ax,dx
 xor dx,dx
 mov bx,ROW_H
 div bx
 add ax,[V_LTOP]
 cmp ax,[V_NROW]
 jae .done
 ; erster Klick wählt, zweiter Klick auf dieselbe Zeile öffnet (Doppelklick)
 mov es,[V_BSEG]
 cmp ax,[es:K_LCLK]
 je .open
 mov [es:K_LCLK],ax
 mov [V_LSEL],ax
 call repaint
 jmp .done
.open:
 mov word [es:K_LCLK],0xffff
 mov [V_LSEL],ax
 call open_selected
 call after_action
.done:
 mov ax,0x8000                    ; MRF_PROCESSED
 retf
