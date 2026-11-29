# Original ESP mixer reset and its unused register-preserving bootstrap.
.intel_syntax noprefix
.text
.set OPERATION, 0
.include "mixreset.s"
.text

.globl initialize_mixer_defaults_
.type initialize_mixer_defaults_, @function
initialize_mixer_defaults_:
    pushad
    xor eax, eax
    mov byte ptr [_sound_device], al
    mov word ptr [_sound_port], ax
    mov byte ptr [_sound_irq], al
    mov byte ptr [_sound_dma], al
    mov byte ptr [_sound_quality_level], 100
    mov word ptr [_sound_rate], 22050
    mov byte ptr [_sound_initialized_flag], al
    mov dword ptr [_soft_gain], eax
    call reset_mixer_channels_
    xor edi, edi
    mov ecx, 32
.Ldefault_channel:
    mov dword ptr [_mixer_channel_pan + edi * 4], 0x8000
    mov dword ptr [_mixer_channel_gain + edi * 4], 0x10000
    inc edi
    loop .Ldefault_channel
    mov dword ptr [_mixer_callback_a], offset sound_noop_callback_
    mov dword ptr [_mixer_callback_b], offset sound_noop_callback_
    mov dword ptr [_mixer_samples], eax
    mov dword ptr [_mixer_channel_count], eax
    mov word ptr [_mixer_tick_period], ax
    popad
    ret
.size initialize_mixer_defaults_, .-initialize_mixer_defaults_
