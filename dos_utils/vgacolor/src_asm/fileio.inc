; SPDX-License-Identifier: MIT
; SPDX-FileCopyrightText: 2026 Nick Volpison (aka Nelson Volpiano Neto) and contributors
; ============================================================
; fileio.inc - Export & Import PALETTE.INC
; ============================================================

save_palette:
    mov ah, 0x3C
    xor cx, cx
    mov dx, out_filename
    int 0x21
    jc ui_loop
    mov [file_handle], ax

    mov si, vga6_buf
    xor cx, cx
.loop:
    push cx
    mov di, line_buf
    mov dword [di], '    '
    mov word [di+4], 'db'
    mov byte [di+6], ' '
    add di, 7

    lodsb
    call fmt_dec2
    mov word [di], ', '
    add di, 2
    lodsb
    call fmt_dec2
    mov word [di], ', '
    add di, 2
    lodsb
    call fmt_dec2
    mov word [di], 0x0A0D
    add di, 2

    mov ah, 0x40
    mov bx, [file_handle]
    mov cx, di
    sub cx, line_buf
    mov dx, line_buf
    int 0x21

    pop cx
    inc cl
    cmp cl, 16
    jb .loop

    mov ah, 0x3E
    mov bx, [file_handle]
    int 0x21
    jmp ui_loop

fmt_dec2:
    xor ah, ah
    mov bl, 10
    div bl
    add al, '0'
    mov [di], al
    add ah, '0'
    mov [di+1], ah
    add di, 2
    ret

load_palette:
    mov ax, 0x3D00
    mov dx, out_filename
    int 0x21
    jc ui_loop
    mov [file_handle], ax

    mov ah, 0x3F
    mov bx, [file_handle]
    mov cx, 1024
    mov dx, file_buf
    int 0x21
    push ax

    mov ah, 0x3E
    mov bx, [file_handle]
    int 0x21

    pop cx
    test cx, cx
    jz ui_loop

    mov si, file_buf
    mov bx, si
    add bx, cx
    xor di, di

.parse_loop:
    cmp si, bx
    jae .parse_done
    cmp di, 48
    jae .parse_done

    lodsb
    cmp al, ';'
    je .skip_comment
    cmp al, '0'
    jb .parse_loop
    cmp al, '9'
    ja .parse_loop

    sub al, '0'
    mov ah, al

.digit_loop:
    cmp si, bx
    jae .store_num
    mov al, [si]
    cmp al, '0'
    jb .store_num
    cmp al, '9'
    ja .store_num
    inc si
    sub al, '0'
    mov dl, al
    mov al, ah
    mov dh, 10
    mul dh
    add al, dl
    mov ah, al
    jmp .digit_loop

.store_num:
    cmp ah, 63
    jbe .val_ok
    mov ah, 63
.val_ok:
    mov [vga6_buf + di], ah

    mov al, ah
    shl al, 2
    shr ah, 4
    or al, ah
    mov [rgb24_buf + di], al

    inc di
    jmp .parse_loop

.skip_comment:
    cmp si, bx
    jae .parse_done
    lodsb
    cmp al, 10
    jne .skip_comment
    jmp .parse_loop

.parse_done:
    xor bx, bx                  ; Clear BOTH BH and BL!
.apply_all_loop:
    push bx
    mov ax, 0x1007
    int 0x10
    mov bl, bh
    xor bh, bh

    pop ax
    push ax
    mov si, ax
    shl si, 1
    add si, ax

    mov dh, [vga6_buf + si]
    mov ch, [vga6_buf + si + 1]
    mov cl, [vga6_buf + si + 2]
    mov ax, 0x1010
    int 0x10

    pop bx
    inc bl
    cmp bl, 16
    jb .apply_all_loop

    jmp ui_loop
