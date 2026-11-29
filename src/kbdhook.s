.intel_syntax noprefix
.text

.ifdef RESTORE
    .globl restore_keyboard_
    .type restore_keyboard_, @function
restore_keyboard_:
    cmp byte ptr [_keyboard_installed], 0
    je .Ldone
    .rept 4
        nop
    .endr
    mov byte ptr [_keyboard_installed], 0
    cli
    pushad
    push ds
    mov edx, dword ptr [_saved_keyboard_vector]
    mov ds, word ptr [_saved_keyboard_vector + 4]
    mov eax, 0x2509
    int 0x21
    pop ds
    popad
    sti
.Ldone:
    ret
    .size restore_keyboard_, .-restore_keyboard_
.else
    .globl install_keyboard_
    .type install_keyboard_, @function
install_keyboard_:
    cmp byte ptr [_keyboard_installed], 1
    je .Ldone
    .rept 4
        nop
    .endr
    mov byte ptr [_keyboard_installed], 1
    cli
    pushad
    push ds
    push es
    mov eax, 0x3509
    int 0x21
    mov dword ptr [_saved_keyboard_vector], ebx
    data16 mov word ptr [_saved_keyboard_vector + 4], es
    mov eax, 0x2509
    mov edx, offset keyboard_irq_
    push cs
    pop ds
    int 0x21
    pop es
    pop ds
    popad
    sti
.Ldone:
    ret
    .size install_keyboard_, .-install_keyboard_
.endif

.section .note.GNU-stack,"",@progbits
