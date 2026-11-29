.intel_syntax noprefix
.text

.ifndef OPERATION
    .set OPERATION, 0
.endif

.if OPERATION == 0
    .globl sb_irq_handler_
    .type sb_irq_handler_, @function
sb_irq_handler_:
    push ds
    push es
    data16
    mov ds, word ptr cs:[_driver_data_selector]
    data16
    mov es, word ptr cs:[_driver_data_selector]
    push eax
    mov al, 0x20
    cmp byte ptr [_sb_irq], 7
    jbe .Lmaster
    out 0xa0, al
.Lmaster:
    out 0x20, al
    sti
    call service_sb_irq_
    pop eax
    pop es
    pop ds
    iretd
    .size sb_irq_handler_, .-sb_irq_handler_
.elseif OPERATION == 1
    .globl install_sb_irq_
    .type install_sb_irq_, @function
install_sb_irq_:
    pushad
    pushfd
    cli
    push eax
    mov eax, dword ptr [_saved_sb_dos_irq_selector]
    or eax, dword ptr [_saved_sb_dos_irq_offset]
    jnz .Linstall
    mov al, byte ptr [_sb_irq]
    call get_dos_irq_vector_
    mov dword ptr [_saved_sb_dos_irq_selector], ecx
    mov dword ptr [_saved_sb_dos_irq_offset], edx
.Linstall:
    pop edx
    mov cx, cs
    mov al, byte ptr [_sb_irq]
    call set_dos_irq_vector_
    mov al, byte ptr [_sb_irq]
    call unmask_irq_
    popfd
    popad
    ret
    .size install_sb_irq_, .-install_sb_irq_
.elseif OPERATION == 2
    .globl restore_sb_irq_
    .type restore_sb_irq_, @function
restore_sb_irq_:
    pushad
    pushfd
    cli
    call reset_sb_dsp_
    xor al, al
    call configure_sb_stereo_
    mov al, 0xd3
    call write_sb_dsp_command_
    mov al, byte ptr [_sb_irq]
    call restore_irq_mask_
    mov edx, dword ptr [_saved_sb_dos_irq_offset]
    mov ecx, dword ptr [_saved_sb_dos_irq_selector]
    mov eax, edx
    or eax, ecx
    jz .Lrestored
    mov al, byte ptr [_sb_irq]
    call set_dos_irq_vector_
.Lrestored:
    popfd
    popad
    ret
    .size restore_sb_irq_, .-restore_sb_irq_
.elseif OPERATION == 3
    .globl reset_sb_dsp_
    .type reset_sb_dsp_, @function
reset_sb_dsp_:
    pushad
    mov dx, word ptr [_sb_dsp_reset_port]
    mov al, 1
    out dx, al
    .rept 8
        in al, dx
    .endr
    xor al, al
    out dx, al
    mov ebx, 0x80
.Lretry:
    mov dx, word ptr [_sb_dsp_read_status_port]
    mov ecx, 0x400
.Lpoll:
    in al, dx
    or al, al
    js .Lresponse
    loop .Lpoll
    stc
    jmp .Lstatus
.Lresponse:
    mov dx, word ptr [_sb_dsp_read_port]
    in al, dx
    clc
.Lstatus:
    jnc .Lversion
    dec ebx
    jz .Lreset_error
    jmp .Lretry
.Lversion:
    call get_sb_dsp_version_
    mov word ptr [_sb_dsp_version], ax
    popad
    ret
.Lreset_error:
    push 0x20
    call driver_fatal_error_
    add esp, 4
    .size reset_sb_dsp_, .-reset_sb_dsp_
.endif

.section .note.GNU-stack,"",@progbits
