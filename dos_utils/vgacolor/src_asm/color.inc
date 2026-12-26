; SPDX-License-Identifier: MIT
; SPDX-FileCopyrightText: 2026 Nick Volpison (aka Nelson Volpiano Neto) and contributors
; ============================================================
; color.inc - Perceptual Luminance + Chroma + Warmth Matcher
; ============================================================

convert_and_apply_slot:
    xor ax, ax
    mov al, [sel_slot]
    mov si, ax
    shl si, 1
    add si, ax                  ; SI = sel_slot * 3

    movzx eax, byte [rgb24_buf + si]     ; R8 (0..255)
    movzx ebx, byte [rgb24_buf + si + 1] ; G8 (0..255)
    movzx ecx, byte [rgb24_buf + si + 2] ; B8 (0..255)

    ; Fast-path for colors the DAC can show exactly (keeps them unchanged)
    ; (skipped while the boost is on, so it reaches these colors too)
    cmp byte [warm_on], 0
    jne .inexact
    mov edi, eax
    call is_exact
    jne .inexact
    mov edi, ebx
    call is_exact
    jne .inexact
    mov edi, ecx
    call is_exact
    jne .inexact
    shr al, 2
    shr bl, 2
    shr cl, 2
    mov [best_r], al
    mov [best_g], bl
    mov [best_b], cl
    jmp .apply_dac

