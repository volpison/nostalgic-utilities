; SPDX-License-Identifier: MIT
; SPDX-FileCopyrightText: 2026 Nick Volpison (aka Nelson Volpiano Neto) and contributors
; ============================================================
; input.inc - Slot/Channel Navigation & #RRGGBB Hex Entry
; ============================================================

next_slot:
    inc byte [sel_slot]
    and byte [sel_slot], 0x0F
    jmp ui_loop

prev_channel:
    cmp byte [sel_chan], 0
    je .wrap
    dec byte [sel_chan]
    jmp ui_loop
.wrap:
    mov byte [sel_chan], 2
    jmp ui_loop

next_channel:
    inc byte [sel_chan]
    cmp byte [sel_chan], 3
    jb ui_loop
    mov byte [sel_chan], 0
    jmp ui_loop

dec_val:
    call get_rgb24_ptr
    cmp byte [si], 0
    je ui_loop
    dec byte [si]
    jmp ui_loop

inc_val:
    call get_rgb24_ptr
    cmp byte [si], 255
    je ui_loop
    inc byte [si]
    jmp ui_loop

fast_dec:
    call get_rgb24_ptr
    mov al, [si]
    sub al, 16
    jnc .ok
    xor al, al
.ok:
    mov [si], al
    jmp ui_loop

fast_inc:
    call get_rgb24_ptr
    mov al, [si]
    add al, 16
    jnc .ok
    mov al, 255
.ok:
    mov [si], al
    jmp ui_loop

toggle_warmth:
    xor byte [warm_on], 1
    mov al, [sel_slot]
    push ax
    mov byte [sel_slot], 0
.all_slots:                     ; reconvert all 16 from their 24-bit targets
    call convert_and_apply_slot
    inc byte [sel_slot]
    cmp byte [sel_slot], 16
    jb .all_slots
    pop ax
    mov [sel_slot], al
    jmp ui_loop

reset_palette:
    mov byte [warm_on], 0
    mov ax, 0x0003
    int 0x10
    mov ax, 0x1003
    xor bl, bl
    int 0x10
    mov ah, 0x01
    mov ch, 0x20
    int 0x10
    call snapshot_initial_palette
    call draw_static_ui
    jmp ui_loop

get_rgb24_ptr:
    xor ax, ax
    mov al, [sel_slot]
    mov si, ax
    shl si, 1
    add si, ax
    xor ax, ax
    mov al, [sel_chan]
    add si, ax
    add si, rgb24_buf
    ret

; ------------------------------------------------------------
; Interactive 6-Digit Hex Input (#RRGGBB) on Row 6, Col 45..50
; ------------------------------------------------------------
input_hex_color:
    mov ax, 0xB800
    mov es, ax

    mov di, 6 * 160 + 90        ; Col 45 (immediately after '#')
    mov cx, 6
    mov ax, 0x7020
    rep stosw

    mov ah, 0x01
    mov ch, 0x06
    mov cl, 0x07
    int 0x10

    xor bx, bx

.hex_read_loop:
    mov ah, 0x02
    xor bh, bh
    mov dh, 6
    mov dl, 45
    add dl, bl
    int 0x10

    xor ah, ah
    int 0x16

    cmp ah, 0x01                ; ESC -> Cancel
    je .hex_cancel
    cmp al, 0x0D                ; ENTER -> Commit
    je .hex_try_commit
    cmp al, 0x08                ; BACKSPACE
    je .hex_backspace

    call parse_hex_digit
    jc .hex_read_loop

    cmp bl, 6
    jae .hex_read_loop

    mov [hex_digits + bx], al

    mov di, 6 * 160 + 90
    add di, bx
    add di, bx
    mov ah, 0x70
    mov al, dl
    stosw

    inc bl
    jmp .hex_read_loop

.hex_backspace:
    test bl, bl
    jz .hex_read_loop
    dec bl
    mov di, 6 * 160 + 90
    add di, bx
    add di, bx
    mov word [es:di], 0x7020
    jmp .hex_read_loop

.hex_try_commit:
    cmp bl, 6
    jb .hex_read_loop

    xor ax, ax
    mov al, [sel_slot]
    mov si, ax
    shl si, 1
    add si, ax

    mov al, [hex_digits]
    shl al, 4
    or al, [hex_digits + 1]
    mov [rgb24_buf + si], al

    mov al, [hex_digits + 2]
    shl al, 4
    or al, [hex_digits + 3]
    mov [rgb24_buf + si + 1], al

    mov al, [hex_digits + 4]
    shl al, 4
    or al, [hex_digits + 5]
    mov [rgb24_buf + si + 2], al

.hex_cancel:
    mov ah, 0x01
    mov ch, 0x20
    mov cl, 0x00
    int 0x10
    jmp ui_loop

parse_hex_digit:
    mov dl, al
    cmp al, '0'
    jb .bad
    cmp al, '9'
    jbe .num
    cmp al, 'A'
    jb .bad
    cmp al, 'F'
    jbe .upper
    cmp al, 'a'
    jb .bad
    cmp al, 'f'
    jbe .lower
.bad:
    stc
    ret
.num:
    sub al, '0'
    clc
    ret
.upper:
    sub al, 'A' - 10
    clc
    ret
.lower:
    sub dl, 32
    sub al, 'a' - 10
    clc
    ret
