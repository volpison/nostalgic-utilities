; SPDX-License-Identifier: MIT
; SPDX-FileCopyrightText: 2026 Nick Volpison (aka Nelson Volpiano Neto) and contributors
; ============================================================
; ui.inc - Text-Mode Swatches, Sliders & Readout Rendering
; ============================================================

draw_static_ui:
    mov ax, 0xB800
    mov es, ax

    xor di, di
    mov ah, 0x70
    mov cx, 80
    mov al, ' '
    rep stosw

    mov si, str_title
    mov di, 4
    mov ah, 0x70
    call write_str

    mov si, str_user_lbl
    mov di, 6 * 160 + 8
    mov ah, 0x07
    call write_str

    mov si, str_hw_lbl
    mov di, 15 * 160 + 8
    mov ah, 0x07
    call write_str

    mov si, str_help1
    mov di, 22 * 160 + 8
    mov ah, 0x07
    call write_str

    mov si, str_help2
    mov di, 23 * 160 + 8
    mov ah, 0x07
    call write_str
    ret

render_swatches:
    mov ax, 0xB800
    mov es, ax
    mov di, 3 * 160 + 8
    xor cx, cx

.swatch:
    mov ah, cl
    shl ah, 4
    or ah, 0x07
    cmp cl, 7
    jb .draw
    and ah, 0xF0
.draw:
    mov al, ' '
    stosw
    mov al, '0'
    add al, cl
    cmp al, '9'
    jbe .hex_ok
    add al, 7
.hex_ok:
    stosw
    mov al, ' '
    stosw

    push di
    add di, 160 - 6
    mov ax, 0x0720
    stosw
    stosw
    stosw
    pop di

    inc cl
    cmp cl, 16
    jb .swatch

    xor ax, ax
    mov al, [sel_slot]
    mov bx, 6
    mul bx
    mov di, 4 * 160 + 8
    add di, ax
    mov word [es:di+2], 0x0F18
    ret

render_sliders:
    mov ax, 0xB800
    mov es, ax

    mov si, str_warm_off
    cmp byte [warm_on], 0
    je .warm_label
    mov si, str_warm_on
.warm_label:
    mov di, 19 * 160 + 16
    mov ah, 0x07
    call write_str

    xor ax, ax
    mov al, [sel_slot]
    mov si, ax
    shl si, 1
    add si, ax

    mov bl, 0
    mov di, 8 * 160 + 4
    mov bh, 0x0C
    call draw_user_slider

    mov bl, 1
    mov di, 10 * 160 + 4
    mov bh, 0x0A
    call draw_user_slider

    mov bl, 2
    mov di, 12 * 160 + 4
    mov bh, 0x09
    call draw_user_slider

    ; Print User Target Hex (#RRGGBB) on Row 6, Col 44
    mov di, 6 * 160 + 88
    mov word [es:di], 0x0F23
    add di, 2
    mov al, [rgb24_buf + si]
    call write_hex_byte
    mov al, [rgb24_buf + si + 1]
    call write_hex_byte
    mov al, [rgb24_buf + si + 2]
    call write_hex_byte

    ; Print Internal Read-Only Hardware DAC Values (00..63) on Row 17, Col 8
    mov di, 17 * 160 + 16
    mov word [es:di], 0x0752    ; 'R'
    mov word [es:di+2], 0x073D  ; '='
    add di, 4
    mov al, [vga6_buf + si]
    call write_dec2

    add di, 4
    mov word [es:di], 0x0747    ; 'G'
    mov word [es:di+2], 0x073D  ; '='
    add di, 4
    mov al, [vga6_buf + si + 1]
    call write_dec2

    add di, 4
    mov word [es:di], 0x0742    ; 'B'
    mov word [es:di+2], 0x073D  ; '='
    add di, 4
    mov al, [vga6_buf + si + 2]
    call write_dec2

    ; Draw solid color preview swatch on Rows 15..18, Cols 44..64
    mov ah, [sel_slot]
    shl ah, 4
    mov al, ' '
    mov cx, 20
    mov di, 15 * 160 + 88
    rep stosw
    mov cx, 20
    mov di, 16 * 160 + 88
    rep stosw
    mov cx, 20
    mov di, 17 * 160 + 88
    rep stosw
    mov cx, 20
    mov di, 18 * 160 + 88
    rep stosw
    ret

draw_user_slider:
    push si
    push di

    mov ax, 0x0720
    cmp bl, [sel_chan]
    jne .no_ptr
    mov ax, 0x0F10
.no_ptr:
    stosw
    add di, 2

    mov al, 'R'
    cmp bl, 1
    jne .chk_b
    mov al, 'G'
.chk_b:
    cmp bl, 2
    jne .lbl_ok
    mov al, 'B'
.lbl_ok:
    mov ah, 0x0F
    stosw
    mov ax, 0x073A
    stosw
    add di, 2

    xor ax, ax
    mov al, bl
    add si, ax
    mov dl, [rgb24_buf + si]
    mov dh, dl
    shr dh, 2

    xor cl, cl
.bar:
    cmp cl, dh
    ja .empty
    mov al, 0xDB
    mov ah, bh
    stosw
    jmp .next
.empty:
    mov al, 0xB0
    mov ah, 0x08
    stosw
.next:
    inc cl
    cmp cl, 64
    jb .bar

    add di, 2

    xor ax, ax
    mov al, dl
    mov cl, 100
    div cl
    add al, '0'
    mov ch, ah
    mov ah, 0x0F
    stosw

    xor ax, ax
    mov al, ch
    mov cl, 10
    div cl
    add al, '0'
    mov ch, ah
    mov ah, 0x0F
    stosw

    mov al, ch
    add al, '0'
    stosw

    pop di
    pop si
    ret

write_str:
    lodsb
    test al, al
    jz .done
    stosw
    jmp write_str
.done:
    ret

write_hex_byte:
    push ax
    shr al, 4
    call .nib
    pop ax
    and al, 0x0F
.nib:
    add al, '0'
    cmp al, '9'
    jbe .out
    add al, 7
.out:
    mov ah, 0x0F
    stosw
    ret

write_dec2:
    xor ah, ah
    mov cl, 10
    div cl
    add al, '0'
    mov ch, ah
    mov ah, 0x0F
    stosw
    mov al, ch
    add al, '0'
    stosw
    ret
