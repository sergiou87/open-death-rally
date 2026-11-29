.intel_syntax noprefix
.text

.macro call_hook slot, skip
    cmp byte ptr [_tick_timer_active + \slot], 1
    jnz \skip
    call dword ptr [_tick_timer_handlers + \slot * 4]
\skip:
.endm

.macro wait_retrace label
    mov dx, 0x3da
\label:
    in al, dx
    and al, 8
    jz \label
.endm

.ifdef PROTECTED
    .globl poll_protected_timer_
    .type poll_protected_timer_, @function
poll_protected_timer_:
    sti
    call_hook 1, .Lprotected_vsync
    cmp dword ptr [_timer_vsync], 0
    jz .Lprotected_count
    cmp byte ptr [_pit_sync_pending], 0
    jnz .Lprotected_count
    wait_retrace .Lprotected_retrace
.Lprotected_count:
    inc dword ptr [_tick_count]
    inc dword ptr [_irq_tick_count]
    mov ax, word ptr [_pit_period]
    cmp dword ptr [_timer_vsync], 0
    jz .Lprotected_divide
    sub ax, word ptr [_tick_timer_step]
.Lprotected_divide:
    xor edx, edx
    div word ptr [_pit_divisor]
    mov word ptr [_protected_tick_count], ax
    call_hook 0, .Lprotected_return
    ret
    .size poll_protected_timer_, .-poll_protected_timer_
.else
    .globl timer_irq_handler_
    .type timer_irq_handler_, @function
timer_irq_handler_:
    push ds
    push es
    # Separate size prefixes retain the original 66-before-CS byte ordering.
    data16
    mov ds, word ptr cs:[_driver_data_selector]
    data16
    mov es, word ptr cs:[_driver_data_selector]
    pushad
    call_hook 1, .Lirq_vsync
    cmp dword ptr [_timer_vsync], 0
    jz .Lirq_count
    cmp byte ptr [_driver_windows_mode], 0
    jnz .Lirq_count
    cmp byte ptr [_pit_sync_pending], 0
    jnz .Lirq_program
    wait_retrace .Lirq_retrace
.Lirq_program:
    mov bx, word ptr [_pit_period]
    sub bx, word ptr [_tick_timer_step]
    mov al, 0x30
    out 0x43, al
    mov al, bl
    out 0x40, al
    mov al, bh
    out 0x40, al
.Lirq_count:
    mov al, 0x20
    out 0x20, al
    inc dword ptr [_tick_count]
    inc dword ptr [_irq_tick_count]
    cmp byte ptr [_timer_reentrant], 1
    jz .Lirq_return
    mov byte ptr [_timer_reentrant], 1
    sti
    call_hook 0, .Lirq_hook_2
    call_hook 2, .Lirq_chain
    mov ax, word ptr [_pit_period]
    add word ptr [_bios_tick_fraction], ax
    jnc .Lirq_done
    pushfd
    lcall [_saved_dos_timer_vector]
.Lirq_done:
    mov byte ptr [_timer_reentrant], 0
.Lirq_return:
    popad
    pop es
    pop ds
    iretd
    .size timer_irq_handler_, .-timer_irq_handler_
.endif

.section .note.GNU-stack,"",@progbits
