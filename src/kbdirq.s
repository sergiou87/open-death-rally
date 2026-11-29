.intel_syntax noprefix
.text
.globl keyboard_irq_
.type keyboard_irq_, @function

.macro padded_jump instruction, target
    \instruction \target
    .rept 4
        nop
    .endr
.endm

keyboard_irq_:
    push eax
    push ebx
    push ecx
    push ds
    mov ax, offset _keyboard_data_selector
    mov ds, eax
    in al, 0x60
    {load} mov ah, al
    cmp ah, 0xe0
    jae .Lprefix
    movzx ebx, ah
    and bl, 0x7f
    add bl, byte ptr [_extended_scan_prefix]
    mov byte ptr [_extended_scan_prefix], 0
    rol ah, 1
    jb .Lbreak
    mov ah, 1
    sub ah, byte ptr [_keyboard_state + ebx]
    mov byte ptr [_keyboard_state + ebx], 1
    mov byte ptr [_pending_scan_code], bl
    mov al, byte ptr [_keyboard_ascii_map + ebx]
    mov byte ptr [_pending_ascii_code], al
    mov al, byte ptr [_keyboard_state + 42]
    or al, byte ptr [_keyboard_state + 54]
    cmp al, 0
    padded_jump jz, .Lcontrol
    mov al, byte ptr [_keyboard_shift_ascii_map + ebx]
    mov byte ptr [_pending_ascii_code], al
.Lcontrol:
    mov al, byte ptr [_keyboard_state + 29]
    add al, byte ptr [_keyboard_state + 157]
    cmp al, 1
    padded_jump jl, .Laccept
    mov al, byte ptr [_keyboard_state + 56]
    add al, byte ptr [_keyboard_state + 184]
    cmp al, 1
    padded_jump jl, .Laccept
    mov al, byte ptr [_keyboard_state + 211]
    add al, byte ptr [_keyboard_state + 83]
    cmp al, 1
    padded_jump jl, .Laccept
    mov al, 0x20
    out 0x20, al
    jmp dword ptr [_keyboard_abort_handler]
.Laccept:
    jmp .Lacknowledge
    .rept 3
        nop
    .endr
.Lbreak:
    # Break clears the scan-code latch but leaves pending ASCII intact.
    mov byte ptr [_pending_scan_code], 0
    mov byte ptr [_keyboard_state + ebx], 0
    jmp .Lacknowledge
    .rept 3
        nop
    .endr
.Lprefix:
    mov byte ptr [_extended_scan_prefix], 0x80
.Lacknowledge:
    mov al, 0x20
    out 0x20, al
    pop ds
    pop ecx
    pop ebx
    pop eax
    iretd
.size keyboard_irq_, .-keyboard_irq_
.section .note.GNU-stack,"",@progbits
