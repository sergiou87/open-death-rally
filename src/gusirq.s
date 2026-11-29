.intel_syntax noprefix
.text

.globl gus_irq_entry_
.type gus_irq_entry_, @function
gus_irq_entry_:
    push ds
    push es
    data16
    mov ds, word ptr cs:[_driver_data_selector]
    data16
    mov es, word ptr cs:[_driver_data_selector]
    pushad
    mov al, 0x20
    cmp byte ptr [_gus_irq], 7
    jbe .Leoi_master
    out 0xa0, al
.Leoi_master:
    out 0x20, al
.Lirq_loop:
    mov dx, word ptr [_gus_irq_status_port]
    in al, dx
    or al, al
    jz .Lirq_done
    test al, 4
    jz .Lcheck_dma_irq
    cmp byte ptr [_gus_hardware_mixing], 1
    jne .Lsoftware_timer
    mov ax, word ptr [_mixer_tick_period]
    call gus_schedule_timer_
    jc .Lirq_done
    sti
    call dword ptr [_mixer_callback_a]
    call dword ptr [_mixer_callback_b]
    call service_gus_channels_
    jmp .Lirq_again
.Lsoftware_timer:
    mov dx, word ptr [_gus_register_port]
    mov al, 0x45
    out dx, al
    add dl, 2
    xor al, al
    out dx, al
    mov dx, word ptr [_gus_dma_control_port]
    mov al, 4
    out dx, al
    mov dx, word ptr [_gus_dma_data_port]
    mov al, 0x80
    out dx, al
    in al, dx
    xor al, al
    out dx, al
    mov al, byte ptr [_gus_dma_channel]
    mov dl, 0x48
    mov esi, dword ptr [_gus_stream_buffer]
    mov ecx, dword ptr [_gus_stream_size]
    shr ecx, 1
    add esi, ecx
    call program_dma_transfer_
    mov dx, word ptr [_gus_register_port]
    mov al, 0x42
    out dx, al
    inc dl
    mov ebx, dword ptr [_gus_stream_size]
    shl ebx, 2
    mov eax, dword ptr [_gus_stream_size]
    imul eax, dword ptr [_gus_stream_phase]
    shr eax, 1
    add eax, 0x20
    add eax, ebx
    shr eax, 4
    cmp byte ptr [_gus_dma_channel], 3
    jbe .Ldma_addr_8bit
    shr eax, 1
.Ldma_addr_8bit:
    out dx, ax
    inc dword ptr [_gus_stream_phase]
    cmp dword ptr [_gus_stream_phase], 6
    jb .Lstart_dma
    mov esi, dword ptr [_gus_stream_buffer]
    mov edi, dword ptr [_gus_stream_size]
    lea edi, [edi + edi * 2]
    add edi, 0x20
    mov al, byte ptr [esi]
    call gus_write_dram_
    inc edi
    mov al, byte ptr [esi + 1]
    call gus_write_dram_
    mov esi, dword ptr [_gus_stream_size]
    shr esi, 1
    add esi, dword ptr [_gus_stream_buffer]
    imul edi, dword ptr [_gus_stream_size], 11
    add edi, 0x20
    mov al, byte ptr [esi]
    call gus_write_dram_
    inc edi
    mov al, byte ptr [esi + 1]
    call gus_write_dram_
    mov dword ptr [_gus_stream_phase], 0
.Lstart_dma:
    mov dx, word ptr [_gus_register_port]
    mov al, 0x41
    out dx, al
    add dl, 2
    in al, dx
    mov al, 0x41
    cmp byte ptr [_gus_dma_channel], 3
    jbe .Ldma_ctl_8bit
    or al, 4
.Ldma_ctl_8bit:
    out dx, al
    jmp .Lirq_again
.Lcheck_dma_irq:
    test al, 0x80
    jz .Lirq_again
    mov dx, word ptr [_gus_register_port]
    mov al, 0x41
    out dx, al
    add dl, 2
    in al, dx
.Lirq_again:
    jmp .Lirq_loop
.Lirq_done:
    popad
    pop es
    pop ds
    iretd
.size gus_irq_entry_, .-gus_irq_entry_

.section .note.GNU-stack,"",@progbits
