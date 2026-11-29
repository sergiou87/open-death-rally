.intel_syntax noprefix
.text

.ifdef FINALIZE
    .globl finalize_native_driver_
    .type finalize_native_driver_, @function
finalize_native_driver_:
    pushad
    mov ax, word ptr [_original_pic_mask]
    out 0x21, al
    mov al, ah
    out 0xa1, al
    mov ax, word ptr [_graphics_selector]
    call free_ldt_selector_
    mov ax, word ptr [_console_selector]
    call free_ldt_selector_
    sti
    popad
    ret
    .size finalize_native_driver_, .-finalize_native_driver_
.else
    .globl initialize_native_driver_
    .type initialize_native_driver_, @function
initialize_native_driver_:
    data16 mov word ptr [_driver_data_selector], ds
    push ds
    pop es
    pushad
    mov ax, 0x400
    int 0x31
    mov edi, offset _irq_interrupts
    mov ecx, 8
.Lmaster:
    mov byte ptr [edi], dh
    inc edi
    inc dh
    loop .Lmaster
    mov ecx, 8
.Lslave:
    mov byte ptr [edi], dl
    inc edi
    inc dl
    loop .Lslave
    in al, 0xa1
    mov ah, al
    in al, 0x21
    mov word ptr [_original_pic_mask], ax
    mov word ptr [_saved_pic_mask], ax
    sti
    call allocate_ldt_selector_
    mov word ptr [_graphics_selector], ax
    mov ebx, 0xa0000
    call set_ldt_base_
    mov ebx, 0x10000
    call set_ldt_limit_
    call allocate_ldt_selector_
    mov word ptr [_console_selector], ax
    mov ebx, 0xb8000
    call set_ldt_base_
    mov ebx, 0x8000
    call set_ldt_limit_
    popad
    ret
    .size initialize_native_driver_, .-initialize_native_driver_
.endif

.section .note.GNU-stack,"",@progbits
