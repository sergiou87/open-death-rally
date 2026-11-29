.intel_syntax noprefix
.text

.ifndef OPERATION
    .set OPERATION, 0
.endif

.macro write_byte register, value
    mov dx, word ptr [_gus_register_port]
    mov al, \register
    out dx, al
    add dl, 2
    .if \value
        mov al, \value
    .else
        xor al, al
    .endif
    out dx, al
.endm

.macro write_word register, value
    mov dx, word ptr [_gus_register_port]
    mov al, \register
    out dx, al
    inc dl
    .if \value
        mov ax, \value
    .else
        xor ax, ax
    .endif
    out dx, ax
.endm

.if OPERATION == 0
    .globl gus_prepare_dma_
    .type gus_prepare_dma_, @function
gus_prepare_dma_:
    pushad
    pushfd
    cli
    mov dx, word ptr [_gus_base_port]
    add dl, 0x0e
    mov al, 0x80
    out dx, al
    mov dx, word ptr [_gus_base_port]
    add dl, 0x0c
    mov al, 0x39
    out dx, al
    mov dx, word ptr [_gus_base_port]
    add dl, 0x0a
    mov al, 0xaa
    out dx, al
    mov dx, word ptr [_gus_dma_control_port]
    mov al, 4
    out dx, al
    mov dx, word ptr [_gus_dma_data_port]
    mov al, 0x80
    out dx, al
    in al, dx
    write_byte 0x46, 0xff
    write_byte 0x47, 0xff
    mov dx, word ptr [_gus_dma_control_port]
    mov al, 4
    out dx, al
    mov dx, word ptr [_gus_dma_data_port]
    xor al, al
    out dx, al
    in al, dx
    write_byte 0x45, 0
    write_byte 0x45, 0x22
    popfd
    popad
    ret
    .size gus_prepare_dma_, .-gus_prepare_dma_
.elseif OPERATION == 1
    .globl gus_configure_dma_
    .type gus_configure_dma_, @function
gus_configure_dma_:
    pushad
    pushfd
    cli
    mov dx, word ptr [_gus_base_port]
    add dl, 0x0f
    mov al, 5
    out dx, al
    mov dx, word ptr [_gus_control_port]
    mov al, 0x1b
    out dx, al
    mov dx, word ptr [_gus_voice_port]
    xor al, al
    out dx, al
    mov dx, word ptr [_gus_base_port]
    add dl, 0x0f
    xor al, al
    out dx, al
    mov dx, word ptr [_gus_control_port]
    mov al, 0x1b
    out dx, al
    mov dx, word ptr [_gus_irq_dma_port]
    movzx eax, byte ptr [_gus_dma_channel]
    mov al, byte ptr [_gus_dma_map + eax]
    or al, 0x80
    out dx, al
    mov dx, word ptr [_gus_control_port]
    mov al, 0x5b
    out dx, al
    mov dx, word ptr [_gus_irq_dma_port]
    movzx eax, byte ptr [_gus_irq]
    mov al, byte ptr [_gus_irq_map + eax]
    out dx, al
    mov dx, word ptr [_gus_control_port]
    mov al, 0x1b
    out dx, al
    mov dx, word ptr [_gus_irq_dma_port]
    movzx eax, byte ptr [_gus_dma_channel]
    mov al, byte ptr [_gus_dma_map + eax]
    out dx, al
    mov dx, word ptr [_gus_control_port]
    mov al, 0x5b
    out dx, al
    mov dx, word ptr [_gus_irq_dma_port]
    movzx eax, byte ptr [_gus_irq]
    mov al, byte ptr [_gus_irq_map + eax]
    out dx, al
    mov dx, word ptr [_gus_voice_port]
    xor al, al
    out dx, al
    popfd
    popad
    ret
    .size gus_configure_dma_, .-gus_configure_dma_
.elseif OPERATION == 2
    .globl stop_sound_backend_20_
    .type stop_sound_backend_20_, @function
