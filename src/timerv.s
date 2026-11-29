.intel_syntax noprefix
.text
.globl restore_timer_vectors_
.type restore_timer_vectors_, @function
restore_timer_vectors_:
    mov edx, dword ptr [_saved_dos_timer_vector]
    mov ecx, dword ptr [_saved_dos_timer_vector + 4]
    mov eax, edx
    or eax, ecx
    jz .Lprotected
    mov al, 0
    call set_dos_irq_vector_
    mov dword ptr [_saved_dos_timer_vector], 0
    mov dword ptr [_saved_dos_timer_vector + 4], 0
.Lprotected:
    mov edx, dword ptr [_saved_pm_timer_vector]
    mov ecx, dword ptr [_saved_pm_timer_vector + 4]
    mov eax, edx
    or eax, ecx
    jz .Lreturn
    mov al, 0
    call set_pm_irq_vector_
    mov dword ptr [_saved_pm_timer_vector], 0
    mov dword ptr [_saved_pm_timer_vector + 4], 0
    mov dx, word ptr [_saved_rm_timer_vector]
    mov cx, word ptr [_saved_rm_timer_vector + 2]
    mov al, 0
    call set_rm_irq_vector_
    mov word ptr [_saved_rm_timer_vector], 0
    mov word ptr [_saved_rm_timer_vector + 2], 0
    mov al, 0
    call restore_irq_mask_
.Lreturn:
    ret
.size restore_timer_vectors_, .-restore_timer_vectors_
.section .note.GNU-stack,"",@progbits
