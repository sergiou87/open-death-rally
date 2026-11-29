.intel_syntax noprefix
.text

.ifndef OPERATION
    .set OPERATION, 0
.endif

.macro read_current_voice_address
    pushfd
    cli
    mov dx, word ptr [_gus_voice_port]
    out dx, al
    mov dx, word ptr [_gus_register_port]
    mov al, 0x8a
    out dx, al
    inc dl
    in ax, dx
    and ax, 0x1fff
    movzx eax, ax
    mov ecx, eax
    shl ecx, 7
    mov dx, word ptr [_gus_register_port]
    mov al, 0x8b
    out dx, al
    inc dl
    in ax, dx
    popfd
    shr eax, 9
    or eax, ecx
.endm

.if OPERATION == 0
    .globl gus_wait_7_reads_
    .type gus_wait_7_reads_, @function
gus_wait_7_reads_:
    push eax
    push edx
    mov dx, word ptr [_gus_base_port]
    .rept 7
        in al, dx
    .endr
    pop edx
    pop eax
    ret
    .size gus_wait_7_reads_, .-gus_wait_7_reads_
.elseif OPERATION == 1
    .globl gus_wait_70_reads_
    .type gus_wait_70_reads_, @function
gus_wait_70_reads_:
    push ecx
    mov ecx, 10
.Lwait:
    call gus_wait_7_reads_
    loop .Lwait
    pop ecx
    ret
    .size gus_wait_70_reads_, .-gus_wait_70_reads_
.elseif OPERATION == 2
    .globl gus_stop_voice_
    .type gus_stop_voice_, @function
gus_stop_voice_:
    pushad
    mov dx, word ptr [_gus_register_port]
    mov al, 0
    out dx, al
    add dl, 2
    mov al, 0x0c
    out dx, al
    call gus_wait_7_reads_
    out dx, al
    popad
    ret
    .size gus_stop_voice_, .-gus_stop_voice_
.elseif OPERATION == 3
    .globl gus_get_current_address_
    .type gus_get_current_address_, @function
gus_get_current_address_:
    push ecx
    push edx
    read_current_voice_address
    pop edx
    pop ecx
    ret
    .size gus_get_current_address_, .-gus_get_current_address_
.elseif OPERATION == 4
    .globl gus_finish_irq_setup_
    .type gus_finish_irq_setup_, @function
gus_finish_irq_setup_:
    pushad
    pushfd
    cli
    mov dx, word ptr [_gus_control_port]
    mov al, 0x19
    out dx, al
    mov dx, word ptr [_gus_voice_port]
    xor al, al
    out dx, al
    popfd
    popad
    ret
    .size gus_finish_irq_setup_, .-gus_finish_irq_setup_
.elseif OPERATION == 5
    .globl gus_read_dram_
    .type gus_read_dram_, @function
gus_read_dram_:
    push edx
    pushfd
    cli
    mov dx, word ptr [_gus_register_port]
    mov al, 0x43
    out dx, al
    inc dl
    mov ax, si
    out dx, ax
    dec dx
    mov al, 0x44
    out dx, al
    add dl, 2
    shld eax, esi, 16
    out dx, al
    add dl, 2
    in al, dx
    movzx eax, al
    popfd
    pop edx
    ret
    .size gus_read_dram_, .-gus_read_dram_
.elseif OPERATION == 6
    .globl gus_write_dram_
    .type gus_write_dram_, @function
gus_write_dram_:
    push edx
    pushfd
    cli
    push eax
    mov dx, word ptr [_gus_register_port]
    mov al, 0x43
    out dx, al
    inc dx
    mov ax, di
    out dx, ax
    dec dx
    mov al, 0x44
    out dx, al
    add dl, 2
    shld eax, edi, 16
    out dx, al
    add dl, 2
    pop eax
    out dx, al
    popfd
    pop edx
    ret
    .size gus_write_dram_, .-gus_write_dram_
.elseif OPERATION == 7
    .globl configure_gus_ports_
    .type configure_gus_ports_, @function
configure_gus_ports_:
    push eax
    mov word ptr [_gus_base_port], ax
    mov byte ptr [_gus_irq], bl
    mov byte ptr [_gus_dma_channel], cl
    mov ax, word ptr [_gus_base_port]
    inc ah
    mov word ptr [_gus_port_100], ax
    inc al
    mov word ptr [_gus_port_101], ax
    inc al
    mov word ptr [_gus_voice_port], ax
    inc al
    mov word ptr [_gus_register_port], ax
    inc al
    mov word ptr [_gus_port_104], ax
    inc al
    mov word ptr [_gus_port_105], ax
    inc al
    mov word ptr [_gus_port_106], ax
    inc al
    mov word ptr [_gus_port_107], ax
    mov ax, word ptr [_gus_base_port]
    mov word ptr [_gus_control_port], ax
    add al, 6
    mov word ptr [_gus_irq_status_port], ax
    add al, 2
    mov word ptr [_gus_dma_control_port], ax
    inc al
    mov word ptr [_gus_dma_data_port], ax
    add al, 2
    mov word ptr [_gus_irq_dma_port], ax
    mov ax, word ptr [_gus_base_port]
    add ax, 0x506
    mov word ptr [_gus_aux_port], ax
    pop eax
    ret
    .size configure_gus_ports_, .-configure_gus_ports_
.elseif OPERATION == 8
    .globl gus_upload_dram_
    .type gus_upload_dram_, @function
gus_upload_dram_:
    pushad
.Lbank:
    mov dx, word ptr [_gus_register_port]
    mov al, 0x44
    out dx, al
    add dl, 2
    shld eax, edi, 16
    out dx, al
    mov dx, word ptr [_gus_register_port]
    mov al, 0x43
    out dx, al
    inc dx
    mov ax, di
.Lupload:
    out dx, ax
    add dl, 3
    outsb
    sub dl, 3
    inc ax
    loopne .Lupload
    jecxz .Luploaded
    mov di, ax
    add edi, 0x10000
    jmp .Lbank
.Luploaded:
    popad
    ret
    .size gus_upload_dram_, .-gus_upload_dram_
.elseif OPERATION == 9
    .globl gus_get_relative_position_
    .type gus_get_relative_position_, @function
gus_get_relative_position_:
    push ebx
    push ecx
    push edx
    mov ebx, dword ptr [_mixer_channel_sample + eax * 4]
    or ebx, ebx
    jnz .Lposition_live
    xor eax, eax
    jmp .Lposition_done
.Lposition_live:
    read_current_voice_address
    sub eax, dword ptr [ebx]
    mov dl, byte ptr [ebx + 0x10]
    and dl, 3
    cmp dl, 1
    jbe .Lposition_done
    mov ecx, eax
    mov dx, word ptr [_gus_register_port]
    mov al, 0x80
    out dx, al
    add dl, 2
    in al, dx
    test al, 0x40
    mov eax, ecx
    jz .Lposition_done
    sub eax, dword ptr [ebx + 0x0c]
    neg eax
    add eax, dword ptr [ebx + 0x0c]
.Lposition_done:
    pop edx
    pop ecx
    pop ebx
    ret
    .size gus_get_relative_position_, .-gus_get_relative_position_
.elseif OPERATION == 10
    .globl gus_read_aux_port_
    .type gus_read_aux_port_, @function
gus_read_aux_port_:
    push edx
    mov dx, word ptr [_gus_aux_port]
    in al, dx
    pop edx
    ret
    .size gus_read_aux_port_, .-gus_read_aux_port_
.endif

.section .note.GNU-stack,"",@progbits
