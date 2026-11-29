.intel_syntax noprefix
.text

.globl install_exception_handlers_
.type install_exception_handlers_, @function
install_exception_handlers_:
    pushad
    mov byte ptr [_exception_state + 10], al
    xor ebx, ebx
.Lhook_exc:
    mov ax, 0x0202
    int 0x31
    movzx ecx, cx
    # Preserve original paired stores with identical offsets.
    mov dword ptr [_saved_exception_vectors + ebx * 8], edx
    mov dword ptr [_saved_exception_vectors + ebx * 8], ecx
    xor ecx, ecx
    mov cx, cs
    mov edx, dword ptr [_exception_stub_table + ebx * 4]
    mov ax, 0x0203
    int 0x31
    inc bl
    cmp bl, 0x11
    jbe .Lhook_exc
    xor eax, eax
.Lsave_irq:
    call get_pm_irq_vector_
    mov dword ptr [_saved_irq_vectors + eax * 8], edx
    mov dword ptr [_saved_irq_vectors + eax * 8], ecx
    call get_rm_irq_vector_
    mov word ptr [_saved_irq_vectors + 128 + eax * 4], dx
    mov word ptr [_saved_irq_vectors + 128 + eax * 4], cx
    call get_dos_irq_vector_
    mov dword ptr [_saved_irq_vectors + 192 + eax * 8], edx
    mov dword ptr [_saved_irq_vectors + 192 + eax * 8], ecx
    inc eax
    cmp al, 0x0f
    jbe .Lsave_irq
    popad
    ret
.size install_exception_handlers_, .-install_exception_handlers_

.irp idx, 0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17
.globl exception_stub_\idx\()_
.type exception_stub_\idx\()_, @function
exception_stub_\idx\()_:
    call restore_exception_environment_
    jmp fword ptr [_saved_exception_vectors + \idx * 8]
.size exception_stub_\idx\()_, .-exception_stub_\idx\()_
.endr

.section .note.GNU-stack,"",@progbits
