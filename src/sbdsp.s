.intel_syntax noprefix
.text

.ifndef OPERATION
    .set OPERATION, 0
.endif

.if OPERATION == 0
    .globl write_sb_dsp_command_
    .type write_sb_dsp_command_, @function
write_sb_dsp_command_:
    push eax
    push edx
    mov dx, word ptr [_sb_dsp_write_status_port]
    mov ah, al
.Lwrite_wait:
    in al, dx
    or al, al
    js .Lwrite_wait
    mov dx, word ptr [_sb_dsp_write_port]
    mov al, ah
    out dx, al
    pop edx
    pop eax
    ret
    .size write_sb_dsp_command_, .-write_sb_dsp_command_
.elseif OPERATION == 1
    .globl read_sb_dsp_
    .type read_sb_dsp_, @function
read_sb_dsp_:
    push edx
    push eax
    push ecx
    mov dx, word ptr [_sb_dsp_read_status_port]
    mov ecx, 0x400
.Lread_wait:
    dec ecx
    jz .Ltimeout
    in al, dx
    or al, al
    jns .Lread_wait
    pop ecx
    pop eax
    mov dx, word ptr [_sb_dsp_read_port]
    in al, dx
    pop edx
    ret
.Ltimeout:
    push 0x21
    call driver_fatal_error_
    add esp, 4
    .size read_sb_dsp_, .-read_sb_dsp_
.elseif OPERATION == 2
    .globl get_sb_dsp_version_
    .type get_sb_dsp_version_, @function
get_sb_dsp_version_:
    xor eax, eax
    mov al, 0xe1
    call write_sb_dsp_command_
    call read_sb_dsp_
    mov ah, al
    call read_sb_dsp_
    ret
    .size get_sb_dsp_version_, .-get_sb_dsp_version_
.elseif OPERATION == 3
    .globl configure_sb_stereo_
    .type configure_sb_stereo_, @function
configure_sb_stereo_:
    pushad
    call get_sb_dsp_version_
    cmp ah, 3
    jb .Ldone
    mov dx, word ptr [_sb_mixer_port]
    mov al, 0x0e
    out dx, al
    inc dl
    in al, dx
    or al, 0x20
    and al, 0xfd
    cmp byte ptr [_sb_stereo], 0
    jz .Lwrite_mode
    or al, 2
.Lwrite_mode:
    out dx, al
.Ldone:
    popad
    ret
    .size configure_sb_stereo_, .-configure_sb_stereo_
.elseif OPERATION == 4
    .globl configure_sb_ports_
    .type configure_sb_ports_, @function
configure_sb_ports_:
    mov word ptr [_sb_base_port], ax
    mov byte ptr [_sb_irq], bl
    mov byte ptr [_sb_dma_channel], cl
    mov ax, word ptr [_sb_base_port]
    add al, 4
    mov word ptr [_sb_mixer_port], ax
    inc al
    mov word ptr [_sb_mixer_data_port], ax
    inc al
    mov word ptr [_sb_dsp_reset_port], ax
    add al, 4
    mov word ptr [_sb_dsp_read_port], ax
    add al, 2
    mov word ptr [_sb_dsp_write_port], ax
    mov word ptr [_sb_dsp_write_status_port], ax
    add al, 2
    mov word ptr [_sb_dsp_read_status_port], ax
    mov word ptr [_sb_ack_8_port], ax
    inc al
    mov word ptr [_sb_ack_16_port], ax
    ret
    .size configure_sb_ports_, .-configure_sb_ports_
.elseif OPERATION == 5
    .globl start_sound_backend_sb_
    .type start_sound_backend_sb_, @function
start_sound_backend_sb_:
    pushad
    cmp byte ptr [_sound_device], 0x13
    je .Lauto_dma
    mov al, 0xd0
    call write_sb_dsp_command_
    mov al, 0x40
    call write_sb_dsp_command_
    mov al, byte ptr [_sb_time_constant]
    call write_sb_dsp_command_
    mov al, 0xd1
    call write_sb_dsp_command_
    call service_sb_irq_
    jmp .Lplayback_ready
.Lauto_dma:
    mov al, 0xda
    cmp byte ptr [_sb_dma_channel], 3
    jbe .Lexit_dma
    mov al, 0xd9
.Lexit_dma:
    call write_sb_dsp_command_
    mov al, 0x40
    call write_sb_dsp_command_
    mov al, byte ptr [_sb_time_constant]
    call write_sb_dsp_command_
    mov al, 0x45
    cmp byte ptr [_sb_dma_channel], 3
    jbe .Lcontinue_dma
    mov al, 0x47
.Lcontinue_dma:
    call write_sb_dsp_command_
    mov al, 0xd1
    call write_sb_dsp_command_
    call service_sb_irq_
.Lplayback_ready:
    popad
    ret
    .size start_sound_backend_sb_, .-start_sound_backend_sb_
.elseif OPERATION == 6
    .globl service_sb_irq_
    .type service_sb_irq_, @function
service_sb_irq_:
    push eax
    push ebx
    push edx
    mov dx, word ptr [_sb_ack_8_port]
    cmp byte ptr [_sb_dma_channel], 3
    jbe .Lack
    mov dx, word ptr [_sb_ack_16_port]
.Lack:
    in al, dx
    cmp byte ptr [_sound_device], 0x19
    je .Lrestart_dma
    cmp byte ptr [_sound_device], 0x1a
    jne .Lblock