.inexact:
    ; Fast-path for pure grays & pure white (#000000 .. #FFFFFF)
    cmp eax, ebx
    jne .not_gray
    cmp eax, ecx
    jne .not_gray
    imul eax, 63
    add eax, 127
    xor edx, edx
    mov edi, 255
    div edi
    mov [best_r], al
    mov [best_g], al
    mov [best_b], al
    jmp .apply_dac

.not_gray:
    ; Y_target = 3*R8 + 6*G8 + 1*B8 (Perceptual Luminance, 0..2550)
    mov edx, eax
    imul edx, 3
    mov edi, ebx
    imul edi, 6
    add edx, edi
    add edx, ecx

    ; RG_target = R8 - G8 (Red-Green balance)
    mov esi, eax
    sub esi, ebx

    ; YB_target = ((R8 + G8) >> 1) - B8 (Yellow-Blue warmth axis)
    mov edi, eax
    add edi, ebx
    shr edi, 1
    sub edi, ecx

    ; Light-theme surround compensation:
    ; Keep full luminance (no darkening) and boost warmth 1.95x
    ; Optional, toggled with W
    cmp byte [warm_on], 0
    je .save_targets
    cmp edx, 2150
    jle .save_targets
    mov ebp, edi
    test ebp, ebp
    jns .abs_yb
    neg ebp
.abs_yb:
    cmp ebp, 8
    jle .save_targets
    imul edi, 195
    mov ebp, 100
    push eax
    push edx
    mov eax, edi
    cdq
    idiv ebp
    mov edi, eax
    pop edx
    pop eax

.save_targets:
    mov [t_Y], edx
    mov [t_RG], esi
    mov [t_YB], edi

    ; Compute search bounds around (c >> 2)
    xor ax, ax
    mov al, [sel_slot]
    mov si, ax
    shl si, 1
    add si, ax

    mov al, [rgb24_buf + si]
    shr al, 2
    call calc_bounds
    mov [r_min], al
    mov [r_max], ah

    mov al, [rgb24_buf + si + 1]
    shr al, 2
    call calc_bounds
    mov [g_min], al
    mov [g_max], ah

    mov al, [rgb24_buf + si + 2]
    shr al, 2
    call calc_bounds
    mov [b_min], al
    mov [b_max], ah

    mov dword [best_dist], 0x7FFFFFFF
    mov al, [r_min]
    mov [cur_r], al

.loop_r:
    mov al, [g_min]
    mov [cur_g], al
.loop_g:
    mov al, [b_min]
    mov [cur_b], al
.loop_b:
    ; Expand candidate via DOSBox bit-replication: (v << 2) | (v >> 4)
    movzx eax, byte [cur_r]
    mov edx, eax
    shl eax, 2
    shr edx, 4
    or eax, edx                 ; EAX = R8_cand

    movzx ebx, byte [cur_g]
    mov edx, ebx
    shl ebx, 2
    shr edx, 4
    or ebx, edx                 ; EBX = G8_cand

    movzx ecx, byte [cur_b]
    mov edx, ecx
    shl ecx, 2
    shr edx, 4
    or ecx, edx                 ; ECX = B8_cand

    ; Candidate Y_cand = 3*R + 6*G + B
    mov edx, eax
    imul edx, 3
    mov edi, ebx
    imul edi, 6
    add edx, edi
    add edx, ecx
    sub edx, [t_Y]
    imul edx, edx               ; dY^2 (weight 1)

    ; Candidate RG_cand = R - G (weight 16x)
    mov esi, eax
    sub esi, ebx
    sub esi, [t_RG]
    imul esi, esi
    shl esi, 4                  ; 16 * dRG^2
    add edx, esi

    ; Candidate YB_cand = ((R + G) >> 1) - B (weight 8x)
    add eax, ebx
    shr eax, 1
    sub eax, ecx
    sub eax, [t_YB]
    imul eax, eax
    shl eax, 3                  ; 8 * dYB^2
    add edx, eax

    cmp edx, [best_dist]
    jge .next_b
    mov [best_dist], edx
    mov al, [cur_r]
    mov [best_r], al
    mov al, [cur_g]
    mov [best_g], al
    mov al, [cur_b]
    mov [best_b], al

.next_b:
    inc byte [cur_b]
    mov al, [cur_b]
    cmp al, [b_max]
    jbe .loop_b

    inc byte [cur_g]
    mov al, [cur_g]
    cmp al, [g_max]
    jbe .loop_g

    inc byte [cur_r]
    mov al, [cur_r]
    cmp al, [r_max]
    jbe .loop_r

.apply_dac:
    xor ax, ax
    mov al, [sel_slot]
    mov si, ax
    shl si, 1
    add si, ax

    mov al, [best_r]
    mov [vga6_buf + si], al
    mov ah, [best_g]
    mov [vga6_buf + si + 1], ah
    mov cl, [best_b]
    mov [vga6_buf + si + 2], cl

    push ax
    push cx
    mov bl, [sel_slot]
    mov ax, 0x1007
    int 0x10
    mov bl, bh
    xor bh, bh                  ; BX = DAC register number
    pop cx
    pop ax
    mov dh, al
    mov ch, ah
    mov ax, 0x1010
    int 0x10
    ret

; ZF=1 if EDI (0..255) is exactly (v << 2) | (v >> 4) for some 6-bit v
is_exact:
    push edx
    mov edx, edi
    shr edx, 6                  ; top two bits
    and edi, 3                  ; low two bits must repeat them
    cmp edi, edx
    pop edx
    ret

calc_bounds:
    mov ah, al
    sub al, 4
    jnc .min_ok
    xor al, al
.min_ok:
    add ah, 4
    cmp ah, 63
    jbe .max_ok
    mov ah, 63
.max_ok:
    ret

snapshot_initial_palette:
    xor bx, bx
.loop:
    push bx
    mov ax, 0x1007
    int 0x10
    mov bl, bh
    xor bh, bh                  ; BX = DAC register number
    mov ax, 0x1015
    int 0x10
    pop bx

    xor ax, ax
    mov al, bl
    mov di, ax
    shl di, 1
    add di, ax

    mov [vga6_buf + di], dh
    mov [vga6_buf + di + 1], ch
    mov [vga6_buf + di + 2], cl

    mov al, dh
    mov ah, al
    shl al, 2
    shr ah, 4
    or al, ah
    mov [rgb24_buf + di], al

    mov al, ch
    mov ah, al
    shl al, 2
    shr ah, 4
    or al, ah
    mov [rgb24_buf + di + 1], al

    mov al, cl
    mov ah, al
    shl al, 2
    shr ah, 4
    or al, ah
    mov [rgb24_buf + di + 2], al

    inc bl
    cmp bl, 16
    jb .loop
    ret
