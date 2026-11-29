.intel_syntax noprefix
.text
.globl service_gus_channels_
.type service_gus_channels_, @function
service_gus_channels_:
    pushad
    xor edi, edi
    xor esi, esi
.Lprepare:
    cmp word ptr [_mixer_sample_ids+edi*2], 0
    je .Lnext_prepare
    mov dx, word ptr [_gus_voice_port]
    mov eax, edi
    out dx, al
    mov ax, word ptr [_gus_volume_table]
    call gus_ramp_volume_
    mov dword ptr [_gus_channel_volume+edi*4], 0
    bts esi, edi
.Lnext_prepare:
    inc edi
    cmp edi, dword ptr [_mixer_channel_count]
    jbe .Lprepare
.Lstop_pending:
    bsr eax, esi
    jz .Lupdate
    btr esi, eax
    mov dx, word ptr [_gus_voice_port]
    out dx, al
.Lwait_ramp:
    mov dx, word ptr [_gus_register_port]
    mov al, 0x8d
    out dx, al
    add dl, 2
    in al, dx
    shr al, 1
    jnc .Lwait_ramp
    mov dx, word ptr [_gus_register_port]
    mov al, 0
    out dx, al
    add dl, 2
    mov al, 2
    out dx, al
    call gus_wait_7_reads_
    out dx, al
    jmp .Lstop_pending
.Lupdate:
    xor edi, edi
.Lvoice:
    mov byte ptr [_gus_voice_control_dirty], 0
    mov dx, word ptr [_gus_voice_port]
    mov eax, edi
    out dx, al
    movzx esi, word ptr [_mixer_sample_ids+edi*2]
    or esi, esi
    jnz .Lnew_sample
    cmp byte ptr [_mixer_channel_flags+edi], 1
    je .Lparameters
    mov dx, word ptr [_gus_register_port]
    mov al, 0x80
    out dx, al
    add dl, 2
    in al, dx
    test al, 1
    setnz byte ptr [_mixer_channel_flags+edi]
    jmp .Lparameters
.Lnew_sample:
    .byte 0x66, 0x81, 0xfe  /* cmp si, 0xffff (imm16 encoding) */
    .word 0xffff
    je .Lparameters
    dec esi
    shl esi, 2
    add esi, dword ptr [_mixer_samples]
    mov esi, dword ptr [esi]
    mov dword ptr [_mixer_channel_sample+edi*4], esi
    mov eax, dword ptr [esi]
    add eax, dword ptr [_mixer_channel_mode+edi*4]
    mov dl, byte ptr [esi+16]
    and dl, 3
    jnz .Llooped
    cmp eax, dword ptr [esi+4]
    jb .Laddress
    mov word ptr [_mixer_sample_ids+edi*2], 0xffff
    mov dword ptr [_mixer_channel_volume+edi*4], 0
    mov byte ptr [_mixer_channel_flags+edi], 1
    jmp .Lnext_voice
.Llooped:
    cmp dl, 1
    jne .Lping_pong
    cmp eax, dword ptr [esi+4]
    jb .Laddress
    cmp eax, dword ptr [esi+8]
    jbe .Laddress
    sub eax, dword ptr [esi+8]
    mov ebp, dword ptr [esi+4]
    sub ebp, dword ptr [esi+8]
    cdq
    idiv ebp
    mov eax, edx
    add eax, dword ptr [esi+8]
    jmp .Laddress
.Lping_pong:
    mov byte ptr [_gus_voice_control], 0
    cmp eax, dword ptr [esi+4]
    jb .Laddress
    cmp eax, dword ptr [esi+8]
    jbe .Laddress
    sub eax, dword ptr [esi+8]
    mov ebp, dword ptr [esi+4]
    sub ebp, dword ptr [esi+8]
    shl ebp, 1
    cdq
    idiv ebp
    shr ebp, 1
    cmp eax, ebp
    ja .Lreverse
    mov eax, edx
    add eax, dword ptr [esi+8]
    jmp .Laddress
.Lreverse:
    mov byte ptr [_gus_voice_control], 0x40
    mov eax, edx
    neg eax
    add eax, ebp
    add eax, dword ptr [esi+8]