stop_sound_backend_20_:
    pushad
    pushfd
    cli
    mov al, 0x20
    call gus_stop_all_voices_
    call gus_prepare_dma_
    call gus_configure_dma_
    mov al, byte ptr [_gus_irq]
    call restore_irq_mask_
    mov edx, dword ptr [_saved_gus_dos_irq_offset]
    mov ecx, dword ptr [_saved_gus_dos_irq_selector]
    mov eax, edx
    or eax, ecx
    jz .Ldone
    mov al, byte ptr [_gus_irq]
    call set_dos_irq_vector_
.Ldone:
    popfd
    popad
    ret
    .size stop_sound_backend_20_, .-stop_sound_backend_20_
.elseif OPERATION == 3
    .globl gus_stop_all_voices_
    .type gus_stop_all_voices_, @function
gus_stop_all_voices_:
    pushad
    pushfd
    cli
    push eax
    mov dx, word ptr [_gus_control_port]
    mov al, 0x1b
    out dx, al
    mov dx, word ptr [_gus_voice_port]
    xor al, al
    out dx, al
    xor edi, edi
    xor al, al
    call gus_write_dram_
    inc edi
    call gus_write_dram_
    write_byte 0x4c, 0
    call gus_wait_70_reads_
    inc al
    out dx, al
    call gus_wait_70_reads_
    mov dx, word ptr [_gus_port_100]
    mov al, 3
    out dx, al
    call gus_wait_70_reads_
    xor al, al
    out dx, al
    call gus_wait_70_reads_
    write_byte 0x41, 0
    write_byte 0x45, 0
    write_byte 0x49, 0
    mov dx, word ptr [_gus_register_port]
    mov al, 0x0e
    out dx, al
    add dl, 2
    pop eax
    movzx eax, al
    mov byte ptr [_gus_active_voices], al
    dec al
    mov bx, word ptr [_gus_voice_rate_table + eax * 2]
    mov word ptr [_gus_output_rate], bx
    mov al, byte ptr [_gus_voice_control_table + eax]
    out dx, al
    mov cx, 32
.Lreset_voice:
    mov dx, word ptr [_gus_voice_port]
    mov al, cl
    dec al
    out dx, al
    write_byte 0, 3
    write_byte 0x0d, 3
    write_word 1, 0x400
    write_word 2, 0
    write_word 3, 0
    write_word 4, 0
    write_word 5, 0
    write_byte 6, 0x3f
    write_byte 7, 0x10
    write_byte 8, 0xe0
    mov dx, word ptr [_gus_register_port]
    mov al, 9
    out dx, al
    inc dl
    mov ax, word ptr [_gus_volume_table]
    out dx, ax
    write_word 0x0a, 0
    write_word 0x0b, 0
    write_byte 0x0c, 8
    dec cx
    jnz .Lreset_voice
    mov edx, 0x158
    mov eax, 0x88000000
    movzx ebx, word ptr [_gus_output_rate]
    div ebx
    mov dword ptr [_gus_frequency_scale], eax
    write_byte 0x4c, 7
    xor eax, eax
    mov word ptr [_gus_timer_remaining], ax
    mov ecx, 32
    xor ebx, ebx
.Lclear_channels:
    mov dword ptr [_gus_channel_pitch + ebx * 4], eax
    mov dword ptr [_gus_channel_volume + ebx * 4], eax
    mov dword ptr [_gus_channel_pan + ebx * 4], 0x8000
    inc ebx
    loop .Lclear_channels
    popfd
    popad
    ret
    .size gus_stop_all_voices_, .-gus_stop_all_voices_
.elseif OPERATION == 4
    .globl gus_schedule_timer_
    .type gus_schedule_timer_, @function
gus_schedule_timer_:
    push eax
    push edx
    push ebp
    push eax
    write_byte 0x45, 0
    mov dx, word ptr [_gus_register_port]
    mov al, 0x46
    out dx, al
    add dx, 2
    xor ebp, ebp
    pop eax
    cmp word ptr [_gus_timer_remaining], 0
    jne .Ltimer_pending
    inc ebp
    mov word ptr [_gus_timer_remaining], ax
