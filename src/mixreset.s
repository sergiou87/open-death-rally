.intel_syntax noprefix
.text

.ifndef OPERATION
    .set OPERATION, 0
.endif

.if OPERATION == 0
.globl reset_mixer_channels_
.type reset_mixer_channels_, @function
reset_mixer_channels_:
    pushad
    xor edi, edi
    xor eax, eax
    mov ecx, 32
.Lchannel:
    mov word ptr [_mixer_sample_ids + edi * 2], 0xffff
    mov dword ptr [_mixer_channel_mode + edi * 4], eax
    mov dword ptr [_mixer_channel_pitch + edi * 4], eax
    mov dword ptr [_mixer_channel_volume + edi * 4], eax
    mov byte ptr [_mixer_channel_flags + edi], 1
    mov dword ptr [_mixer_channel_sample + edi * 4], eax
    inc edi
    loop .Lchannel
    popad
    ret
.size reset_mixer_channels_, .-reset_mixer_channels_
.elseif OPERATION == 1
.globl reset_software_mixer_
.type reset_software_mixer_, @function
reset_software_mixer_:
    pushad
    xor eax, eax
    xor edi, edi
.Lsoftware_channel:
    mov dword ptr [_soft_history_a + edi * 4], eax
    mov dword ptr [_soft_history_b + edi * 4], eax
    mov byte ptr [_soft_history_flags + edi], al
    inc edi
    cmp edi, 32
    jb .Lsoftware_channel
    mov dword ptr [_soft_tick_accumulator], eax
    popad
    ret
.size reset_software_mixer_, .-reset_software_mixer_
.elseif OPERATION == 2
.globl build_software_mixer_tables_
.type build_software_mixer_tables_, @function
build_software_mixer_tables_:
    pushad
    mov edi, dword ptr [_soft_volume_table]
    xor ebx, ebx
    mov ebp, 0x20000
.Llevel:
    mov eax, ebp
    imul dword ptr [_soft_gain]
    shrd eax, edx, 16
    mov ecx, eax
    mov ebx, 0xffff0000
.Lsample:
    mov eax, ecx
    imul ebx
    shrd eax, edx, 16
    stosd
    add ebx, 0x200
    cmp ebx, 0x10000
    jl .Lsample
    add ebp, 0x20000
    cmp ebp, 0x1000000
    jbe .Llevel
    mov esi, offset _soft_volume_patch_slots
    mov eax, dword ptr [_soft_volume_table]
.Lvolume_patch:
    mov ebx, dword ptr [esi]
    test ebx, ebx
    jz .Lround_patches
    lea esi, [esi + 4]
    mov dword ptr [ebx], eax
    jmp .Lvolume_patch
.Lround_patches:
    mov esi, offset _soft_round_patch_slots
    mov eax, dword ptr [_soft_round_table]
    add eax, 0x1fe0
.Lround_patch:
    mov ebx, dword ptr [esi]
    test ebx, ebx
    jz .Ltables_done
    lea esi, [esi + 4]
    mov dword ptr [ebx], eax
    jmp .Lround_patch
.Ltables_done:
    popad
    ret
.size build_software_mixer_tables_, .-build_software_mixer_tables_
.endif
.section .note.GNU-stack,"",@progbits
