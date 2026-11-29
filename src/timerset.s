.intel_syntax noprefix
.text

.ifdef PROTECTED
    .globl install_protected_timer_
    .type install_protected_timer_, @function
install_protected_timer_:
    pushad
    mov dword ptr [_pit_divisor], eax
    push edx
    push ecx
    push ebx
    call restore_timer_vectors_
    mov word ptr [_protected_tick_count], 1
    mov al, 0
    call get_pm_irq_vector_
    mov dword ptr [_saved_pm_timer_vector + 4], ecx
    mov dword ptr [_saved_pm_timer_vector], edx
    pop edx
    mov cx, cs
    mov al, 0
    call set_pm_irq_vector_
    mov al, 0
    call get_rm_irq_vector_
    mov word ptr [_saved_rm_timer_vector], dx
    mov word ptr [_saved_rm_timer_vector + 2], cx
    pop ecx
    pop edx
    mov al, 0
    call set_rm_irq_vector_
    mov eax, dword ptr [_timer_rate]
    mov ebx, dword ptr [_timer_vsync]
    call program_pit_
    mov al, 0
    call unmask_irq_
    mov eax, offset shutdown_tick_timer_
    call register_driver_cleanup_
    mov al, 0x36
    out 0x43, al
    mov eax, dword ptr [_pit_divisor]
    out 0x40, al
    mov al, ah
    out 0x40, al
    popad
    ret
    .size install_protected_timer_, .-install_protected_timer_
.else
    .globl set_timer_rate_
    .type set_timer_rate_, @function
set_timer_rate_:
    pushad
    push eax
    push ebx
    call restore_timer_vectors_
    mov al, 0
    call get_dos_irq_vector_
    mov dword ptr [_saved_dos_timer_vector + 4], ecx
    mov dword ptr [_saved_dos_timer_vector], edx
    mov edx, offset timer_irq_handler_
    mov cx, cs
    mov al, 0
    call set_dos_irq_vector_
    pop ebx
    pop eax
    call program_pit_
    mov al, 0
    call unmask_irq_
    mov eax, offset shutdown_tick_timer_
    call register_driver_cleanup_
    popad
    ret
    .size set_timer_rate_, .-set_timer_rate_
.endif

.section .note.GNU-stack,"",@progbits
