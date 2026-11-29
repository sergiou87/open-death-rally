.intel_syntax noprefix
.text

_pcspkr_state:
    .long 14, 0, 7
_local_dma_buffer:
    .long 0
    .long 0
_local_pcm_end:
    .long 0
_local_pcm_cursor:
    .long 0
_local_pcm_mix_start:
    .long 0
_local_pcm_frames:
    .long 0
    .zero 3

.globl pcspkr_irq_entry_
.type pcspkr_irq_entry_, @function
pcspkr_irq_entry_:
    push ds
    push es
    data16
    mov ds, word ptr cs:[_driver_data_selector]
    data16
    mov es, word ptr cs:[_driver_data_selector]
    push eax
    push edi
    mov edi, dword ptr [_sound_pcm_cursor]
    mov al, 0x20
    cmp edi, dword ptr [_sound_pcm_end]
    out 0x20, al
    je .Lspkr_wrap
.Lspkr_sample:
    mov al, byte ptr [edi]
    inc dword ptr [_sound_pcm_cursor]
    out 0x42, al
    dec word ptr [_protected_tick_count]
    pop edi
    pop eax
    je .Lspkr_mix
    pop es
    pop ds
    iretd
.Lspkr_wrap:
    mov edi, dword ptr [_sound_dma_buffer]
    mov dword ptr [_sound_pcm_cursor], edi
    jmp .Lspkr_sample
.Lspkr_mix:
    pushad
    call poll_protected_timer_
    mov ebx, dword ptr [_sound_dma_buffer]
    mov edx, dword ptr [_sound_pcm_frames]
    add ebx, edx
    mov ecx, ebx
    mov eax, dword ptr [_sound_pcm_cursor]
    add ecx, edx
    cmp dword ptr [_sound_pcm_mix_start], ecx
    jne .Lspkr_chk_mid
    cmp eax, ebx
    jb .Lspkr_render
    jmp .Lspkr_done
.Lspkr_chk_mid:
    cmp dword ptr [_sound_pcm_mix_start], ebx
    jne .Lspkr_chk_head
    cmp eax, ecx
    jae .Lspkr_render
    jmp .Lspkr_done
.Lspkr_chk_head:
    cmp eax, ebx
    jb .Lspkr_done
    cmp eax, ecx
    ja .Lspkr_done
.Lspkr_render:
    mov eax, dword ptr [_sound_pcm_frames]
    mov edi, dword ptr [_sound_pcm_mix_start]
    call render_software_mixer_
    mov eax, dword ptr [_sound_pcm_frames]
    add dword ptr [_sound_pcm_mix_start], eax
    mov ebx, dword ptr [_sound_pcm_end]
    cmp dword ptr [_sound_pcm_mix_start], ebx
    jne .Lspkr_done
    mov eax, dword ptr [_sound_dma_buffer]
    mov dword ptr [_sound_pcm_mix_start], eax
.Lspkr_done:
    popad
    pop es
    pop ds
    iretd
.size pcspkr_irq_entry_, .-pcspkr_irq_entry_

.globl enable_pc_speaker_
.type enable_pc_speaker_, @function
enable_pc_speaker_:
    pushad
    mov al, 0x90
    out 0x43, al
    in al, 0x61
    or al, 3
    out 0x61, al
    popad
    ret
.size enable_pc_speaker_, .-enable_pc_speaker_

.globl disable_pc_speaker_
.type disable_pc_speaker_, @function
disable_pc_speaker_:
    pushad
    in al, 0x61
    and al, 0xfc
    out 0x61, al
    mov al, 0xb6
    out 0x43, al
    mov al, 0xb0
    out 0x43, al
    mov al, 0x34
    out 0x43, al
    popad
    ret
.size disable_pc_speaker_, .-disable_pc_speaker_

.globl opl_irq_entry_
.type opl_irq_entry_, @function
opl_irq_entry_:
    push ds
    push es
    data16
    mov ds, word ptr cs:[_driver_data_selector]
    data16
    mov es, word ptr cs:[_driver_data_selector]
    push eax
    push edx
    push edi
    mov edi, dword ptr [_sound_pcm_cursor]
    mov al, 0x20
    cmp edi, dword ptr [_sound_pcm_end]
    out 0x20, al
    je .Lopl_wrap
.Lopl_sample:
    mov al, byte ptr [edi]
    inc dword ptr [_sound_pcm_cursor]
    mov dx, 0x389
    out dx, al
    dec word ptr [_protected_tick_count]
    pop edi
    pop edx
    pop eax
    je .Lopl_mix
    pop es
    pop ds
    iretd
.Lopl_wrap:
    mov edi, dword ptr [_sound_dma_buffer]
    mov dword ptr [_sound_pcm_cursor], edi
    jmp .Lopl_sample
.Lopl_mix:
    pushad
    call poll_protected_timer_
    mov ebx, dword ptr [_sound_dma_buffer]
    mov edx, dword ptr [_sound_pcm_frames]
    add ebx, edx
    mov ecx, ebx
    mov eax, dword ptr [_sound_pcm_cursor]
    add ecx, edx
    cmp dword ptr [_sound_pcm_mix_start], ecx
    jne .Lopl_chk_mid
    cmp eax, ebx
    jb .Lopl_render
    jmp .Lopl_done
.Lopl_chk_mid:
    cmp dword ptr [_sound_pcm_mix_start], ebx
    jne .Lopl_chk_head
    cmp eax, ecx
    jae .Lopl_render
    jmp .Lopl_done
.Lopl_chk_head:
    cmp eax, ebx
    jb .Lopl_done
    cmp eax, ecx
    ja .Lopl_done
.Lopl_render:
    mov eax, dword ptr [_sound_pcm_frames]
    mov edi, dword ptr [_sound_pcm_mix_start]
    call render_software_mixer_
    mov eax, dword ptr [_sound_pcm_frames]
    add dword ptr [_sound_pcm_mix_start], eax
    mov ebx, dword ptr [_sound_pcm_end]
    cmp dword ptr [_sound_pcm_mix_start], ebx
    jne .Lopl_done
    mov eax, dword ptr [_sound_dma_buffer]
    mov dword ptr [_sound_pcm_mix_start], eax
.Lopl_done:
    popad
    pop es
    pop ds
    iretd
.size opl_irq_entry_, .-opl_irq_entry_

.section .note.GNU-stack,"",@progbits
