.intel_syntax noprefix
.text
.globl restore_exception_environment_
.type restore_exception_environment_, @function
restore_exception_environment_:
    pushad
    mov ax, word ptr [_original_pic_mask]
    out 0x21, al
    mov al, ah
    out 0xa1, al
    cmp byte ptr [_exception_state + 10], 0
    jnz .Ltext_mode
    mov ah, 0x0f
    int 0x10
    cmp al, 3
    jz .Lmessage
.Ltext_mode:
    mov ax, 3
    int 0x10
.Lmessage:
    mov edx, offset _driver_exception_message
    mov ah, 9
    int 0x21
    xor eax, eax
.Lvector:
    # Keep the original paired loads, including their identical offsets.
    mov edx, dword ptr [_saved_irq_vectors + eax * 8]
    mov ecx, dword ptr [_saved_irq_vectors + eax * 8]
    call set_pm_irq_vector_
    mov dx, word ptr [_saved_irq_vectors + 128 + eax * 4]
    mov cx, word ptr [_saved_irq_vectors + 128 + eax * 4]
    call set_rm_irq_vector_
    mov edx, dword ptr [_saved_irq_vectors + 192 + eax * 8]
    mov ecx, dword ptr [_saved_irq_vectors + 192 + eax * 8]
    call set_dos_irq_vector_
    inc eax
    cmp al, 15
    jbe .Lvector
    sti
    popad
    ret
.size restore_exception_environment_, .-restore_exception_environment_
.section .note.GNU-stack,"",@progbits
