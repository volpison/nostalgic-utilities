; SPDX-License-Identifier: MIT
; SPDX-FileCopyrightText: 2026 Nick Volpison (aka Nelson Volpiano Neto) and contributors
; ============================================================
; Interactive 24-Bit (0..255) -> 18-Bit VGA DAC (0..63) Editor
; Perceptual Luminance + Chroma + Warmth Matcher (No FPU!)
; Assembler:    FASM (Flat Assembler)
; Compile:      fasm vgacolor.asm vgacolor.com
; ============================================================

format binary as 'com'
org 0x100
use16

start:
    mov ax, 0x0003
    int 0x10

    ; Disable blink bit to unlock all 16 background colors
    mov ax, 0x1003
    xor bl, bl
    int 0x10

    ; Hide BIOS cursor
    mov ah, 0x01
    mov ch, 0x20
    mov cl, 0x00
    int 0x10

    call snapshot_initial_palette
    call draw_static_ui

ui_loop:
    call convert_and_apply_slot
    call render_swatches
    call render_sliders

    xor ah, ah
    int 0x16

    cmp ah, 0x01                ; ESC -> Exit
    je exit_program
    cmp al, 0x09                ; TAB -> Next slot (0..15)
    je next_slot
    cmp ah, 0x48                ; Up -> Prev channel (R/G/B)
    je prev_channel
    cmp ah, 0x50                ; Down -> Next channel (R/G/B)
    je next_channel
    cmp ah, 0x4B                ; Left -> -1 (0..255)
    je dec_val
    cmp ah, 0x4D                ; Right -> +1 (0..255)
    je inc_val
    cmp ah, 0x49                ; PageUp -> +16
    je fast_inc
    cmp ah, 0x51                ; PageDown -> -16
    je fast_dec
    cmp al, 'r'
    je reset_palette
    cmp al, 'R'
    je reset_palette
    cmp al, 's'
    je save_palette
    cmp al, 'S'
    je save_palette
    cmp al, 'l'
    je load_palette
    cmp al, 'L'
    je load_palette
    cmp al, 'w'                 ; 'W' -> Warmth boost on/off
    je toggle_warmth
    cmp al, 'W'
    je toggle_warmth
    cmp al, '#'                 ; '#' or 'H' -> Direct #RRGGBB hex input
    je input_hex_color
    cmp al, 'h'
    je input_hex_color
    cmp al, 'H'
    je input_hex_color

    jmp ui_loop

exit_program:
    mov ax, 0x0003
    int 0x10
    mov ax, 0x4C00
    int 0x21

include 'input.inc'
include 'color.inc'
include 'ui.inc'
include 'fileio.inc'
include 'data.inc'