.Lrestart_dma:
    mov al, byte ptr [_sb_dma_channel]
    mov dl, 0x48
    mov esi, dword ptr [_sb_dma_buffer_address]
    mov ecx, dword ptr [_sb_dma_buffer_size]
    call program_dma_transfer_
.Lblock:
    mov ebx, dword ptr [_sb_dsp_block_size]
    dec ebx
    cmp byte ptr [_sound_device], 0x13
    jne .Llegacy
    mov al, 0xc0
    cmp byte ptr [_sb_dma_channel], 3
    jbe .Lsb16_command
    mov al, 0xb0
.Lsb16_command:
    call write_sb_dsp_command_
    cmp byte ptr [_sb_stereo], 0
    setne al
    shl al, 5
    cmp byte ptr [_sb_dma_channel], 3
    jbe .Lsb16_mode
    or al, 0x10
.Lsb16_mode:
    call write_sb_dsp_command_
    mov al, bl
    call write_sb_dsp_command_
    mov al, bh
    call write_sb_dsp_command_
    jmp .Lstarted
.Llegacy:
    cmp word ptr [_sb_time_constant], 210
    ja .Lhigh_speed
    mov al, 0x14
    call write_sb_dsp_command_
    mov al, bl
    call write_sb_dsp_command_
    mov al, bh
    call write_sb_dsp_command_
    jmp .Lstarted
.Lhigh_speed:
    mov al, 0x48
    call write_sb_dsp_command_
    mov al, bl
    call write_sb_dsp_command_
    mov al, bh
    call write_sb_dsp_command_
    mov al, 0x91
    call write_sb_dsp_command_
.Lstarted:
    mov byte ptr [_sb_transfer_started], 1
    pop edx
    pop ebx
    pop eax
    ret
    .size service_sb_irq_, .-service_sb_irq_
.elseif OPERATION == 7
    .globl sb_stream_tick_
    .type sb_stream_tick_, @function
sb_stream_tick_:
    pushad
    cmp byte ptr [_sound_device], 0x19
    je .Lstream_single_cycle
    cmp byte ptr [_sound_device], 0x1a
    je .Lstream_single_cycle
    mov al, byte ptr [_sb_dma_channel]
    call read_dma_remaining_
    cmp byte ptr [_sound_device], 0x11
    je .Lstream_remaining
    shr eax, 1
.Lstream_remaining:
    mov ebx, dword ptr [_sb_dma_buffer_address]
    mov edx, dword ptr [_sb_frame_samples]
    mov ecx, edx
    shl ecx, 1
    cmp dword ptr [_sb_current_pointer], ebx
    jne .Lstream_middle
    cmp eax, ecx
    jbe .Lstream_render
    jmp .Lstream_exit_poll
.Lstream_middle:
    add ebx, edx
    cmp dword ptr [_sb_current_pointer], ebx
    jne .Lstream_last
    cmp eax, edx
    jbe .Lstream_render
    cmp eax, ecx
    ja .Lstream_render
    jmp .Lstream_exit_poll
.Lstream_last:
    cmp eax, edx
    jbe .Lstream_exit_poll
.Lstream_render:
    mov eax, edx
    mov edi, dword ptr [_sb_current_pointer]
    call render_software_mixer_
    mov eax, dword ptr [_sb_frame_samples]
    cmp byte ptr [_sound_device], 0x11
    je .Lstream_advance
    shl eax, 1
    cmp byte ptr [_sb_dma_channel], 3
    jbe .Lstream_advance
    shl eax, 1
.Lstream_advance:
    mov ebx, eax
    shl ebx, 1
    add ebx, eax
    add ebx, dword ptr [_sb_dma_buffer_address]
    add dword ptr [_sb_current_pointer], eax
    cmp dword ptr [_sb_current_pointer], ebx
    jne .Lstream_exit_poll
    mov eax, dword ptr [_sb_dma_buffer_address]
    mov dword ptr [_sb_current_pointer], eax
.Lstream_exit_poll:
    jmp .Lstream_done
.Lstream_single_cycle:
    mov eax, dword ptr [_sb_frame_samples]
    cmp byte ptr [_sound_device], 0x19
    je .Lstream_restart_boundary
    shl eax, 1
.Lstream_restart_boundary:
    mov ebx, eax
    shl ebx, 2
    add ebx, dword ptr [_sb_dma_buffer_address]
    cmp dword ptr [_sb_current_pointer], ebx
    jne .Lstream_restart_render
    cmp byte ptr [_sb_transfer_started], 1
    jne .Lstream_done
    mov byte ptr [_sb_transfer_started], 0
.Lstream_restart_render:
    mov eax, dword ptr [_sb_frame_samples]
    mov edi, dword ptr [_sb_current_pointer]
    call render_software_mixer_
    mov eax, dword ptr [_sb_frame_samples]
    cmp byte ptr [_sound_device], 0x19
    je .Lstream_restart_advance
    shl eax, 1
.Lstream_restart_advance:
    mov ebx, dword ptr [_sb_buffer_bytes]
    add eax, dword ptr [_sb_current_pointer]
    add ebx, dword ptr [_sb_dma_buffer_address]
    cmp eax, ebx
    jne .Lstream_restart_publish
    mov eax, dword ptr [_sb_dma_buffer_address]
.Lstream_restart_publish:
    mov dword ptr [_sb_current_pointer], eax
.Lstream_done:
    popad
    ret
    .size sb_stream_tick_, .-sb_stream_tick_
.endif

.section .note.GNU-stack,"",@progbits
