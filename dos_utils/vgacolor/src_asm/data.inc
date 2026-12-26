; SPDX-License-Identifier: MIT
; SPDX-FileCopyrightText: 2026 Nick Volpison (aka Nelson Volpiano Neto) and contributors
; ============================================================
; data.inc - Initialized Data & Uninitialized BSS Buffers
; ============================================================

sel_slot     db 1
sel_chan     db 0
warm_on      db 0                  ; 0 = faithful, 1 = warmth boost

t_Y          dd 0
t_RG         dd 0
t_YB         dd 0
best_dist    dd 0
r_min        db 0
r_max        db 0
g_min        db 0
g_max        db 0
b_min        db 0
b_max        db 0
cur_r        db 0
cur_g        db 0
cur_b        db 0
best_r       db 0
best_g       db 0
best_b       db 0

out_filename db 'PALETTE.INC', 0
file_handle  dw 0

str_title    db '24-Bit (0..255) -> VGA 18-Bit Perceptual Palette Studio', 0
str_user_lbl db 'User Target RGB (0..255)   Hex:', 0
str_hw_lbl   db 'VGA DAC Output (0..63, Read-Only):', 0
str_help1    db 'TAB: Slot (0-F)  UP/DOWN: R/G/B  LEFT/RIGHT: +/-1  PGUP/PGDN: +/-16', 0
str_help2    db '#: Hex  S: Save  L: Load PALETTE.INC  R: Reset  W: Warmth  ESC: Exit', 0

str_warm_off db 'Warmth boost: OFF', 0
str_warm_on  db 'Warmth boost: ON ', 0

; Uninitialized buffers placed at the very end to keep .COM size small
rgb24_buf    rb 48
vga6_buf     rb 48
hex_digits   rb 6
line_buf     rb 32
file_buf     rb 1024
