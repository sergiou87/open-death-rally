.intel_syntax noprefix
.text

.macro sample_joystick name
    .globl \name
    .type \name, @function
\name:
    .byte 0x68              /* push 0x18 (imm32 encoding for __CHK) */
    .long 0x18
    call __CHK
    push ebx
    push ecx
    push edx
    push esi
    push edi
    cli
    mov dx, 0x201
    xor ebx, ebx
    out dx, ax
    mov ecx, 5000
    xor esi, esi
    xor edi, edi
.Lsample:
    in al, dx
    dec ecx
    jz .Lfinished
    mov bl, al
    mov bh, al
    and bl, 1
    jz .Lsample_y
    inc esi
.Lsample_y:
    and bh, 2
    jz .Lcheck
    inc edi
.Lcheck:
    test bx, bx
    jnz .Lsample
    mov dword ptr [_joystick_raw_x], esi
    mov dword ptr [_joystick_raw_y], edi
.Lfinished:
    sti
    test ecx, ecx
    jnz .Lreturn
    mov dword ptr [_joystick_enabled], ecx
.Lreturn:
    pop edi
    pop esi
    pop edx
    pop ecx
    pop ebx
    ret
    .size \name, .-\name
.endm

.ifdef RACE
    sample_joystick read_race_joystick_
.else
    sample_joystick read_joystick_
.endif

.section .note.GNU-stack,"",@progbits
