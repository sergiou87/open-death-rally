.intel_syntax noprefix
.text
.globl set_video_bank_
.type set_video_bank_, @function
set_video_bank_:
    .byte 0x68              /* push 12 (imm32 encoding for __CHK) */
    .long 12
    call __CHK
    push ebx
    push edx
    mov edx, eax
    mov eax, dword ptr [_video_bank_kind]
    cmp eax, 1
    jb .Lvesa
    jbe .Lsequencer
    cmp eax, 2
    jz .Lgraphics
    pop edx
    pop ebx
    ret
.Lvesa:
    test eax, eax
    jnz .Lreturn
    push edx
    xor bx, bx
    mov ax, 0x4f05
    int 0x10
    pop edx
    inc bx
    mov ax, 0x4f05
    int 0x10
    pop edx
    pop ebx
    ret
.Lsequencer:
    push edx
    mov al, 0x0e
    mov dx, 0x3c4
    out dx, al
    inc dx
    pop eax
    xor al, 2
    out dx, al
    pop edx
    pop ebx
    ret
.Lgraphics:
    shl dl, 4
    push edx
    mov dx, 0x3ce
    mov al, 9
    out dx, al
    inc dx
    pop eax
    out dx, al
    dec dx
    mov al, 8
    out dx, al
.Lreturn:
    pop edx
    pop ebx
    ret
.size set_video_bank_, .-set_video_bank_
.section .note.GNU-stack,"",@progbits