.Ltimer_pending:
    cmp word ptr [_gus_timer_remaining], 0x1fe
    jbe .Ltimer_tail
    mov ax, 0xff
    jmp .Ltimer_count
.Ltimer_tail:
    mov ax, word ptr [_gus_timer_remaining]
    cmp ax, 0xff
    jbe .Ltimer_count
    movzx eax, ax
    shr eax, 1
.Ltimer_count:
    sub word ptr [_gus_timer_remaining], ax
    not al
    out dx, al
    write_byte 0x45, 4
    mov dx, word ptr [_gus_dma_control_port]
    mov al, 4
    out dx, al
    inc dl
    mov al, 1
    out dx, al
    mov dx, word ptr [_gus_irq_status_port]
    in al, dx
    mov dx, word ptr [_gus_register_port]
    mov al, 0x8f
    out dx, al
    add dl, 2
    in al, dx
    or ebp, ebp
    jz .Ltimer_continuing
    pop ebp
    pop edx
    pop eax
    clc
    ret
.Ltimer_continuing:
    pop ebp
    pop edx
    pop eax
    stc
    ret
    .size gus_schedule_timer_, .-gus_schedule_timer_
.elseif OPERATION == 5
    .globl service_gus_dma_
    .type service_gus_dma_, @function
service_gus_dma_:
    pushad
    cmp dword ptr [_gus_stream_phase], 3
    jne .Lstream_ready
    call gus_get_current_address_
    lea eax, [eax + eax * 2]
    mov ebx, dword ptr [_gus_stream_size]
    add ebx, 0x20
    cmp eax, ebx
    jae .Lstream_done
.Lstream_ready:
    cmp dword ptr [_gus_stream_delay], 0
    je .Lstream_render
    dec dword ptr [_gus_stream_delay]
    jmp .Lstream_transfer
.Lstream_render:
    mov edi, dword ptr [_gus_stream_buffer]
    mov edx, dword ptr [_gus_stream_size]
    shr edx, 1
    add edx, edi
    mov eax, dword ptr [_gus_stream_size]
    shr eax, 2
    call render_software_mixer_
.Lstream_transfer:
    mov al, byte ptr [_gus_dma_channel]
    mov dl, 0x48
    mov esi, dword ptr [_gus_stream_buffer]
    mov ecx, dword ptr [_gus_stream_size]
    shr ecx, 1
    call program_dma_transfer_
    mov dx, word ptr [_gus_register_port]
    mov al, 0x42
    out dx, al
    inc dl
    mov eax, dword ptr [_gus_stream_size]
    imul eax, dword ptr [_gus_stream_phase]
    shr eax, 1
    add eax, 0x20
    shr eax, 4
    cmp byte ptr [_gus_dma_channel], 3
    jbe .Lstream_address
    shr eax, 1
.Lstream_address:
    out dx, ax
    mov dx, word ptr [_gus_register_port]
    mov al, 0x41
    out dx, al
    add dl, 2
    in al, dx
    mov al, 0x41
    cmp byte ptr [_gus_dma_channel], 3
    jbe .Lstream_start
    or al, 4
.Lstream_start:
    out dx, al
    mov eax, 60
    mov word ptr [_gus_timer_remaining], 0
    call gus_schedule_timer_
.Lstream_done:
    popad
    ret
    .size service_gus_dma_, .-service_gus_dma_
.elseif OPERATION == 6
    .globl start_sound_backend_20_
    .type start_sound_backend_20_, @function
