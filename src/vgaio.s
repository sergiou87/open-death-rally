.intel_syntax noprefix
.text

.ifndef OPERATION
    .set OPERATION, 0
.endif

.if OPERATION == 0
    .globl set_vga_mode_
    .type set_vga_mode_, @function
set_vga_mode_:
    mov ax, 0x13
    int 0x10
    ret
    .size set_vga_mode_, .-set_vga_mode_
.elseif OPERATION == 1
    .globl restore_text_mode_
    .type restore_text_mode_, @function
restore_text_mode_:
    mov ax, 3
    int 0x10
    ret
    .size restore_text_mode_, .-restore_text_mode_
.elseif OPERATION == 2
    .globl wait_vertical_retrace_
    .type wait_vertical_retrace_, @function
wait_vertical_retrace_:
    mov dx, 0x3da
.Lend:
    in al, dx
    and al, 8
    jnz .Lend
.Lstart:
    in al, dx
    and al, 8
    jz .Lstart
    ret
    .size wait_vertical_retrace_, .-wait_vertical_retrace_
.elseif OPERATION == 3
    .globl "_set_palette_bgr@16"
    .type "_set_palette_bgr@16", @function
"_set_palette_bgr@16":
    push ebp
    push edi
    {load} mov ebp, esp
    mov dx, 0x3c8
    mov al, byte ptr [ebp + 24]
    out dx, al
    inc dx
    mov al, byte ptr [ebp + 20]
    out dx, al
    mov al, byte ptr [ebp + 16]
    out dx, al
    mov al, byte ptr [ebp + 12]
    out dx, al
    pop edi
    pop ebp
    ret 16
    .size "_set_palette_bgr@16", .-"_set_palette_bgr@16"
.elseif OPERATION == 4
    .globl "_set_crt_start@4"
    .type "_set_crt_start@4", @function
"_set_crt_start@4":
    push ebp
    push edi
    {load} mov ebp, esp
    mov dx, 0x3d4
    mov ax, word ptr [ebp + 12]
    mov al, 12
    out dx, ax
    mov ax, word ptr [ebp + 12]
    xchg ah, al
    mov al, 13
    out dx, ax
    pop edi
    pop ebp
    ret 4
    .size "_set_crt_start@4", .-"_set_crt_start@4"
.endif

.section .note.GNU-stack,"",@progbits