.Laddress:
    push eax
    mov dx, word ptr [_gus_register_port]
    mov al, 0x0a
    out dx, al
    inc dl
    pop eax
    push eax
    shr eax, 7
    out dx, ax
    dec dl
    mov al, 0x0b
    out dx, al
    inc dl
    pop eax
    shl eax, 9
    out dx, ax
    mov dx, word ptr [_gus_register_port]
    mov al, 4
    out dx, al
    inc dl
    mov eax, dword ptr [esi+4]
    push eax
    shr eax, 7
    out dx, ax
    dec dl
    mov al, 5
    out dx, al
    inc dl
    pop eax
    shl eax, 9
    out dx, ax
    mov bl, byte ptr [esi+16]
    and bl, 3
    jz .Lset_control
    cmp bl, 2
    jne .Lloop_start
    or bl, 1
    or bl, byte ptr [_gus_voice_control]
.Lloop_start:
    shl bl, 3
    mov dx, word ptr [_gus_register_port]
    mov al, 2
    out dx, al
    inc dl
    mov eax, dword ptr [esi+8]
    push eax
    shr eax, 7
    out dx, ax
    dec dl
    mov al, 3
    out dx, al
    inc dl
    pop eax
    shl eax, 9
    out dx, ax
.Lset_control:
    mov byte ptr [_gus_voice_control_dirty], 1
    mov byte ptr [_gus_voice_control], bl
.Lparameters:
    mov word ptr [_mixer_sample_ids+edi*2], 0
    mov dword ptr [_mixer_channel_mode+edi*4], 0
    mov ebx, dword ptr [_mixer_channel_pitch+edi*4]
    cmp ebx, dword ptr [_gus_channel_pitch+edi*4]
    je .Lpan
    mov dword ptr [_gus_channel_pitch+edi*4], ebx
    mov dx, word ptr [_gus_register_port]
    mov al, 1
    out dx, al
    inc dl
    push edx
    mov eax, dword ptr [_gus_frequency_scale]
    imul ebx
    mov eax, edx
    mov cl, byte ptr [_gus_device_state+11]
    sar eax, cl
    pop edx
    out dx, ax
.Lpan:
    mov ebx, dword ptr [_mixer_channel_pan+edi*4]
    cmp ebx, dword ptr [_gus_channel_pan+edi*4]
    je .Lcontrol
    mov edx, 0x3000
    mov eax, dword ptr [_gus_channel_pan+edi*4]
    sub eax, dword ptr [_mixer_channel_pan+edi*4]
    jns .Lpan_delta
    neg eax
    neg edx
.Lpan_delta:
    cmp eax, 0x3000
    jbe .Lset_pan
    mov ebx, dword ptr [_gus_channel_pan+edi*4]
    sub ebx, edx
.Lset_pan:
    mov dword ptr [_gus_channel_pan+edi*4], ebx
    mov dx, word ptr [_gus_register_port]
    mov al, 0x0c
    out dx, al
    add dl, 2
    shr ebx, 12
    cmp bl, 16
    jne .Lpan_output
    dec bl
.Lpan_output:
    mov al, bl
    out dx, al
.Lcontrol:
    cmp byte ptr [_gus_voice_control_dirty], 0
    je .Lvolume
    mov dx, word ptr [_gus_register_port]
    mov al, 0
    out dx, al
    add dl, 2
    mov al, byte ptr [_gus_voice_control]
    test byte ptr [esi+16], 4
    jz .Lwrite_control
    or al, 4
.Lwrite_control:
    out dx, al
    call gus_wait_7_reads_
    out dx, al
.Lvolume:
    mov eax, dword ptr [_mixer_channel_volume+edi*4]
    imul dword ptr [_mixer_channel_gain+edi*4]
    shrd eax, edx, 16
    cmp eax, dword ptr [_gus_channel_volume+edi*4]
    je .Lnext_voice
    mov dword ptr [_gus_channel_volume+edi*4], eax
    mov ebx, eax
    mov esi, dword ptr [_mixer_channel_sample+edi*4]
    and eax, 0x1ff
    mov ecx, ebx
    shr ecx, 9
    mov bx, word ptr [_gus_volume_table+ecx*2]
    # Retain the original same-entry subtraction before interpolation.
    sub bx, word ptr [_gus_volume_table+ecx*2]
    movzx ebx, bx
    imul eax, ebx
    shr eax, 9
    add ax, word ptr [_gus_volume_table+ecx*2]
    call gus_ramp_volume_
.Lnext_voice:
    inc edi
    cmp edi, dword ptr [_mixer_channel_count]
    jbe .Lvoice
    popad
    ret
    .size service_gus_channels_, .-service_gus_channels_

.section .note.GNU-stack,"",@progbits