start_sound_backend_20_:
    pushad
    pushfd
    cli
    push eax
    mov al, byte ptr [_gus_irq]
    call get_dos_irq_vector_
    mov dword ptr [_saved_gus_dos_irq_selector], ecx
    mov dword ptr [_saved_gus_dos_irq_offset], edx
    mov edx, offset gus_irq_entry_
    mov cx, cs
    mov al, byte ptr [_gus_irq]
    call set_dos_irq_vector_
    mov al, byte ptr [_gus_irq]
    call unmask_irq_
    write_byte 0x4c, 7
    pop eax
    test eax, eax
    jne .Lstart_software
    mov byte ptr [_gus_hardware_mixing], 1
    mov ax, word ptr [_mixer_tick_period]
    call gus_schedule_timer_
    jmp .Lstart_done
.Lstart_software:
    mov byte ptr [_gus_hardware_mixing], 0
    mov dx, word ptr [_gus_voice_port]
    xor al, al
    out dx, al
    mov eax, 0x10
    call gus_set_start_address_
    call gus_set_current_address_
    imul eax, dword ptr [_gus_stream_size], 6
    shr eax, 2
    add eax, 0x0f
    call gus_set_end_address_
    xor edx, edx
    movzx eax, word ptr [_sound_rate]
    shl eax, 10
    movzx ebx, word ptr [_gus_output_rate]
    push ebx
    shr ebx, 1
    add eax, ebx
    pop ebx
    idiv ebx
    push eax
    call gus_set_frequency_
    xor al, al
    call gus_set_pan_
    mov eax, 0xffff
    call gus_ramp_volume_
    mov dx, word ptr [_gus_voice_port]
    mov al, 1
    out dx, al
    imul eax, dword ptr [_gus_stream_size], 8
    shr eax, 2
    add eax, 0x10
    call gus_set_start_address_
    call gus_set_current_address_
    imul eax, dword ptr [_gus_stream_size], 14
    shr eax, 2
    add eax, 0x0f
    call gus_set_end_address_
    pop eax
    call gus_set_frequency_
    mov al, 0x0f
    call gus_set_pan_
    mov eax, 0xffff
    call gus_ramp_volume_
    xor esi, esi
    mov eax, esi
.Lstart_voice:
    mov dx, word ptr [_gus_voice_port]
    out dx, al
.Lstart_wait:
    mov dx, word ptr [_gus_register_port]
    mov al, 0x8d
    out dx, al
    add dl, 2
    in al, dx
    shr al, 1
    jnc .Lstart_wait
    inc esi
    cmp esi, 2
    jne .Lstart_voice
    mov dx, word ptr [_gus_voice_port]
    xor al, al
    out dx, al
    call gus_stop_voice_
    mov dx, word ptr [_gus_voice_port]
    mov al, 1
    out dx, al
    call gus_stop_voice_
    mov dx, word ptr [_gus_register_port]
    mov al, 0x49
    out dx, al
    add dl, 2
    mov al, 2
    cmp byte ptr [_gus_dma_channel], 3
    jbe .Lstart_dma_mode
    or al, 4
.Lstart_dma_mode:
    out dx, al
    mov dx, word ptr [_gus_register_port]
    mov al, 0x41
    out dx, al
    add dl, 2
    in al, dx
.Lstart_done:
    popfd
    popad
    ret
    .size start_sound_backend_20_, .-start_sound_backend_20_
.elseif OPERATION == 7
    .globl gus_clear_irq_status_
    .type gus_clear_irq_status_, @function
gus_clear_irq_status_:
    push eax
    push edx
    mov dx, word ptr [_gus_irq_status_port]
    in al, dx
    mov dx, word ptr [_gus_register_port]
    mov al, 0x41
    out dx, al
    add dl, 2
    in al, dx
    mov dx, word ptr [_gus_register_port]
    mov al, 0x49
    out dx, al
    add dl, 2
    in al, dx
    mov dx, word ptr [_gus_register_port]
    mov al, 0x8f
    out dx, al
    add dl, 2
    in al, dx
    pop edx
    pop eax
    ret
    .size gus_clear_irq_status_, .-gus_clear_irq_status_
.endif

.section .note.GNU-stack,"",@progbits
