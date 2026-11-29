# Original self-modifying ESP software mixer; not compiler-generated game C.
.intel_syntax noprefix
.equ MIX_TABLE_UNINITIALIZED, 0xc0dec0de
.equ MIX_CHANNEL_BYTES, 0xf00

# Native unrolled kernels patch these displacements once when tables are built.
.macro sample_value interpolated, round=0
    .if \interpolated
        xor ebx, ebx
        xor eax, eax
        {load} {disp8} mov bl, byte ptr [esi + 1]
        {load} mov al, byte ptr [esi]
        sub ebx, eax
        shld ebx, ecx, 5
        {load} mov ah, byte ptr [_soft_volume_index_a + 1]
\round:
        {load} {disp32} add al, byte ptr [ebx + MIX_TABLE_UNINITIALIZED]
    .else
        {load} mov al, byte ptr [esi]
    .endif
.endm

.macro accumulate offset
    .if \offset
        {disp8} add dword ptr [edi + \offset], ebx
    .else
        add dword ptr [edi], ebx
    .endif
.endm

.macro mono_step offset, volume, center=0, interpolated=0, round=0
    sample_value \interpolated, \round
    add ecx, edx
\volume:
    {load} mov ebx, dword ptr [eax * 4 + MIX_TABLE_UNINITIALIZED]
    adc esi, ebp
    accumulate \offset
    .if \center
        {disp32} add dword ptr [edi + MIX_CHANNEL_BYTES + \offset], ebx
    .endif
.endm

.macro stereo_step offset, left, right, interpolated=0, round=0
    sample_value \interpolated, \round
    {load} add ecx, dword ptr [_soft_step_fraction]
    mov dl, al
\left:
    {load} mov ebx, dword ptr [eax * 4 + MIX_TABLE_UNINITIALIZED]
    adc esi, ebp
    accumulate \offset
\right:
    {load} mov ebx, dword ptr [edx * 4 + MIX_TABLE_UNINITIALIZED]
    {disp32} add dword ptr [edi + MIX_CHANNEL_BYTES + \offset], ebx
.endm

.macro clip_sample reg, low, high
    cmp \reg, 0xffff8000
    {disp32} jl \low
    cmp \reg, 0x7fff
    {disp32} jg \high
.endm

.section .data,"aw",@progbits
.globl _soft_rate_step
.type _soft_rate_step, @object
_soft_rate_step:
    .long 0
.size _soft_rate_step, .-_soft_rate_step
.globl _soft_work_a
.type _soft_work_a, @object
_soft_work_a:
    .long 0
.size _soft_work_a, .-_soft_work_a
.globl _soft_work_b
.type _soft_work_b, @object
_soft_work_b:
    .long 0
.size _soft_work_b, .-_soft_work_b
.globl _soft_frame_bytes
.type _soft_frame_bytes, @object
_soft_frame_bytes:
    .long 0
.size _soft_frame_bytes, .-_soft_frame_bytes
.globl _soft_volume_table
.type _soft_volume_table, @object
_soft_volume_table:
    .long 0
.size _soft_volume_table, .-_soft_volume_table
.globl _soft_clip_table
.type _soft_clip_table, @object
_soft_clip_table:
    .long 0
.size _soft_clip_table, .-_soft_clip_table
.globl _soft_round_table
.type _soft_round_table, @object
_soft_round_table:
    .long 0
.size _soft_round_table, .-_soft_round_table
.globl _soft_interpolation_enabled
.type _soft_interpolation_enabled, @object
_soft_interpolation_enabled:
    .byte 0
.size _soft_interpolation_enabled, .-_soft_interpolation_enabled
    .balign 4, 0
.globl _soft_reserved_a
.type _soft_reserved_a, @object
_soft_reserved_a:
    .long 0
.size _soft_reserved_a, .-_soft_reserved_a
.globl _soft_reserved_b
.type _soft_reserved_b, @object
_soft_reserved_b:
    .byte 0
.size _soft_reserved_b, .-_soft_reserved_b
# Retain the original instruction alignment between unused state fields.
    {disp8} lea eax, [eax + 0]
.globl _soft_mixer_16bit
.type _soft_mixer_16bit, @object
_soft_mixer_16bit:
    .byte 0
.size _soft_mixer_16bit, .-_soft_mixer_16bit
    .balign 4, 0
.globl _soft_flag_a
.type _soft_flag_a, @object
_soft_flag_a:
    .byte 0
.size _soft_flag_a, .-_soft_flag_a
.globl _soft_flag_b
.type _soft_flag_b, @object
_soft_flag_b:
    .byte 0
.size _soft_flag_b, .-_soft_flag_b
.globl _soft_flag_c
.type _soft_flag_c, @object
_soft_flag_c:
    .byte 0
.size _soft_flag_c, .-_soft_flag_c
    .balign 16, 0x90
.globl _soft_output_a
.type _soft_output_a, @object
_soft_output_a:
    .long 0
.size _soft_output_a, .-_soft_output_a
.globl _soft_output_b
.type _soft_output_b, @object
_soft_output_b:
    .long 0
.size _soft_output_b, .-_soft_output_b
.globl _soft_requested_frames
.type _soft_requested_frames, @object
_soft_requested_frames:
    .long 0
.size _soft_requested_frames, .-_soft_requested_frames
.globl _soft_remaining_frames
.type _soft_remaining_frames, @object
_soft_remaining_frames:
    .long 0
.size _soft_remaining_frames, .-_soft_remaining_frames
.globl _soft_tick_accumulator
.type _soft_tick_accumulator, @object
_soft_tick_accumulator:
    .long 0
.size _soft_tick_accumulator, .-_soft_tick_accumulator
.globl _soft_tick_frames
.type _soft_tick_frames, @object
_soft_tick_frames:
    .long 0
.size _soft_tick_frames, .-_soft_tick_frames
.globl _soft_output_offset
.type _soft_output_offset, @object
_soft_output_offset:
    .long 0
.size _soft_output_offset, .-_soft_output_offset
.globl _soft_volume_index_a
.type _soft_volume_index_a, @object
_soft_volume_index_a:
    .long 0
.size _soft_volume_index_a, .-_soft_volume_index_a
.globl _soft_volume_index_b
.type _soft_volume_index_b, @object
_soft_volume_index_b:
    .long 0
.size _soft_volume_index_b, .-_soft_volume_index_b
.globl _soft_step_whole
.type _soft_step_whole, @object
_soft_step_whole:
    .long 0
.size _soft_step_whole, .-_soft_step_whole
.globl _soft_step_fraction
.type _soft_step_fraction, @object
_soft_step_fraction:
    .long 0
.size _soft_step_fraction, .-_soft_step_fraction
.globl _soft_step_fixed
.type _soft_step_fixed, @object
_soft_step_fixed:
    .long 0
.size _soft_step_fixed, .-_soft_step_fixed
.globl _soft_run_frames
.type _soft_run_frames, @object
_soft_run_frames:
    .long 0
.size _soft_run_frames, .-_soft_run_frames
.globl _soft_history_a
.type _soft_history_a, @object
_soft_history_a:
    .zero 128
.size _soft_history_a, .-_soft_history_a
.globl _soft_history_b
.type _soft_history_b, @object
_soft_history_b:
    .zero 128
.size _soft_history_b, .-_soft_history_b
.globl _soft_history_flags
.type _soft_history_flags, @object
_soft_history_flags:
    .zero 32
.size _soft_history_flags, .-_soft_history_flags
.globl _soft_pan_curve
.type _soft_pan_curve, @object
_soft_pan_curve:
    .byte 0xff, 0xf3, 0xe6, 0xd8, 0xc9, 0xb9, 0xa8, 0x96, 0x96, 0x84, 0x71, 0x5d, 0x48, 0x32, 0x1b, 0x00
.size _soft_pan_curve, .-_soft_pan_curve
.globl _soft_volume_patch_slots
.type _soft_volume_patch_slots, @object
_soft_volume_patch_slots:
    .long .Lmono_volume_0 + 3
    .long .Lmono_volume_1 + 3
    .long .Lmono_volume_2 + 3
    .long .Lmono_volume_3 + 3
    .long .Lmono_volume_4 + 3
    .long .Lmono_volume_5 + 3
    .long .Lmono_volume_6 + 3
    .long .Lmono_volume_7 + 3
    .long .Lmono_volume_8 + 3
    .long .Lmono_volume_9 + 3
    .long .Lmono_volume_10 + 3
    .long .Lmono_volume_11 + 3
    .long .Lmono_volume_12 + 3
    .long .Lmono_volume_13 + 3
    .long .Lmono_volume_14 + 3
    .long .Lmono_volume_15 + 3
    .long .Lmono_volume_16 + 3
    .long .Lmono_interpolated_volume_0 + 3
    .long .Lmono_interpolated_volume_1 + 3
    .long .Lmono_interpolated_volume_2 + 3
    .long .Lmono_interpolated_volume_3 + 3
    .long .Lmono_interpolated_volume_4 + 3
    .long .Lmono_interpolated_volume_5 + 3
    .long .Lmono_interpolated_volume_6 + 3
    .long .Lmono_interpolated_volume_7 + 3
    .long .Lmono_interpolated_volume_8 + 3
    .long .Lmono_interpolated_volume_9 + 3
    .long .Lmono_interpolated_volume_10 + 3
    .long .Lmono_interpolated_volume_11 + 3
    .long .Lmono_interpolated_volume_12 + 3
    .long .Lmono_interpolated_volume_13 + 3
    .long .Lmono_interpolated_volume_14 + 3
    .long .Lmono_interpolated_volume_15 + 3
    .long .Lmono_interpolated_volume_16 + 3
    .long .Lcenter_volume_0 + 3
    .long .Lcenter_volume_1 + 3
    .long .Lcenter_volume_2 + 3
    .long .Lcenter_volume_3 + 3
    .long .Lcenter_volume_4 + 3
    .long .Lcenter_volume_5 + 3
    .long .Lcenter_volume_6 + 3
    .long .Lcenter_volume_7 + 3
    .long .Lcenter_volume_8 + 3
    .long .Lcenter_volume_9 + 3
    .long .Lcenter_volume_10 + 3
    .long .Lcenter_volume_11 + 3
    .long .Lcenter_volume_12 + 3
    .long .Lcenter_volume_13 + 3
    .long .Lcenter_volume_14 + 3
    .long .Lcenter_volume_15 + 3
    .long .Lcenter_volume_16 + 3
    .long .Lcenter_interpolated_volume_0 + 3
    .long .Lcenter_interpolated_volume_1 + 3
    .long .Lcenter_interpolated_volume_2 + 3
    .long .Lcenter_interpolated_volume_3 + 3
    .long .Lcenter_interpolated_volume_4 + 3
    .long .Lcenter_interpolated_volume_5 + 3
    .long .Lcenter_interpolated_volume_6 + 3
    .long .Lcenter_interpolated_volume_7 + 3
    .long .Lcenter_interpolated_volume_8 + 3
    .long .Lcenter_interpolated_volume_9 + 3
    .long .Lcenter_interpolated_volume_10 + 3
    .long .Lcenter_interpolated_volume_11 + 3
    .long .Lcenter_interpolated_volume_12 + 3
    .long .Lcenter_interpolated_volume_13 + 3
    .long .Lcenter_interpolated_volume_14 + 3
    .long .Lcenter_interpolated_volume_15 + 3
    .long .Lcenter_interpolated_volume_16 + 3
    .long .Lstereo_volume_0 + 3
    .long .Lstereo_volume_1 + 3
    .long .Lstereo_volume_2 + 3
    .long .Lstereo_volume_3 + 3
    .long .Lstereo_volume_4 + 3
    .long .Lstereo_volume_5 + 3
    .long .Lstereo_volume_6 + 3
    .long .Lstereo_volume_7 + 3
    .long .Lstereo_volume_8 + 3
    .long .Lstereo_volume_9 + 3
    .long .Lstereo_volume_10 + 3
    .long .Lstereo_volume_11 + 3
    .long .Lstereo_volume_12 + 3
    .long .Lstereo_volume_13 + 3
    .long .Lstereo_volume_14 + 3
    .long .Lstereo_volume_15 + 3
    .long .Lstereo_right_volume_0 + 3
    .long .Lstereo_right_volume_1 + 3
    .long .Lstereo_right_volume_2 + 3
    .long .Lstereo_right_volume_3 + 3
    .long .Lstereo_right_volume_4 + 3
    .long .Lstereo_right_volume_5 + 3
    .long .Lstereo_right_volume_6 + 3
    .long .Lstereo_right_volume_7 + 3
    .long .Lstereo_right_volume_8 + 3
    .long .Lstereo_right_volume_9 + 3
    .long .Lstereo_right_volume_10 + 3
    .long .Lstereo_right_volume_11 + 3
    .long .Lstereo_right_volume_12 + 3
    .long .Lstereo_right_volume_13 + 3
    .long .Lstereo_right_volume_14 + 3
    .long .Lstereo_right_volume_15 + 3
    .long .Lstereo_volume_16 + 3
    .long .Lstereo_right_volume_16 + 3
    .long .Lstereo_interpolated_volume_0 + 3
    .long .Lstereo_interpolated_volume_1 + 3
    .long .Lstereo_interpolated_volume_2 + 3
    .long .Lstereo_interpolated_volume_3 + 3
    .long .Lstereo_interpolated_volume_4 + 3
    .long .Lstereo_interpolated_volume_5 + 3
    .long .Lstereo_interpolated_volume_6 + 3
    .long .Lstereo_interpolated_volume_7 + 3
    .long .Lstereo_interpolated_volume_8 + 3
    .long .Lstereo_interpolated_volume_9 + 3
    .long .Lstereo_interpolated_volume_10 + 3
    .long .Lstereo_interpolated_volume_11 + 3
    .long .Lstereo_interpolated_volume_12 + 3
    .long .Lstereo_interpolated_volume_13 + 3
    .long .Lstereo_interpolated_volume_14 + 3
    .long .Lstereo_interpolated_volume_15 + 3
    .long .Lstereo_interpolated_right_volume_0 + 3
    .long .Lstereo_interpolated_right_volume_1 + 3
    .long .Lstereo_interpolated_right_volume_2 + 3
    .long .Lstereo_interpolated_right_volume_3 + 3
    .long .Lstereo_interpolated_right_volume_4 + 3
    .long .Lstereo_interpolated_right_volume_5 + 3
    .long .Lstereo_interpolated_right_volume_6 + 3
    .long .Lstereo_interpolated_right_volume_7 + 3
    .long .Lstereo_interpolated_right_volume_8 + 3
    .long .Lstereo_interpolated_right_volume_9 + 3
    .long .Lstereo_interpolated_right_volume_10 + 3
    .long .Lstereo_interpolated_right_volume_11 + 3
    .long .Lstereo_interpolated_right_volume_12 + 3
    .long .Lstereo_interpolated_right_volume_13 + 3
    .long .Lstereo_interpolated_right_volume_14 + 3
    .long .Lstereo_interpolated_right_volume_15 + 3
    .long .Lstereo_interpolated_volume_16 + 3
    .long .Lstereo_interpolated_right_volume_16 + 3
    .long 0
.size _soft_volume_patch_slots, .-_soft_volume_patch_slots
.globl _soft_round_patch_slots
.type _soft_round_patch_slots, @object
_soft_round_patch_slots:
    .long .Lmono_interpolated_round_0 + 2
    .long .Lmono_interpolated_round_1 + 2
    .long .Lmono_interpolated_round_2 + 2
    .long .Lmono_interpolated_round_3 + 2
    .long .Lmono_interpolated_round_4 + 2
    .long .Lmono_interpolated_round_5 + 2
    .long .Lmono_interpolated_round_6 + 2
    .long .Lmono_interpolated_round_7 + 2
    .long .Lmono_interpolated_round_8 + 2
    .long .Lmono_interpolated_round_9 + 2
    .long .Lmono_interpolated_round_10 + 2
    .long .Lmono_interpolated_round_11 + 2
    .long .Lmono_interpolated_round_12 + 2
    .long .Lmono_interpolated_round_13 + 2
    .long .Lmono_interpolated_round_14 + 2
    .long .Lmono_interpolated_round_15 + 2
    .long .Lmono_interpolated_round_16 + 2
    .long .Lcenter_interpolated_round_0 + 2
    .long .Lcenter_interpolated_round_1 + 2
    .long .Lcenter_interpolated_round_2 + 2
    .long .Lcenter_interpolated_round_3 + 2
    .long .Lcenter_interpolated_round_4 + 2
    .long .Lcenter_interpolated_round_5 + 2
    .long .Lcenter_interpolated_round_6 + 2
    .long .Lcenter_interpolated_round_7 + 2
    .long .Lcenter_interpolated_round_8 + 2
    .long .Lcenter_interpolated_round_9 + 2
    .long .Lcenter_interpolated_round_10 + 2
    .long .Lcenter_interpolated_round_11 + 2
    .long .Lcenter_interpolated_round_12 + 2
    .long .Lcenter_interpolated_round_13 + 2
    .long .Lcenter_interpolated_round_14 + 2
    .long .Lcenter_interpolated_round_15 + 2
    .long .Lcenter_interpolated_round_16 + 2
    .long .Lstereo_interpolated_round_0 + 2
    .long .Lstereo_interpolated_round_1 + 2
    .long .Lstereo_interpolated_round_2 + 2
    .long .Lstereo_interpolated_round_3 + 2
    .long .Lstereo_interpolated_round_4 + 2
    .long .Lstereo_interpolated_round_5 + 2
    .long .Lstereo_interpolated_round_6 + 2
    .long .Lstereo_interpolated_round_7 + 2
    .long .Lstereo_interpolated_round_8 + 2
    .long .Lstereo_interpolated_round_9 + 2
    .long .Lstereo_interpolated_round_10 + 2
    .long .Lstereo_interpolated_round_11 + 2
    .long .Lstereo_interpolated_round_12 + 2
    .long .Lstereo_interpolated_round_13 + 2
    .long .Lstereo_interpolated_round_14 + 2
    .long .Lstereo_interpolated_round_15 + 2
    .long .Lstereo_interpolated_round_16 + 2
    .long 0
.size _soft_round_patch_slots, .-_soft_round_patch_slots
.text
.set OPERATION, 1
.include "mixreset.s"
.text
.globl render_software_mixer_
.type render_software_mixer_, @function
render_software_mixer_:
.Lrender_entry:
    pusha
    mov Dword ptr [_soft_output_a],edi
    mov Dword ptr [_soft_output_b],edx
    mov [_soft_requested_frames],eax
    mov [_soft_remaining_frames],eax
    mov Dword ptr [_soft_output_offset],0x0
.Lrender_tick:
    cmp word ptr [_soft_tick_accumulator + 2],0x0
    jne .Lchoose_tick_frames
    pusha
    call Dword ptr [_mixer_callback_a]
    call Dword ptr [_mixer_callback_b]
    popa
    movzx edx,word ptr [_mixer_tick_period]
    movzx eax,word ptr [_sound_rate]
    imul edx
    shld edx,eax,0x10
    shl eax,0x10
    mov ebx,0x30d4
    div ebx
    add Dword ptr [_soft_tick_accumulator],eax
.Lchoose_tick_frames:
    movzx eax,word ptr [_soft_tick_accumulator + 2]
    {load} cmp eax,Dword ptr [_soft_remaining_frames]
    jbe .Lchoose_tick_frames_1
    mov eax,[_soft_remaining_frames]
.Lchoose_tick_frames_1:
    sub word ptr [_soft_tick_accumulator + 2],ax
    mov [_soft_tick_frames],eax
    xor esi,esi
.Lchannel:
    movzx ebx,word ptr [esi*2+_mixer_sample_ids]
    or ebx,ebx
    {disp32} je .Lmix_channel
    .byte 0x66, 0x81, 0xfb  /* cmp bx, 0xffff (imm16 encoding) */
    .word 0xffff
    jne .Lstop_channel_1
.Lstop_channel:
    xor eax,eax
    mov Dword ptr [esi*4+_soft_history_a],eax
    mov Dword ptr [esi*4+_soft_history_b],eax
    {disp32} mov byte ptr [esi+_soft_history_flags],al
    mov Dword ptr [esi*4+_mixer_channel_sample],eax
    {disp32} mov byte ptr [esi+_mixer_channel_flags],0x1
    {disp32} jmp .Lstop_channel_6
.Lstop_channel_1:
    dec ebx
    shl ebx,0x2
    {load} add ebx,Dword ptr [_mixer_samples]
    {load} mov ebx,Dword ptr [ebx]
    mov Dword ptr [esi*4+_mixer_channel_sample],ebx
    {disp32} mov byte ptr [esi+_soft_history_flags],0x0
    {load} mov eax,Dword ptr [ebx]
    {load} add eax,Dword ptr [esi*4+_mixer_channel_mode]
    {load} {disp8} mov dl,byte ptr [ebx+0x10]
    and dl,0x3
    jne .Lstop_channel_2
    {load} {disp8} cmp eax,Dword ptr [ebx+0x4]
    jae .Lstop_channel
    jmp .Lstop_channel_5
.Lstop_channel_2:
    cmp dl,0x1
    jne .Lstop_channel_3
    {load} {disp8} cmp eax,Dword ptr [ebx+0x4]
    jb .Lstop_channel_5
    {load} {disp8} cmp eax,Dword ptr [ebx+0x8]
    jbe .Lstop_channel_5
    {load} {disp8} sub eax,Dword ptr [ebx+0x8]
    {load} {disp8} mov ebp,Dword ptr [ebx+0x4]
    {load} {disp8} sub ebp,Dword ptr [ebx+0x8]
    cdq
    idiv ebp
    mov eax,edx
    {load} {disp8} add eax,Dword ptr [ebx+0x8]
    jmp .Lstop_channel_5
.Lstop_channel_3:
    {load} {disp8} cmp eax,Dword ptr [ebx+0x4]
    jb .Lstop_channel_5
    {load} {disp8} cmp eax,Dword ptr [ebx+0x8]
    jbe .Lstop_channel_5
    {load} {disp8} sub eax,Dword ptr [ebx+0x8]
    {load} {disp8} mov ebp,Dword ptr [ebx+0x4]
    {load} {disp8} sub ebp,Dword ptr [ebx+0x8]
    shl ebp,1
    cdq
    idiv ebp
    shr ebp,1
    cmp eax,ebp
    ja .Lstop_channel_4
    mov eax,edx
    {load} {disp8} add eax,Dword ptr [ebx+0x8]
    jmp .Lstop_channel_5
.Lstop_channel_4:
    {disp32} mov byte ptr [esi+_soft_history_flags],0x1
    mov eax,edx
    neg eax
    add eax,ebp
    {load} {disp8} add eax,Dword ptr [ebx+0x8]
.Lstop_channel_5:
    mov Dword ptr [esi*4+_soft_history_a],eax
    mov Dword ptr [esi*4+_soft_history_b],0x0
.Lstop_channel_6:
    mov word ptr [esi*2+_mixer_sample_ids],0x0
    mov Dword ptr [esi*4+_mixer_channel_mode],0x0
.Lmix_channel:
    {load} mov ebx,Dword ptr [esi*4+_mixer_channel_sample]
    or ebx,ebx
    {disp32} je .Ladvance_channel
    {load} mov eax,Dword ptr [esi*4+_mixer_channel_volume]
    imul Dword ptr [esi*4+_mixer_channel_gain]
    shrd eax,edx,0x19
    shl eax,0x8
    or eax,eax
    {disp32} je .Ladvance_channel
    dec ah
    mov [_soft_volume_index_a],eax
    {load} mov eax,Dword ptr [esi*4+_mixer_channel_pitch]
    imul Dword ptr [_soft_rate_step]
    mov Dword ptr [_soft_step_whole],edx
    xor ax,ax
    mov [_soft_step_fraction],eax
    shrd eax,edx,0x10
    mov [_soft_step_fixed],eax
    {load} mov edi,Dword ptr [_soft_output_offset]
    shl edi,0x2
    test byte ptr [_soft_flag_a],0x1
    je .Lmix_channel_1
    {load} mov eax,Dword ptr [esi*4+_mixer_channel_pan]
    shr eax,0xc
    je .Lmix_channel_1
    cmp al,0xf
    jb .Lselect_pan
    {load} add edi,Dword ptr [_soft_work_b]
    jmp .Lselect_mono
.Lmix_channel_1:
    {load} add edi,Dword ptr [_soft_work_a]
.Lselect_mono:
    mov Dword ptr [.Lkernel_dispatch + 1],0x0
    jmp .Lchannel_tick
.Lselect_pan:
    cmp al,0x7
    jb .Lselect_stereo
    cmp al,0x8
    ja .Lselect_stereo
    {load} add edi,Dword ptr [_soft_work_a]
    imul eax,Dword ptr [_soft_volume_index_a],0x96
    shr eax,0x8
    mov [_soft_volume_index_a],eax
    mov Dword ptr [.Lkernel_dispatch + 1],0x463
    jmp .Lchannel_tick
.Lselect_stereo:
    {disp32} movzx edx,byte ptr [eax+_soft_pan_curve]
    imul edx,Dword ptr [_soft_volume_index_a]
    shr edx,0x8
    neg al
    add al,0x10
    {disp32} movzx eax,byte ptr [eax+_soft_pan_curve]
    imul eax,Dword ptr [_soft_volume_index_a]
    shr eax,0x8
    mov Dword ptr [_soft_volume_index_a],edx
    mov [_soft_volume_index_b],eax
    {load} add edi,Dword ptr [_soft_work_a]
    mov Dword ptr [.Lkernel_dispatch + 1],0x992
.Lchannel_tick:
    {load} mov ecx,Dword ptr [_soft_tick_frames]
.Lchannel_run:
    {disp32} cmp byte ptr [esi+_soft_history_flags],0x0
    je .Lchannel_run_1
    {load} mov eax,Dword ptr [esi*4+_soft_history_a]
    {load} {disp8} sub eax,Dword ptr [ebx+0x8]
    jmp .Lchannel_run_2
.Lchannel_run_1:
    {load} {disp8} mov eax,Dword ptr [ebx+0x4]
    {load} sub eax,Dword ptr [esi*4+_soft_history_a]
.Lchannel_run_2:
    jns .Lchannel_run_3
    xor eax,eax
.Lchannel_run_3:
    xor edx,edx
    cmp Dword ptr [_soft_step_fixed],edx
    je .Lchannel_run_5
    shld edx,eax,0x10
    shl eax,0x10
    {load} mov ax,word ptr [esi*4+_soft_history_b]
    {disp32} cmp byte ptr [esi+_soft_history_flags],0x0
    jne .Lchannel_run_4
    neg ax
.Lchannel_run_4:
    div Dword ptr [_soft_step_fixed]
    inc eax
    mov [_soft_run_frames],eax
    cmp Dword ptr [_soft_run_frames],ecx
    jbe .Lchannel_run_6
.Lchannel_run_5:
    mov Dword ptr [_soft_run_frames],ecx
.Lchannel_run_6:
    {load} sub ecx,Dword ptr [_soft_run_frames]
.Lkernel_dispatch:
# The relative operand is rewritten to select mono/center/stereo kernels.
    {disp32} jmp .Lcommit_channel
.Lmix_mono:
    push ecx
    push esi
    push ebx
    mov eax,[_soft_volume_index_a]
    {load} mov ecx,Dword ptr [esi*4+_soft_history_b]
    {load} mov edx,Dword ptr [_soft_step_fraction]
    {load} mov ebp,Dword ptr [_soft_step_whole]
    {disp32} cmp byte ptr [esi+_soft_history_flags],0x0
    je .Lmix_mono_1
    not edx
    not ebp
    add edx,0x1
    adc ebp,0x0
.Lmix_mono_1:
    {load} mov esi,Dword ptr [esi*4+_soft_history_a]
    cmp Dword ptr [_soft_interpolation_enabled],0x0
    {disp32} jne .Lmono_interpolated_blocks
.Lmono_blocks:
    cmp Dword ptr [_soft_run_frames],0x10
    {disp32} jb .Lmono_tail
    mono_step 0, .Lmono_volume_0, 0, 0, 0
    mono_step 4, .Lmono_volume_1, 0, 0, 0
    mono_step 8, .Lmono_volume_2, 0, 0, 0
    mono_step 12, .Lmono_volume_3, 0, 0, 0
    mono_step 16, .Lmono_volume_4, 0, 0, 0
    mono_step 20, .Lmono_volume_5, 0, 0, 0
    mono_step 24, .Lmono_volume_6, 0, 0, 0
    mono_step 28, .Lmono_volume_7, 0, 0, 0
    mono_step 32, .Lmono_volume_8, 0, 0, 0
    mono_step 36, .Lmono_volume_9, 0, 0, 0
    mono_step 40, .Lmono_volume_10, 0, 0, 0
    mono_step 44, .Lmono_volume_11, 0, 0, 0
    mono_step 48, .Lmono_volume_12, 0, 0, 0
    mono_step 52, .Lmono_volume_13, 0, 0, 0
    mono_step 56, .Lmono_volume_14, 0, 0, 0
    mono_step 60, .Lmono_volume_15, 0, 0, 0
    add edi,0x40
    sub Dword ptr [_soft_run_frames],0x10
    je .Lmono_tail_1
    {disp32} jmp .Lmono_blocks
.Lmono_tail:
    mono_step 0, .Lmono_volume_16, 0, 0, 0
    add edi,0x4
    dec Dword ptr [_soft_run_frames]
    jne .Lmono_tail
.Lmono_tail_1:
    {disp32} jmp .Lcommit_channel
.Lmono_interpolated_blocks:
    cmp Dword ptr [_soft_run_frames],0x10
    {disp32} jb .Lmono_interpolated_tail
    mono_step 0, .Lmono_interpolated_volume_0, 0, 1, .Lmono_interpolated_round_0
    mono_step 4, .Lmono_interpolated_volume_1, 0, 1, .Lmono_interpolated_round_1
    mono_step 8, .Lmono_interpolated_volume_2, 0, 1, .Lmono_interpolated_round_2
    mono_step 12, .Lmono_interpolated_volume_3, 0, 1, .Lmono_interpolated_round_3
    mono_step 16, .Lmono_interpolated_volume_4, 0, 1, .Lmono_interpolated_round_4
    mono_step 20, .Lmono_interpolated_volume_5, 0, 1, .Lmono_interpolated_round_5
    mono_step 24, .Lmono_interpolated_volume_6, 0, 1, .Lmono_interpolated_round_6
    mono_step 28, .Lmono_interpolated_volume_7, 0, 1, .Lmono_interpolated_round_7
    mono_step 32, .Lmono_interpolated_volume_8, 0, 1, .Lmono_interpolated_round_8
    mono_step 36, .Lmono_interpolated_volume_9, 0, 1, .Lmono_interpolated_round_9
    mono_step 40, .Lmono_interpolated_volume_10, 0, 1, .Lmono_interpolated_round_10
    mono_step 44, .Lmono_interpolated_volume_11, 0, 1, .Lmono_interpolated_round_11
    mono_step 48, .Lmono_interpolated_volume_12, 0, 1, .Lmono_interpolated_round_12
    mono_step 52, .Lmono_interpolated_volume_13, 0, 1, .Lmono_interpolated_round_13
    mono_step 56, .Lmono_interpolated_volume_14, 0, 1, .Lmono_interpolated_round_14
    mono_step 60, .Lmono_interpolated_volume_15, 0, 1, .Lmono_interpolated_round_15
    add edi,0x40
    sub Dword ptr [_soft_run_frames],0x10
    je .Lmono_interpolated_tail_1
    {disp32} jmp .Lmono_interpolated_blocks
.Lmono_interpolated_tail:
    mono_step 0, .Lmono_interpolated_volume_16, 0, 1, .Lmono_interpolated_round_16
    add edi,0x4
    dec Dword ptr [_soft_run_frames]
    jne .Lmono_interpolated_tail
.Lmono_interpolated_tail_1:
    {disp32} jmp .Lcommit_channel
    push ecx
    push esi
    push ebx
    mov eax,[_soft_volume_index_a]
    {load} mov ecx,Dword ptr [esi*4+_soft_history_b]
    {load} mov edx,Dword ptr [_soft_step_fraction]
    {load} mov ebp,Dword ptr [_soft_step_whole]
    {disp32} cmp byte ptr [esi+_soft_history_flags],0x0
    je .Lmono_interpolated_tail_2
    not edx
    not ebp
    add edx,0x1
    adc ebp,0x0
.Lmono_interpolated_tail_2:
    {load} mov esi,Dword ptr [esi*4+_soft_history_a]
    cmp Dword ptr [_soft_interpolation_enabled],0x0
    {disp32} jne .Lcenter_interpolated_blocks
.Lcenter_blocks:
    cmp Dword ptr [_soft_run_frames],0x10
    {disp32} jb .Lcenter_tail
    mono_step 0, .Lcenter_volume_0, 1, 0, 0
    mono_step 4, .Lcenter_volume_1, 1, 0, 0
    mono_step 8, .Lcenter_volume_2, 1, 0, 0
    mono_step 12, .Lcenter_volume_3, 1, 0, 0
    mono_step 16, .Lcenter_volume_4, 1, 0, 0
    mono_step 20, .Lcenter_volume_5, 1, 0, 0
    mono_step 24, .Lcenter_volume_6, 1, 0, 0
    mono_step 28, .Lcenter_volume_7, 1, 0, 0
    mono_step 32, .Lcenter_volume_8, 1, 0, 0
    mono_step 36, .Lcenter_volume_9, 1, 0, 0
    mono_step 40, .Lcenter_volume_10, 1, 0, 0
    mono_step 44, .Lcenter_volume_11, 1, 0, 0
    mono_step 48, .Lcenter_volume_12, 1, 0, 0
    mono_step 52, .Lcenter_volume_13, 1, 0, 0
    mono_step 56, .Lcenter_volume_14, 1, 0, 0
    mono_step 60, .Lcenter_volume_15, 1, 0, 0
    add edi,0x40
    sub Dword ptr [_soft_run_frames],0x10
    je .Lcenter_tail_1
    {disp32} jmp .Lcenter_blocks
.Lcenter_tail:
    mono_step 0, .Lcenter_volume_16, 1, 0, 0
    add edi,0x4
    dec Dword ptr [_soft_run_frames]
    jne .Lcenter_tail
.Lcenter_tail_1:
    {disp32} jmp .Lcommit_channel
.Lcenter_interpolated_blocks:
    cmp Dword ptr [_soft_run_frames],0x10
    {disp32} jb .Lcenter_interpolated_tail
    mono_step 0, .Lcenter_interpolated_volume_0, 1, 1, .Lcenter_interpolated_round_0
    mono_step 4, .Lcenter_interpolated_volume_1, 1, 1, .Lcenter_interpolated_round_1
    mono_step 8, .Lcenter_interpolated_volume_2, 1, 1, .Lcenter_interpolated_round_2
    mono_step 12, .Lcenter_interpolated_volume_3, 1, 1, .Lcenter_interpolated_round_3
    mono_step 16, .Lcenter_interpolated_volume_4, 1, 1, .Lcenter_interpolated_round_4
    mono_step 20, .Lcenter_interpolated_volume_5, 1, 1, .Lcenter_interpolated_round_5
    mono_step 24, .Lcenter_interpolated_volume_6, 1, 1, .Lcenter_interpolated_round_6
    mono_step 28, .Lcenter_interpolated_volume_7, 1, 1, .Lcenter_interpolated_round_7
    mono_step 32, .Lcenter_interpolated_volume_8, 1, 1, .Lcenter_interpolated_round_8
    mono_step 36, .Lcenter_interpolated_volume_9, 1, 1, .Lcenter_interpolated_round_9
    mono_step 40, .Lcenter_interpolated_volume_10, 1, 1, .Lcenter_interpolated_round_10
    mono_step 44, .Lcenter_interpolated_volume_11, 1, 1, .Lcenter_interpolated_round_11
    mono_step 48, .Lcenter_interpolated_volume_12, 1, 1, .Lcenter_interpolated_round_12
    mono_step 52, .Lcenter_interpolated_volume_13, 1, 1, .Lcenter_interpolated_round_13
    mono_step 56, .Lcenter_interpolated_volume_14, 1, 1, .Lcenter_interpolated_round_14
    mono_step 60, .Lcenter_interpolated_volume_15, 1, 1, .Lcenter_interpolated_round_15
    add edi,0x40
    sub Dword ptr [_soft_run_frames],0x10
    je .Lcenter_interpolated_tail_1
    {disp32} jmp .Lcenter_interpolated_blocks
.Lcenter_interpolated_tail:
    mono_step 0, .Lcenter_interpolated_volume_16, 1, 1, .Lcenter_interpolated_round_16
    add edi,0x4
    dec Dword ptr [_soft_run_frames]
    jne .Lcenter_interpolated_tail
.Lcenter_interpolated_tail_1:
    {disp32} jmp .Lcommit_channel
    push ecx
    push esi
    push ebx
    mov eax,[_soft_volume_index_a]
    {load} mov ecx,Dword ptr [esi*4+_soft_history_b]
    {load} mov edx,Dword ptr [_soft_volume_index_b]
    {load} mov ebp,Dword ptr [_soft_step_whole]
    push Dword ptr [_soft_step_fraction]
    {disp32} cmp byte ptr [esi+_soft_history_flags],0x0
    je .Lcenter_interpolated_tail_2
    not Dword ptr [_soft_step_fraction]
    not ebp
    add Dword ptr [_soft_step_fraction],0x1
    adc ebp,0x0
.Lcenter_interpolated_tail_2:
    {load} mov esi,Dword ptr [esi*4+_soft_history_a]
    cmp Dword ptr [_soft_interpolation_enabled],0x0
    {disp32} jne .Lstereo_interpolated_blocks
.Lstereo_blocks:
    cmp Dword ptr [_soft_run_frames],0x10
    {disp32} jb .Lstereo_tail
    stereo_step 0, .Lstereo_volume_0, .Lstereo_right_volume_0, 0, 0
    stereo_step 4, .Lstereo_volume_1, .Lstereo_right_volume_1, 0, 0
    stereo_step 8, .Lstereo_volume_2, .Lstereo_right_volume_2, 0, 0
    stereo_step 12, .Lstereo_volume_3, .Lstereo_right_volume_3, 0, 0
    stereo_step 16, .Lstereo_volume_4, .Lstereo_right_volume_4, 0, 0
    stereo_step 20, .Lstereo_volume_5, .Lstereo_right_volume_5, 0, 0
    stereo_step 24, .Lstereo_volume_6, .Lstereo_right_volume_6, 0, 0
    stereo_step 28, .Lstereo_volume_7, .Lstereo_right_volume_7, 0, 0
    stereo_step 32, .Lstereo_volume_8, .Lstereo_right_volume_8, 0, 0
    stereo_step 36, .Lstereo_volume_9, .Lstereo_right_volume_9, 0, 0
    stereo_step 40, .Lstereo_volume_10, .Lstereo_right_volume_10, 0, 0
    stereo_step 44, .Lstereo_volume_11, .Lstereo_right_volume_11, 0, 0
    stereo_step 48, .Lstereo_volume_12, .Lstereo_right_volume_12, 0, 0
    stereo_step 52, .Lstereo_volume_13, .Lstereo_right_volume_13, 0, 0
    stereo_step 56, .Lstereo_volume_14, .Lstereo_right_volume_14, 0, 0
    stereo_step 60, .Lstereo_volume_15, .Lstereo_right_volume_15, 0, 0
    add edi,0x40
    sub Dword ptr [_soft_run_frames],0x10
    je .Lstereo_tail_1
    {disp32} jmp .Lstereo_blocks
.Lstereo_tail:
    stereo_step 0, .Lstereo_volume_16, .Lstereo_right_volume_16, 0, 0
    add edi,0x4
    dec Dword ptr [_soft_run_frames]
    jne .Lstereo_tail
.Lstereo_tail_1:
    pop Dword ptr [_soft_step_fraction]
    {disp32} jmp .Lcommit_channel
.Lstereo_interpolated_blocks:
    cmp Dword ptr [_soft_run_frames],0x10
    {disp32} jb .Lstereo_interpolated_tail
    stereo_step 0, .Lstereo_interpolated_volume_0, .Lstereo_interpolated_right_volume_0, 1, .Lstereo_interpolated_round_0
    stereo_step 4, .Lstereo_interpolated_volume_1, .Lstereo_interpolated_right_volume_1, 1, .Lstereo_interpolated_round_1
    stereo_step 8, .Lstereo_interpolated_volume_2, .Lstereo_interpolated_right_volume_2, 1, .Lstereo_interpolated_round_2
    stereo_step 12, .Lstereo_interpolated_volume_3, .Lstereo_interpolated_right_volume_3, 1, .Lstereo_interpolated_round_3
    stereo_step 16, .Lstereo_interpolated_volume_4, .Lstereo_interpolated_right_volume_4, 1, .Lstereo_interpolated_round_4
    stereo_step 20, .Lstereo_interpolated_volume_5, .Lstereo_interpolated_right_volume_5, 1, .Lstereo_interpolated_round_5
    stereo_step 24, .Lstereo_interpolated_volume_6, .Lstereo_interpolated_right_volume_6, 1, .Lstereo_interpolated_round_6
    stereo_step 28, .Lstereo_interpolated_volume_7, .Lstereo_interpolated_right_volume_7, 1, .Lstereo_interpolated_round_7
    stereo_step 32, .Lstereo_interpolated_volume_8, .Lstereo_interpolated_right_volume_8, 1, .Lstereo_interpolated_round_8
    stereo_step 36, .Lstereo_interpolated_volume_9, .Lstereo_interpolated_right_volume_9, 1, .Lstereo_interpolated_round_9
    stereo_step 40, .Lstereo_interpolated_volume_10, .Lstereo_interpolated_right_volume_10, 1, .Lstereo_interpolated_round_10
    stereo_step 44, .Lstereo_interpolated_volume_11, .Lstereo_interpolated_right_volume_11, 1, .Lstereo_interpolated_round_11
    stereo_step 48, .Lstereo_interpolated_volume_12, .Lstereo_interpolated_right_volume_12, 1, .Lstereo_interpolated_round_12
    stereo_step 52, .Lstereo_interpolated_volume_13, .Lstereo_interpolated_right_volume_13, 1, .Lstereo_interpolated_round_13
    stereo_step 56, .Lstereo_interpolated_volume_14, .Lstereo_interpolated_right_volume_14, 1, .Lstereo_interpolated_round_14
    stereo_step 60, .Lstereo_interpolated_volume_15, .Lstereo_interpolated_right_volume_15, 1, .Lstereo_interpolated_round_15
    add edi,0x40
    sub Dword ptr [_soft_run_frames],0x10
    je .Lstereo_interpolated_tail_1
    {disp32} jmp .Lstereo_interpolated_blocks
.Lstereo_interpolated_tail:
    stereo_step 0, .Lstereo_interpolated_volume_16, .Lstereo_interpolated_right_volume_16, 1, .Lstereo_interpolated_round_16
    add edi,0x4
    dec Dword ptr [_soft_run_frames]
    jne .Lstereo_interpolated_tail
.Lstereo_interpolated_tail_1:
    pop Dword ptr [_soft_step_fraction]
.Lcommit_channel:
    mov eax,esi
    pop ebx
    pop esi
    mov Dword ptr [esi*4+_soft_history_b],ecx
    mov Dword ptr [esi*4+_soft_history_a],eax
    pop ecx
    or ecx,ecx
    {disp32} je .Ladvance_channel
    {disp8} test byte ptr [ebx+0x10],0x3
    je .Lfinish_sample
    {disp8} test byte ptr [ebx+0x10],0x2
    jne .Lcommit_channel_1
    {load} {disp8} sub eax,Dword ptr [ebx+0xc]
    {load} {disp8} add eax,Dword ptr [ebx+0x8]
    mov Dword ptr [esi*4+_soft_history_a],eax
    {disp32} jmp .Lchannel_run
.Lcommit_channel_1:
    {disp32} cmp byte ptr [esi+_soft_history_flags],0x0
    jne .Lcommit_channel_2
    {load} {disp8} sub eax,Dword ptr [ebx+0xc]
    not Dword ptr [esi*4+_soft_history_b]
    not eax
    add Dword ptr [esi*4+_soft_history_b],0x1
    adc eax,0x1
    {load} {disp8} add eax,Dword ptr [ebx+0xc]
    mov Dword ptr [esi*4+_soft_history_a],eax
    jmp .Lcommit_channel_3
.Lcommit_channel_2:
    {load} {disp8} sub eax,Dword ptr [ebx+0x8]
    not Dword ptr [esi*4+_soft_history_b]
    not eax
    add Dword ptr [esi*4+_soft_history_b],0x1
    adc eax,0x1
    {load} {disp8} add eax,Dword ptr [ebx+0x8]
    mov Dword ptr [esi*4+_soft_history_a],eax
.Lcommit_channel_3:
    {disp32} xor byte ptr [esi+_soft_history_flags],0x1
    {disp32} jmp .Lchannel_run
.Lfinish_sample:
    xor eax,eax
    mov Dword ptr [esi*4+_soft_history_a],eax
    mov Dword ptr [esi*4+_soft_history_b],eax
    mov Dword ptr [esi*4+_mixer_channel_sample],eax
    {disp32} mov byte ptr [esi+_mixer_channel_flags],0x1
.Ladvance_channel:
# Channel count is an inclusive last index, not a number of voices.
    inc esi
    {load} cmp esi,Dword ptr [_mixer_channel_count]
    {disp32} jbe .Lchannel
    mov eax,[_soft_tick_frames]
    add Dword ptr [_soft_output_offset],eax
    sub Dword ptr [_soft_remaining_frames],eax
    {disp32} jne .Lrender_tick
    cmp byte ptr [_soft_flag_c],0x0
    {disp32} jne .Lplanar_output
    cmp byte ptr [_soft_flag_a],0x0
    {disp32} je .Lmono_output
    cmp byte ptr [_soft_flag_b],0x0
    {disp32} jne .Linterleaved_stereo16
    {load} mov ebp,Dword ptr [_soft_requested_frames]
    {load} mov esi,Dword ptr [_soft_work_a]
    {load} mov ecx,Dword ptr [_soft_work_b]
    {load} mov edi,Dword ptr [_soft_output_a]
    xor ebx,ebx
    {load} mov edx,Dword ptr [_soft_clip_table]
.Ladvance_channel_1:
    cmp ebp,0x10
    {disp32} jb .Ladvance_channel_2
    {disp8} movsx eax,word ptr [esi+0x2]
    mov Dword ptr [esi],ebx
    {load} mov al,byte ptr [edx+eax*1]
    {disp8} mov byte ptr [edi+0x1],al
    {disp8} movsx eax,word ptr [ecx+0x2]
    mov Dword ptr [ecx],ebx
    {load} mov al,byte ptr [edx+eax*1]
    mov byte ptr [edi],al
    {disp8} movsx eax,word ptr [esi+0x6]
    {disp8} mov Dword ptr [esi+0x4],ebx
    {load} mov al,byte ptr [edx+eax*1]
    {disp8} mov byte ptr [edi+0x3],al
    {disp8} movsx eax,word ptr [ecx+0x6]
    {disp8} mov Dword ptr [ecx+0x4],ebx
    {load} mov al,byte ptr [edx+eax*1]
    {disp8} mov byte ptr [edi+0x2],al
    {disp8} movsx eax,word ptr [esi+0xa]
    {disp8} mov Dword ptr [esi+0x8],ebx
    {load} mov al,byte ptr [edx+eax*1]
    {disp8} mov byte ptr [edi+0x5],al
    {disp8} movsx eax,word ptr [ecx+0xa]
    {disp8} mov Dword ptr [ecx+0x8],ebx
    {load} mov al,byte ptr [edx+eax*1]
    {disp8} mov byte ptr [edi+0x4],al
    {disp8} movsx eax,word ptr [esi+0xe]
    {disp8} mov Dword ptr [esi+0xc],ebx
    {load} mov al,byte ptr [edx+eax*1]
    {disp8} mov byte ptr [edi+0x7],al
    {disp8} movsx eax,word ptr [ecx+0xe]
    {disp8} mov Dword ptr [ecx+0xc],ebx
    {load} mov al,byte ptr [edx+eax*1]
    {disp8} mov byte ptr [edi+0x6],al
    {disp8} movsx eax,word ptr [esi+0x12]
    {disp8} mov Dword ptr [esi+0x10],ebx
    {load} mov al,byte ptr [edx+eax*1]
    {disp8} mov byte ptr [edi+0x9],al
    {disp8} movsx eax,word ptr [ecx+0x12]
    {disp8} mov Dword ptr [ecx+0x10],ebx
    {load} mov al,byte ptr [edx+eax*1]
    {disp8} mov byte ptr [edi+0x8],al
    {disp8} movsx eax,word ptr [esi+0x16]
    {disp8} mov Dword ptr [esi+0x14],ebx
    {load} mov al,byte ptr [edx+eax*1]
    {disp8} mov byte ptr [edi+0xb],al
    {disp8} movsx eax,word ptr [ecx+0x16]
    {disp8} mov Dword ptr [ecx+0x14],ebx
    {load} mov al,byte ptr [edx+eax*1]
    {disp8} mov byte ptr [edi+0xa],al
    {disp8} movsx eax,word ptr [esi+0x1a]
    {disp8} mov Dword ptr [esi+0x18],ebx
    {load} mov al,byte ptr [edx+eax*1]
    {disp8} mov byte ptr [edi+0xd],al
    {disp8} movsx eax,word ptr [ecx+0x1a]
    {disp8} mov Dword ptr [ecx+0x18],ebx
    {load} mov al,byte ptr [edx+eax*1]
    {disp8} mov byte ptr [edi+0xc],al
    {disp8} movsx eax,word ptr [esi+0x1e]
    {disp8} mov Dword ptr [esi+0x1c],ebx
    {load} mov al,byte ptr [edx+eax*1]
    {disp8} mov byte ptr [edi+0xf],al
    {disp8} movsx eax,word ptr [ecx+0x1e]
    {disp8} mov Dword ptr [ecx+0x1c],ebx
    {load} mov al,byte ptr [edx+eax*1]
    {disp8} mov byte ptr [edi+0xe],al
    {disp8} movsx eax,word ptr [esi+0x22]
    {disp8} mov Dword ptr [esi+0x20],ebx
    {load} mov al,byte ptr [edx+eax*1]
    {disp8} mov byte ptr [edi+0x11],al
    {disp8} movsx eax,word ptr [ecx+0x22]
    {disp8} mov Dword ptr [ecx+0x20],ebx
    {load} mov al,byte ptr [edx+eax*1]
    {disp8} mov byte ptr [edi+0x10],al
    {disp8} movsx eax,word ptr [esi+0x26]
    {disp8} mov Dword ptr [esi+0x24],ebx
    {load} mov al,byte ptr [edx+eax*1]
    {disp8} mov byte ptr [edi+0x13],al
    {disp8} movsx eax,word ptr [ecx+0x26]
    {disp8} mov Dword ptr [ecx+0x24],ebx
    {load} mov al,byte ptr [edx+eax*1]
    {disp8} mov byte ptr [edi+0x12],al
    {disp8} movsx eax,word ptr [esi+0x2a]
    {disp8} mov Dword ptr [esi+0x28],ebx
    {load} mov al,byte ptr [edx+eax*1]
    {disp8} mov byte ptr [edi+0x15],al
    {disp8} movsx eax,word ptr [ecx+0x2a]
    {disp8} mov Dword ptr [ecx+0x28],ebx
    {load} mov al,byte ptr [edx+eax*1]
    {disp8} mov byte ptr [edi+0x14],al
    {disp8} movsx eax,word ptr [esi+0x2e]
    {disp8} mov Dword ptr [esi+0x2c],ebx
    {load} mov al,byte ptr [edx+eax*1]
    {disp8} mov byte ptr [edi+0x17],al
    {disp8} movsx eax,word ptr [ecx+0x2e]
    {disp8} mov Dword ptr [ecx+0x2c],ebx
    {load} mov al,byte ptr [edx+eax*1]
    {disp8} mov byte ptr [edi+0x16],al
    {disp8} movsx eax,word ptr [esi+0x32]
    {disp8} mov Dword ptr [esi+0x30],ebx
    {load} mov al,byte ptr [edx+eax*1]
    {disp8} mov byte ptr [edi+0x19],al
    {disp8} movsx eax,word ptr [ecx+0x32]
    {disp8} mov Dword ptr [ecx+0x30],ebx
    {load} mov al,byte ptr [edx+eax*1]
    {disp8} mov byte ptr [edi+0x18],al
    {disp8} movsx eax,word ptr [esi+0x36]
    {disp8} mov Dword ptr [esi+0x34],ebx
    {load} mov al,byte ptr [edx+eax*1]
    {disp8} mov byte ptr [edi+0x1b],al
    {disp8} movsx eax,word ptr [ecx+0x36]
    {disp8} mov Dword ptr [ecx+0x34],ebx
    {load} mov al,byte ptr [edx+eax*1]
    {disp8} mov byte ptr [edi+0x1a],al
    {disp8} movsx eax,word ptr [esi+0x3a]
    {disp8} mov Dword ptr [esi+0x38],ebx
    {load} mov al,byte ptr [edx+eax*1]
    {disp8} mov byte ptr [edi+0x1d],al
    {disp8} movsx eax,word ptr [ecx+0x3a]
    {disp8} mov Dword ptr [ecx+0x38],ebx
    {load} mov al,byte ptr [edx+eax*1]
    {disp8} mov byte ptr [edi+0x1c],al
    {disp8} movsx eax,word ptr [esi+0x3e]
    {disp8} mov Dword ptr [esi+0x3c],ebx
    {load} mov al,byte ptr [edx+eax*1]
    {disp8} mov byte ptr [edi+0x1f],al
    {disp8} movsx eax,word ptr [ecx+0x3e]
    {disp8} mov Dword ptr [ecx+0x3c],ebx
    {load} mov al,byte ptr [edx+eax*1]
    {disp8} mov byte ptr [edi+0x1e],al
    add edi,0x20
    add esi,0x40
    add ecx,0x40
    sub ebp,0x10
    {disp32} je .Lrender_done
    {disp32} jmp .Ladvance_channel_1
.Ladvance_channel_2:
    {disp8} movsx eax,word ptr [esi+0x2]
    mov Dword ptr [esi],ebx
    {load} mov al,byte ptr [edx+eax*1]
    {disp8} mov byte ptr [edi+0x1],al
    {disp8} movsx eax,word ptr [ecx+0x2]
    mov Dword ptr [ecx],ebx
    {load} mov al,byte ptr [edx+eax*1]
    mov byte ptr [edi],al
    add edi,0x2
    add esi,0x4
    add ecx,0x4
    dec ebp
    jne .Ladvance_channel_2
    {disp32} jmp .Lrender_done
.Linterleaved_stereo16:
    {load} mov ebp,Dword ptr [_soft_requested_frames]
    {load} mov esi,Dword ptr [_soft_work_a]
    {load} mov ecx,Dword ptr [_soft_work_b]
    {load} mov edi,Dword ptr [_soft_output_a]
    xor ebx,ebx
.Linterleaved_stereo16_1:
    cmp ebp,0x10
    {disp32} jb .Linterleaved_stereo16_34
    {load} mov eax,Dword ptr [esi]
    {load} mov edx,Dword ptr [ecx]
    mov Dword ptr [esi],ebx
    mov Dword ptr [ecx],ebx
    clip_sample eax, .Linterleaved_stereo16_37, .Linterleaved_stereo16_38
.Linterleaved_stereo16_2:
    clip_sample edx, .Linterleaved_stereo16_39, .Linterleaved_stereo16_40
.Linterleaved_stereo16_3:
    {disp8} mov byte ptr [edi+0x2],al
    mov byte ptr [edi],dl
    {disp8} mov byte ptr [edi+0x3],ah
    {disp8} mov byte ptr [edi+0x1],dh
    {load} {disp8} mov eax,Dword ptr [esi+0x4]
    {load} {disp8} mov edx,Dword ptr [ecx+0x4]
    {disp8} mov Dword ptr [esi+0x4],ebx
    {disp8} mov Dword ptr [ecx+0x4],ebx
    clip_sample eax, .Linterleaved_stereo16_41, .Linterleaved_stereo16_42
.Linterleaved_stereo16_4:
    clip_sample edx, .Linterleaved_stereo16_43, .Linterleaved_stereo16_44
.Linterleaved_stereo16_5:
    {disp8} mov byte ptr [edi+0x6],al
    {disp8} mov byte ptr [edi+0x4],dl
    {disp8} mov byte ptr [edi+0x7],ah
    {disp8} mov byte ptr [edi+0x5],dh
    {load} {disp8} mov eax,Dword ptr [esi+0x8]
    {load} {disp8} mov edx,Dword ptr [ecx+0x8]
    {disp8} mov Dword ptr [esi+0x8],ebx
    {disp8} mov Dword ptr [ecx+0x8],ebx
    clip_sample eax, .Linterleaved_stereo16_45, .Linterleaved_stereo16_46
.Linterleaved_stereo16_6:
    clip_sample edx, .Linterleaved_stereo16_47, .Linterleaved_stereo16_48
.Linterleaved_stereo16_7:
    {disp8} mov byte ptr [edi+0xa],al
    {disp8} mov byte ptr [edi+0x8],dl
    {disp8} mov byte ptr [edi+0xb],ah
    {disp8} mov byte ptr [edi+0x9],dh
    {load} {disp8} mov eax,Dword ptr [esi+0xc]
    {load} {disp8} mov edx,Dword ptr [ecx+0xc]
    {disp8} mov Dword ptr [esi+0xc],ebx
    {disp8} mov Dword ptr [ecx+0xc],ebx
    clip_sample eax, .Linterleaved_stereo16_49, .Linterleaved_stereo16_50
.Linterleaved_stereo16_8:
    clip_sample edx, .Linterleaved_stereo16_51, .Linterleaved_stereo16_52
.Linterleaved_stereo16_9:
    {disp8} mov byte ptr [edi+0xe],al
    {disp8} mov byte ptr [edi+0xc],dl
    {disp8} mov byte ptr [edi+0xf],ah
    {disp8} mov byte ptr [edi+0xd],dh
    {load} {disp8} mov eax,Dword ptr [esi+0x10]
    {load} {disp8} mov edx,Dword ptr [ecx+0x10]
    {disp8} mov Dword ptr [esi+0x10],ebx
    {disp8} mov Dword ptr [ecx+0x10],ebx
    clip_sample eax, .Linterleaved_stereo16_53, .Linterleaved_stereo16_54
.Linterleaved_stereo16_10:
    clip_sample edx, .Linterleaved_stereo16_55, .Linterleaved_stereo16_56
.Linterleaved_stereo16_11:
    {disp8} mov byte ptr [edi+0x12],al
    {disp8} mov byte ptr [edi+0x10],dl
    {disp8} mov byte ptr [edi+0x13],ah
    {disp8} mov byte ptr [edi+0x11],dh
    {load} {disp8} mov eax,Dword ptr [esi+0x14]
    {load} {disp8} mov edx,Dword ptr [ecx+0x14]
    {disp8} mov Dword ptr [esi+0x14],ebx
    {disp8} mov Dword ptr [ecx+0x14],ebx
    clip_sample eax, .Linterleaved_stereo16_57, .Linterleaved_stereo16_58
.Linterleaved_stereo16_12:
    clip_sample edx, .Linterleaved_stereo16_59, .Linterleaved_stereo16_60
.Linterleaved_stereo16_13:
    {disp8} mov byte ptr [edi+0x16],al
    {disp8} mov byte ptr [edi+0x14],dl
    {disp8} mov byte ptr [edi+0x17],ah
    {disp8} mov byte ptr [edi+0x15],dh
    {load} {disp8} mov eax,Dword ptr [esi+0x18]
    {load} {disp8} mov edx,Dword ptr [ecx+0x18]
    {disp8} mov Dword ptr [esi+0x18],ebx
    {disp8} mov Dword ptr [ecx+0x18],ebx
    clip_sample eax, .Linterleaved_stereo16_61, .Linterleaved_stereo16_62
.Linterleaved_stereo16_14:
    clip_sample edx, .Linterleaved_stereo16_63, .Linterleaved_stereo16_64
.Linterleaved_stereo16_15:
    {disp8} mov byte ptr [edi+0x1a],al
    {disp8} mov byte ptr [edi+0x18],dl
    {disp8} mov byte ptr [edi+0x1b],ah
    {disp8} mov byte ptr [edi+0x19],dh
    {load} {disp8} mov eax,Dword ptr [esi+0x1c]
    {load} {disp8} mov edx,Dword ptr [ecx+0x1c]
    {disp8} mov Dword ptr [esi+0x1c],ebx
    {disp8} mov Dword ptr [ecx+0x1c],ebx
    clip_sample eax, .Linterleaved_stereo16_65, .Linterleaved_stereo16_66
.Linterleaved_stereo16_16:
    clip_sample edx, .Linterleaved_stereo16_67, .Linterleaved_stereo16_68
.Linterleaved_stereo16_17:
    {disp8} mov byte ptr [edi+0x1e],al
    {disp8} mov byte ptr [edi+0x1c],dl
    {disp8} mov byte ptr [edi+0x1f],ah
    {disp8} mov byte ptr [edi+0x1d],dh
    {load} {disp8} mov eax,Dword ptr [esi+0x20]
    {load} {disp8} mov edx,Dword ptr [ecx+0x20]
    {disp8} mov Dword ptr [esi+0x20],ebx
    {disp8} mov Dword ptr [ecx+0x20],ebx
    clip_sample eax, .Linterleaved_stereo16_69, .Linterleaved_stereo16_70
.Linterleaved_stereo16_18:
    clip_sample edx, .Linterleaved_stereo16_71, .Linterleaved_stereo16_72
.Linterleaved_stereo16_19:
    {disp8} mov byte ptr [edi+0x22],al
    {disp8} mov byte ptr [edi+0x20],dl
    {disp8} mov byte ptr [edi+0x23],ah
    {disp8} mov byte ptr [edi+0x21],dh
    {load} {disp8} mov eax,Dword ptr [esi+0x24]
    {load} {disp8} mov edx,Dword ptr [ecx+0x24]
    {disp8} mov Dword ptr [esi+0x24],ebx
    {disp8} mov Dword ptr [ecx+0x24],ebx
    clip_sample eax, .Linterleaved_stereo16_73, .Linterleaved_stereo16_74
.Linterleaved_stereo16_20:
    clip_sample edx, .Linterleaved_stereo16_75, .Linterleaved_stereo16_76
.Linterleaved_stereo16_21:
    {disp8} mov byte ptr [edi+0x26],al
    {disp8} mov byte ptr [edi+0x24],dl
    {disp8} mov byte ptr [edi+0x27],ah
    {disp8} mov byte ptr [edi+0x25],dh
    {load} {disp8} mov eax,Dword ptr [esi+0x28]
    {load} {disp8} mov edx,Dword ptr [ecx+0x28]
    {disp8} mov Dword ptr [esi+0x28],ebx
    {disp8} mov Dword ptr [ecx+0x28],ebx
    clip_sample eax, .Linterleaved_stereo16_77, .Linterleaved_stereo16_78
.Linterleaved_stereo16_22:
    clip_sample edx, .Linterleaved_stereo16_79, .Linterleaved_stereo16_80
.Linterleaved_stereo16_23:
    {disp8} mov byte ptr [edi+0x2a],al
    {disp8} mov byte ptr [edi+0x28],dl
    {disp8} mov byte ptr [edi+0x2b],ah
    {disp8} mov byte ptr [edi+0x29],dh
    {load} {disp8} mov eax,Dword ptr [esi+0x2c]
    {load} {disp8} mov edx,Dword ptr [ecx+0x2c]
    {disp8} mov Dword ptr [esi+0x2c],ebx
    {disp8} mov Dword ptr [ecx+0x2c],ebx
    clip_sample eax, .Linterleaved_stereo16_81, .Linterleaved_stereo16_82
.Linterleaved_stereo16_24:
    clip_sample edx, .Linterleaved_stereo16_83, .Linterleaved_stereo16_84
.Linterleaved_stereo16_25:
    {disp8} mov byte ptr [edi+0x2e],al
    {disp8} mov byte ptr [edi+0x2c],dl
    {disp8} mov byte ptr [edi+0x2f],ah
    {disp8} mov byte ptr [edi+0x2d],dh
    {load} {disp8} mov eax,Dword ptr [esi+0x30]
    {load} {disp8} mov edx,Dword ptr [ecx+0x30]
    {disp8} mov Dword ptr [esi+0x30],ebx
    {disp8} mov Dword ptr [ecx+0x30],ebx
    clip_sample eax, .Linterleaved_stereo16_85, .Linterleaved_stereo16_86
.Linterleaved_stereo16_26:
    clip_sample edx, .Linterleaved_stereo16_87, .Linterleaved_stereo16_88
.Linterleaved_stereo16_27:
    {disp8} mov byte ptr [edi+0x32],al
    {disp8} mov byte ptr [edi+0x30],dl
    {disp8} mov byte ptr [edi+0x33],ah
    {disp8} mov byte ptr [edi+0x31],dh
    {load} {disp8} mov eax,Dword ptr [esi+0x34]
    {load} {disp8} mov edx,Dword ptr [ecx+0x34]
    {disp8} mov Dword ptr [esi+0x34],ebx
    {disp8} mov Dword ptr [ecx+0x34],ebx
    clip_sample eax, .Linterleaved_stereo16_89, .Linterleaved_stereo16_90
.Linterleaved_stereo16_28:
    clip_sample edx, .Linterleaved_stereo16_91, .Linterleaved_stereo16_92
.Linterleaved_stereo16_29:
    {disp8} mov byte ptr [edi+0x36],al
    {disp8} mov byte ptr [edi+0x34],dl
    {disp8} mov byte ptr [edi+0x37],ah
    {disp8} mov byte ptr [edi+0x35],dh
    {load} {disp8} mov eax,Dword ptr [esi+0x38]
    {load} {disp8} mov edx,Dword ptr [ecx+0x38]
    {disp8} mov Dword ptr [esi+0x38],ebx
    {disp8} mov Dword ptr [ecx+0x38],ebx
    clip_sample eax, .Linterleaved_stereo16_93, .Linterleaved_stereo16_94
.Linterleaved_stereo16_30:
    clip_sample edx, .Linterleaved_stereo16_95, .Linterleaved_stereo16_96
.Linterleaved_stereo16_31:
    {disp8} mov byte ptr [edi+0x3a],al
    {disp8} mov byte ptr [edi+0x38],dl
    {disp8} mov byte ptr [edi+0x3b],ah
    {disp8} mov byte ptr [edi+0x39],dh
    {load} {disp8} mov eax,Dword ptr [esi+0x3c]
    {load} {disp8} mov edx,Dword ptr [ecx+0x3c]
    {disp8} mov Dword ptr [esi+0x3c],ebx
    {disp8} mov Dword ptr [ecx+0x3c],ebx
    clip_sample eax, .Linterleaved_stereo16_97, .Linterleaved_stereo16_98
.Linterleaved_stereo16_32:
    clip_sample edx, .Linterleaved_stereo16_99, .Linterleaved_stereo16_100
.Linterleaved_stereo16_33:
    {disp8} mov byte ptr [edi+0x3e],al
    {disp8} mov byte ptr [edi+0x3c],dl
    {disp8} mov byte ptr [edi+0x3f],ah
    {disp8} mov byte ptr [edi+0x3d],dh
    add edi,0x40
    add esi,0x40
    add ecx,0x40
    sub ebp,0x10
    {disp32} je .Lrender_done
    {disp32} jmp .Linterleaved_stereo16_1
.Linterleaved_stereo16_34:
    {load} mov eax,Dword ptr [esi]
    {load} mov edx,Dword ptr [ecx]
    mov Dword ptr [esi],ebx
    mov Dword ptr [ecx],ebx
    clip_sample eax, .Linterleaved_stereo16_101, .Linterleaved_stereo16_102
.Linterleaved_stereo16_35:
    clip_sample edx, .Linterleaved_stereo16_103, .Linterleaved_stereo16_104
.Linterleaved_stereo16_36:
    {disp8} mov byte ptr [edi+0x2],al
    mov byte ptr [edi],dl
    {disp8} mov byte ptr [edi+0x3],ah
    {disp8} mov byte ptr [edi+0x1],dh
    add edi,0x4
    add esi,0x4
    add ecx,0x4
    dec ebp
    jne .Linterleaved_stereo16_34
    {disp32} jmp .Lrender_done
.Linterleaved_stereo16_37:
    mov eax,0xffff8000
    {disp32} jmp .Linterleaved_stereo16_2
.Linterleaved_stereo16_38:
    mov eax,0x7fff
    {disp32} jmp .Linterleaved_stereo16_2
.Linterleaved_stereo16_39:
    mov edx,0xffff8000
    {disp32} jmp .Linterleaved_stereo16_3
.Linterleaved_stereo16_40:
    mov edx,0x7fff
    {disp32} jmp .Linterleaved_stereo16_3
.Linterleaved_stereo16_41:
    mov eax,0xffff8000
    {disp32} jmp .Linterleaved_stereo16_4
.Linterleaved_stereo16_42:
    mov eax,0x7fff
    {disp32} jmp .Linterleaved_stereo16_4
.Linterleaved_stereo16_43:
    mov edx,0xffff8000
    {disp32} jmp .Linterleaved_stereo16_5
.Linterleaved_stereo16_44:
    mov edx,0x7fff
    {disp32} jmp .Linterleaved_stereo16_5
.Linterleaved_stereo16_45:
    mov eax,0xffff8000
    {disp32} jmp .Linterleaved_stereo16_6
.Linterleaved_stereo16_46:
    mov eax,0x7fff
    {disp32} jmp .Linterleaved_stereo16_6
.Linterleaved_stereo16_47:
    mov edx,0xffff8000
    {disp32} jmp .Linterleaved_stereo16_7
.Linterleaved_stereo16_48:
    mov edx,0x7fff
    {disp32} jmp .Linterleaved_stereo16_7
.Linterleaved_stereo16_49:
    mov eax,0xffff8000
    {disp32} jmp .Linterleaved_stereo16_8
.Linterleaved_stereo16_50:
    mov eax,0x7fff
    {disp32} jmp .Linterleaved_stereo16_8
.Linterleaved_stereo16_51:
    mov edx,0xffff8000
    {disp32} jmp .Linterleaved_stereo16_9
.Linterleaved_stereo16_52:
    mov edx,0x7fff
    {disp32} jmp .Linterleaved_stereo16_9
.Linterleaved_stereo16_53:
    mov eax,0xffff8000
    {disp32} jmp .Linterleaved_stereo16_10
.Linterleaved_stereo16_54:
    mov eax,0x7fff
    {disp32} jmp .Linterleaved_stereo16_10
.Linterleaved_stereo16_55:
    mov edx,0xffff8000
    {disp32} jmp .Linterleaved_stereo16_11
.Linterleaved_stereo16_56:
    mov edx,0x7fff
    {disp32} jmp .Linterleaved_stereo16_11
.Linterleaved_stereo16_57:
    mov eax,0xffff8000
    {disp32} jmp .Linterleaved_stereo16_12
.Linterleaved_stereo16_58:
    mov eax,0x7fff
    {disp32} jmp .Linterleaved_stereo16_12
.Linterleaved_stereo16_59:
    mov edx,0xffff8000
    {disp32} jmp .Linterleaved_stereo16_13
.Linterleaved_stereo16_60:
    mov edx,0x7fff
    {disp32} jmp .Linterleaved_stereo16_13
.Linterleaved_stereo16_61:
    mov eax,0xffff8000
    {disp32} jmp .Linterleaved_stereo16_14
.Linterleaved_stereo16_62:
    mov eax,0x7fff
    {disp32} jmp .Linterleaved_stereo16_14
.Linterleaved_stereo16_63:
    mov edx,0xffff8000
    {disp32} jmp .Linterleaved_stereo16_15
.Linterleaved_stereo16_64:
    mov edx,0x7fff
    {disp32} jmp .Linterleaved_stereo16_15
.Linterleaved_stereo16_65:
    mov eax,0xffff8000
    {disp32} jmp .Linterleaved_stereo16_16
.Linterleaved_stereo16_66:
    mov eax,0x7fff
    {disp32} jmp .Linterleaved_stereo16_16
.Linterleaved_stereo16_67:
    mov edx,0xffff8000
    {disp32} jmp .Linterleaved_stereo16_17
.Linterleaved_stereo16_68:
    mov edx,0x7fff
    {disp32} jmp .Linterleaved_stereo16_17
.Linterleaved_stereo16_69:
    mov eax,0xffff8000
    {disp32} jmp .Linterleaved_stereo16_18
.Linterleaved_stereo16_70:
    mov eax,0x7fff
    {disp32} jmp .Linterleaved_stereo16_18
.Linterleaved_stereo16_71:
    mov edx,0xffff8000
    {disp32} jmp .Linterleaved_stereo16_19
.Linterleaved_stereo16_72:
    mov edx,0x7fff
    {disp32} jmp .Linterleaved_stereo16_19
.Linterleaved_stereo16_73:
    mov eax,0xffff8000
    {disp32} jmp .Linterleaved_stereo16_20
.Linterleaved_stereo16_74:
    mov eax,0x7fff
    {disp32} jmp .Linterleaved_stereo16_20
.Linterleaved_stereo16_75:
    mov edx,0xffff8000
    {disp32} jmp .Linterleaved_stereo16_21
.Linterleaved_stereo16_76:
    mov edx,0x7fff
    {disp32} jmp .Linterleaved_stereo16_21
.Linterleaved_stereo16_77:
    mov eax,0xffff8000
    {disp32} jmp .Linterleaved_stereo16_22
.Linterleaved_stereo16_78:
    mov eax,0x7fff
    {disp32} jmp .Linterleaved_stereo16_22
.Linterleaved_stereo16_79:
    mov edx,0xffff8000
    {disp32} jmp .Linterleaved_stereo16_23
.Linterleaved_stereo16_80:
    mov edx,0x7fff
    {disp32} jmp .Linterleaved_stereo16_23
.Linterleaved_stereo16_81:
    mov eax,0xffff8000
    {disp32} jmp .Linterleaved_stereo16_24
.Linterleaved_stereo16_82:
    mov eax,0x7fff
    {disp32} jmp .Linterleaved_stereo16_24
.Linterleaved_stereo16_83:
    mov edx,0xffff8000
    {disp32} jmp .Linterleaved_stereo16_25
.Linterleaved_stereo16_84:
    mov edx,0x7fff
    {disp32} jmp .Linterleaved_stereo16_25
.Linterleaved_stereo16_85:
    mov eax,0xffff8000
    {disp32} jmp .Linterleaved_stereo16_26
.Linterleaved_stereo16_86:
    mov eax,0x7fff
    {disp32} jmp .Linterleaved_stereo16_26
.Linterleaved_stereo16_87:
    mov edx,0xffff8000
    {disp32} jmp .Linterleaved_stereo16_27
.Linterleaved_stereo16_88:
    mov edx,0x7fff
    {disp32} jmp .Linterleaved_stereo16_27
.Linterleaved_stereo16_89:
    mov eax,0xffff8000
    {disp32} jmp .Linterleaved_stereo16_28
.Linterleaved_stereo16_90:
    mov eax,0x7fff
    {disp32} jmp .Linterleaved_stereo16_28
.Linterleaved_stereo16_91:
    mov edx,0xffff8000
    {disp32} jmp .Linterleaved_stereo16_29
.Linterleaved_stereo16_92:
    mov edx,0x7fff
    {disp32} jmp .Linterleaved_stereo16_29
.Linterleaved_stereo16_93:
    mov eax,0xffff8000
    {disp32} jmp .Linterleaved_stereo16_30
.Linterleaved_stereo16_94:
    mov eax,0x7fff
    {disp32} jmp .Linterleaved_stereo16_30
.Linterleaved_stereo16_95:
    mov edx,0xffff8000
    {disp32} jmp .Linterleaved_stereo16_31
.Linterleaved_stereo16_96:
    mov edx,0x7fff
    {disp32} jmp .Linterleaved_stereo16_31
.Linterleaved_stereo16_97:
    mov eax,0xffff8000
    {disp32} jmp .Linterleaved_stereo16_32
.Linterleaved_stereo16_98:
    mov eax,0x7fff
    {disp32} jmp .Linterleaved_stereo16_32
.Linterleaved_stereo16_99:
    mov edx,0xffff8000
    {disp32} jmp .Linterleaved_stereo16_33
.Linterleaved_stereo16_100:
    mov edx,0x7fff
    {disp32} jmp .Linterleaved_stereo16_33
.Linterleaved_stereo16_101:
    mov eax,0xffff8000
    {disp32} jmp .Linterleaved_stereo16_35
.Linterleaved_stereo16_102:
    mov eax,0x7fff
    {disp32} jmp .Linterleaved_stereo16_35
.Linterleaved_stereo16_103:
    mov edx,0xffff8000
    {disp32} jmp .Linterleaved_stereo16_36
.Linterleaved_stereo16_104:
    mov edx,0x7fff
    {disp32} jmp .Linterleaved_stereo16_36
.Lmono_output:
    cmp byte ptr [_soft_flag_b],0x0
    {disp32} jne .Lmono_output_3
    {load} mov ecx,Dword ptr [_soft_requested_frames]
    {load} mov esi,Dword ptr [_soft_work_a]
    {load} mov edi,Dword ptr [_soft_output_a]
    xor ebx,ebx
    {load} mov edx,Dword ptr [_soft_clip_table]
.Lmono_output_1:
    cmp ecx,0x10
    {disp32} jb .Lmono_output_2
    {disp8} movsx eax,word ptr [esi+0x2]
    mov Dword ptr [esi],ebx
    {load} mov al,byte ptr [edx+eax*1]
    mov byte ptr [edi],al
    {disp8} movsx eax,word ptr [esi+0x6]
    {disp8} mov Dword ptr [esi+0x4],ebx
    {load} mov al,byte ptr [edx+eax*1]
    {disp8} mov byte ptr [edi+0x1],al
    {disp8} movsx eax,word ptr [esi+0xa]
    {disp8} mov Dword ptr [esi+0x8],ebx
    {load} mov al,byte ptr [edx+eax*1]
    {disp8} mov byte ptr [edi+0x2],al
    {disp8} movsx eax,word ptr [esi+0xe]
    {disp8} mov Dword ptr [esi+0xc],ebx
    {load} mov al,byte ptr [edx+eax*1]
    {disp8} mov byte ptr [edi+0x3],al
    {disp8} movsx eax,word ptr [esi+0x12]
    {disp8} mov Dword ptr [esi+0x10],ebx
    {load} mov al,byte ptr [edx+eax*1]
    {disp8} mov byte ptr [edi+0x4],al
    {disp8} movsx eax,word ptr [esi+0x16]
    {disp8} mov Dword ptr [esi+0x14],ebx
    {load} mov al,byte ptr [edx+eax*1]
    {disp8} mov byte ptr [edi+0x5],al
    {disp8} movsx eax,word ptr [esi+0x1a]
    {disp8} mov Dword ptr [esi+0x18],ebx
    {load} mov al,byte ptr [edx+eax*1]
    {disp8} mov byte ptr [edi+0x6],al
    {disp8} movsx eax,word ptr [esi+0x1e]
    {disp8} mov Dword ptr [esi+0x1c],ebx
    {load} mov al,byte ptr [edx+eax*1]
    {disp8} mov byte ptr [edi+0x7],al
    {disp8} movsx eax,word ptr [esi+0x22]
    {disp8} mov Dword ptr [esi+0x20],ebx
    {load} mov al,byte ptr [edx+eax*1]
    {disp8} mov byte ptr [edi+0x8],al
    {disp8} movsx eax,word ptr [esi+0x26]
    {disp8} mov Dword ptr [esi+0x24],ebx
    {load} mov al,byte ptr [edx+eax*1]
    {disp8} mov byte ptr [edi+0x9],al
    {disp8} movsx eax,word ptr [esi+0x2a]
    {disp8} mov Dword ptr [esi+0x28],ebx
    {load} mov al,byte ptr [edx+eax*1]
    {disp8} mov byte ptr [edi+0xa],al
    {disp8} movsx eax,word ptr [esi+0x2e]
    {disp8} mov Dword ptr [esi+0x2c],ebx
    {load} mov al,byte ptr [edx+eax*1]
    {disp8} mov byte ptr [edi+0xb],al
    {disp8} movsx eax,word ptr [esi+0x32]
    {disp8} mov Dword ptr [esi+0x30],ebx
    {load} mov al,byte ptr [edx+eax*1]
    {disp8} mov byte ptr [edi+0xc],al
    {disp8} movsx eax,word ptr [esi+0x36]
    {disp8} mov Dword ptr [esi+0x34],ebx
    {load} mov al,byte ptr [edx+eax*1]
    {disp8} mov byte ptr [edi+0xd],al
    {disp8} movsx eax,word ptr [esi+0x3a]
    {disp8} mov Dword ptr [esi+0x38],ebx
    {load} mov al,byte ptr [edx+eax*1]
    {disp8} mov byte ptr [edi+0xe],al
    {disp8} movsx eax,word ptr [esi+0x3e]
    {disp8} mov Dword ptr [esi+0x3c],ebx
    {load} mov al,byte ptr [edx+eax*1]
    {disp8} mov byte ptr [edi+0xf],al
    add edi,0x10
    add esi,0x40
    sub ecx,0x10
    {disp32} je .Lrender_done
    {disp32} jmp .Lmono_output_1
.Lmono_output_2:
    {disp8} movsx eax,word ptr [esi+0x2]
    mov Dword ptr [esi],ebx
    {load} mov al,byte ptr [edx+eax*1]
    mov byte ptr [edi],al
    add edi,0x1
    add esi,0x4
    loop .Lmono_output_2
    {disp32} jmp .Lrender_done
.Lmono_output_3:
    {load} mov ebp,Dword ptr [_soft_requested_frames]
    {load} mov esi,Dword ptr [_soft_work_a]
    {load} mov edi,Dword ptr [_soft_output_a]
    xor ebx,ebx
.Lmono_output_4:
    cmp ebp,0x10
    {disp32} jb .Lmono_output_21
    {load} mov eax,Dword ptr [esi]
    mov Dword ptr [esi],ebx
    clip_sample eax, .Lmono_output_23, .Lmono_output_24
.Lmono_output_5:
    mov byte ptr [edi],al
    {disp8} mov byte ptr [edi+0x1],ah
    {load} {disp8} mov eax,Dword ptr [esi+0x4]
    {disp8} mov Dword ptr [esi+0x4],ebx
    clip_sample eax, .Lmono_output_25, .Lmono_output_26
.Lmono_output_6:
    {disp8} mov byte ptr [edi+0x2],al
    {disp8} mov byte ptr [edi+0x3],ah
    {load} {disp8} mov eax,Dword ptr [esi+0x8]
    {disp8} mov Dword ptr [esi+0x8],ebx
    clip_sample eax, .Lmono_output_27, .Lmono_output_28
.Lmono_output_7:
    {disp8} mov byte ptr [edi+0x4],al
    {disp8} mov byte ptr [edi+0x5],ah
    {load} {disp8} mov eax,Dword ptr [esi+0xc]
    {disp8} mov Dword ptr [esi+0xc],ebx
    clip_sample eax, .Lmono_output_29, .Lmono_output_30
.Lmono_output_8:
    {disp8} mov byte ptr [edi+0x6],al
    {disp8} mov byte ptr [edi+0x7],ah
    {load} {disp8} mov eax,Dword ptr [esi+0x10]
    {disp8} mov Dword ptr [esi+0x10],ebx
    clip_sample eax, .Lmono_output_31, .Lmono_output_32
.Lmono_output_9:
    {disp8} mov byte ptr [edi+0x8],al
    {disp8} mov byte ptr [edi+0x9],ah
    {load} {disp8} mov eax,Dword ptr [esi+0x14]
    {disp8} mov Dword ptr [esi+0x14],ebx
    clip_sample eax, .Lmono_output_33, .Lmono_output_34
.Lmono_output_10:
    {disp8} mov byte ptr [edi+0xa],al
    {disp8} mov byte ptr [edi+0xb],ah
    {load} {disp8} mov eax,Dword ptr [esi+0x18]
    {disp8} mov Dword ptr [esi+0x18],ebx
    clip_sample eax, .Lmono_output_35, .Lmono_output_36
.Lmono_output_11:
    {disp8} mov byte ptr [edi+0xc],al
    {disp8} mov byte ptr [edi+0xd],ah
    {load} {disp8} mov eax,Dword ptr [esi+0x1c]
    {disp8} mov Dword ptr [esi+0x1c],ebx
    clip_sample eax, .Lmono_output_37, .Lmono_output_38
.Lmono_output_12:
    {disp8} mov byte ptr [edi+0xe],al
    {disp8} mov byte ptr [edi+0xf],ah
    {load} {disp8} mov eax,Dword ptr [esi+0x20]
    {disp8} mov Dword ptr [esi+0x20],ebx
    clip_sample eax, .Lmono_output_39, .Lmono_output_40
.Lmono_output_13:
    {disp8} mov byte ptr [edi+0x10],al
    {disp8} mov byte ptr [edi+0x11],ah
    {load} {disp8} mov eax,Dword ptr [esi+0x24]
    {disp8} mov Dword ptr [esi+0x24],ebx
    clip_sample eax, .Lmono_output_41, .Lmono_output_42
.Lmono_output_14:
    {disp8} mov byte ptr [edi+0x12],al
    {disp8} mov byte ptr [edi+0x13],ah
    {load} {disp8} mov eax,Dword ptr [esi+0x28]
    {disp8} mov Dword ptr [esi+0x28],ebx
    clip_sample eax, .Lmono_output_43, .Lmono_output_44
.Lmono_output_15:
    {disp8} mov byte ptr [edi+0x14],al
    {disp8} mov byte ptr [edi+0x15],ah
    {load} {disp8} mov eax,Dword ptr [esi+0x2c]
    {disp8} mov Dword ptr [esi+0x2c],ebx
    clip_sample eax, .Lmono_output_45, .Lmono_output_46
.Lmono_output_16:
    {disp8} mov byte ptr [edi+0x16],al
    {disp8} mov byte ptr [edi+0x17],ah
    {load} {disp8} mov eax,Dword ptr [esi+0x30]
    {disp8} mov Dword ptr [esi+0x30],ebx
    clip_sample eax, .Lmono_output_47, .Lmono_output_48
.Lmono_output_17:
    {disp8} mov byte ptr [edi+0x18],al
    {disp8} mov byte ptr [edi+0x19],ah
    {load} {disp8} mov eax,Dword ptr [esi+0x34]
    {disp8} mov Dword ptr [esi+0x34],ebx
    clip_sample eax, .Lmono_output_49, .Lmono_output_50
.Lmono_output_18:
    {disp8} mov byte ptr [edi+0x1a],al
    {disp8} mov byte ptr [edi+0x1b],ah
    {load} {disp8} mov eax,Dword ptr [esi+0x38]
    {disp8} mov Dword ptr [esi+0x38],ebx
    clip_sample eax, .Lmono_output_51, .Lmono_output_52
.Lmono_output_19:
    {disp8} mov byte ptr [edi+0x1c],al
    {disp8} mov byte ptr [edi+0x1d],ah
    {load} {disp8} mov eax,Dword ptr [esi+0x3c]
    {disp8} mov Dword ptr [esi+0x3c],ebx
    clip_sample eax, .Lmono_output_53, .Lmono_output_54
.Lmono_output_20:
    {disp8} mov byte ptr [edi+0x1e],al
    {disp8} mov byte ptr [edi+0x1f],ah
    add edi,0x20
    add esi,0x40
    sub ebp,0x10
    {disp32} je .Lrender_done
    {disp32} jmp .Lmono_output_4
.Lmono_output_21:
    {load} mov eax,Dword ptr [esi]
    mov Dword ptr [esi],ebx
    clip_sample eax, .Lmono_output_55, .Lmono_output_56
.Lmono_output_22:
    mov byte ptr [edi],al
    {disp8} mov byte ptr [edi+0x1],ah
    add edi,0x2
    add esi,0x4
    dec ebp
    jne .Lmono_output_21
    {disp32} jmp .Lrender_done
.Lmono_output_23:
    mov eax,0xffff8000
    {disp32} jmp .Lmono_output_5
.Lmono_output_24:
    mov eax,0x7fff
    {disp32} jmp .Lmono_output_5
.Lmono_output_25:
    mov eax,0xffff8000
    {disp32} jmp .Lmono_output_6
.Lmono_output_26:
    mov eax,0x7fff
    {disp32} jmp .Lmono_output_6
.Lmono_output_27:
    mov eax,0xffff8000
    {disp32} jmp .Lmono_output_7
.Lmono_output_28:
    mov eax,0x7fff
    {disp32} jmp .Lmono_output_7
.Lmono_output_29:
    mov eax,0xffff8000
    {disp32} jmp .Lmono_output_8
.Lmono_output_30:
    mov eax,0x7fff
    {disp32} jmp .Lmono_output_8
.Lmono_output_31:
    mov eax,0xffff8000
    {disp32} jmp .Lmono_output_9
.Lmono_output_32:
    mov eax,0x7fff
    {disp32} jmp .Lmono_output_9
.Lmono_output_33:
    mov eax,0xffff8000
    {disp32} jmp .Lmono_output_10
.Lmono_output_34:
    mov eax,0x7fff
    {disp32} jmp .Lmono_output_10
.Lmono_output_35:
    mov eax,0xffff8000
    {disp32} jmp .Lmono_output_11
.Lmono_output_36:
    mov eax,0x7fff
    {disp32} jmp .Lmono_output_11
.Lmono_output_37:
    mov eax,0xffff8000
    {disp32} jmp .Lmono_output_12
.Lmono_output_38:
    mov eax,0x7fff
    {disp32} jmp .Lmono_output_12
.Lmono_output_39:
    mov eax,0xffff8000
    {disp32} jmp .Lmono_output_13
.Lmono_output_40:
    mov eax,0x7fff
    {disp32} jmp .Lmono_output_13
.Lmono_output_41:
    mov eax,0xffff8000
    {disp32} jmp .Lmono_output_14
.Lmono_output_42:
    mov eax,0x7fff
    {disp32} jmp .Lmono_output_14
.Lmono_output_43:
    mov eax,0xffff8000
    {disp32} jmp .Lmono_output_15
.Lmono_output_44:
    mov eax,0x7fff
    {disp32} jmp .Lmono_output_15
.Lmono_output_45:
    mov eax,0xffff8000
    {disp32} jmp .Lmono_output_16
.Lmono_output_46:
    mov eax,0x7fff
    {disp32} jmp .Lmono_output_16
.Lmono_output_47:
    mov eax,0xffff8000
    {disp32} jmp .Lmono_output_17
.Lmono_output_48:
    mov eax,0x7fff
    {disp32} jmp .Lmono_output_17
.Lmono_output_49:
    mov eax,0xffff8000
    {disp32} jmp .Lmono_output_18
.Lmono_output_50:
    mov eax,0x7fff
    {disp32} jmp .Lmono_output_18
.Lmono_output_51:
    mov eax,0xffff8000
    {disp32} jmp .Lmono_output_19
.Lmono_output_52:
    mov eax,0x7fff
    {disp32} jmp .Lmono_output_19
.Lmono_output_53:
    mov eax,0xffff8000
    {disp32} jmp .Lmono_output_20
.Lmono_output_54:
    mov eax,0x7fff
    {disp32} jmp .Lmono_output_20
.Lmono_output_55:
    mov eax,0xffff8000
    {disp32} jmp .Lmono_output_22
.Lmono_output_56:
    mov eax,0x7fff
    {disp32} jmp .Lmono_output_22
.Lplanar_output:
    {load} mov ebp,Dword ptr [_soft_requested_frames]
    {load} mov esi,Dword ptr [_soft_work_a]
    {load} mov ecx,Dword ptr [_soft_work_b]
    {load} mov edi,Dword ptr [_soft_output_a]
    {load} mov ebx,Dword ptr [_soft_output_b]
.Lplanar_output_1:
    cmp ebp,0x10
    {disp32} jb .Lplanar_output_34
    {load} mov eax,Dword ptr [esi]
    {load} mov edx,Dword ptr [ecx]
    mov Dword ptr [esi],0x0
    mov Dword ptr [ecx],0x0
    clip_sample eax, .Lplanar_output_37, .Lplanar_output_38
.Lplanar_output_2:
    clip_sample edx, .Lplanar_output_39, .Lplanar_output_40
.Lplanar_output_3:
    mov byte ptr [edi],al
    mov byte ptr [ebx],dl
    {disp8} mov byte ptr [edi+0x1],ah
    {disp8} mov byte ptr [ebx+0x1],dh
    {load} {disp8} mov eax,Dword ptr [esi+0x4]
    {load} {disp8} mov edx,Dword ptr [ecx+0x4]
    {disp8} mov Dword ptr [esi+0x4],0x0
    {disp8} mov Dword ptr [ecx+0x4],0x0
    clip_sample eax, .Lplanar_output_41, .Lplanar_output_42
.Lplanar_output_4:
    clip_sample edx, .Lplanar_output_43, .Lplanar_output_44
.Lplanar_output_5:
    {disp8} mov byte ptr [edi+0x2],al
    {disp8} mov byte ptr [ebx+0x2],dl
    {disp8} mov byte ptr [edi+0x3],ah
    {disp8} mov byte ptr [ebx+0x3],dh
    {load} {disp8} mov eax,Dword ptr [esi+0x8]
    {load} {disp8} mov edx,Dword ptr [ecx+0x8]
    {disp8} mov Dword ptr [esi+0x8],0x0
    {disp8} mov Dword ptr [ecx+0x8],0x0
    clip_sample eax, .Lplanar_output_45, .Lplanar_output_46
.Lplanar_output_6:
    clip_sample edx, .Lplanar_output_47, .Lplanar_output_48
.Lplanar_output_7:
    {disp8} mov byte ptr [edi+0x4],al
    {disp8} mov byte ptr [ebx+0x4],dl
    {disp8} mov byte ptr [edi+0x5],ah
    {disp8} mov byte ptr [ebx+0x5],dh
    {load} {disp8} mov eax,Dword ptr [esi+0xc]
    {load} {disp8} mov edx,Dword ptr [ecx+0xc]
    {disp8} mov Dword ptr [esi+0xc],0x0
    {disp8} mov Dword ptr [ecx+0xc],0x0
    clip_sample eax, .Lplanar_output_49, .Lplanar_output_50
.Lplanar_output_8:
    clip_sample edx, .Lplanar_output_51, .Lplanar_output_52
.Lplanar_output_9:
    {disp8} mov byte ptr [edi+0x6],al
    {disp8} mov byte ptr [ebx+0x6],dl
    {disp8} mov byte ptr [edi+0x7],ah
    {disp8} mov byte ptr [ebx+0x7],dh
    {load} {disp8} mov eax,Dword ptr [esi+0x10]
    {load} {disp8} mov edx,Dword ptr [ecx+0x10]
    {disp8} mov Dword ptr [esi+0x10],0x0
    {disp8} mov Dword ptr [ecx+0x10],0x0
    clip_sample eax, .Lplanar_output_53, .Lplanar_output_54
.Lplanar_output_10:
    clip_sample edx, .Lplanar_output_55, .Lplanar_output_56
.Lplanar_output_11:
    {disp8} mov byte ptr [edi+0x8],al
    {disp8} mov byte ptr [ebx+0x8],dl
    {disp8} mov byte ptr [edi+0x9],ah
    {disp8} mov byte ptr [ebx+0x9],dh
    {load} {disp8} mov eax,Dword ptr [esi+0x14]
    {load} {disp8} mov edx,Dword ptr [ecx+0x14]
    {disp8} mov Dword ptr [esi+0x14],0x0
    {disp8} mov Dword ptr [ecx+0x14],0x0
    clip_sample eax, .Lplanar_output_57, .Lplanar_output_58
.Lplanar_output_12:
    clip_sample edx, .Lplanar_output_59, .Lplanar_output_60
.Lplanar_output_13:
    {disp8} mov byte ptr [edi+0xa],al
    {disp8} mov byte ptr [ebx+0xa],dl
    {disp8} mov byte ptr [edi+0xb],ah
    {disp8} mov byte ptr [ebx+0xb],dh
    {load} {disp8} mov eax,Dword ptr [esi+0x18]
    {load} {disp8} mov edx,Dword ptr [ecx+0x18]
    {disp8} mov Dword ptr [esi+0x18],0x0
    {disp8} mov Dword ptr [ecx+0x18],0x0
    clip_sample eax, .Lplanar_output_61, .Lplanar_output_62
.Lplanar_output_14:
    clip_sample edx, .Lplanar_output_63, .Lplanar_output_64
.Lplanar_output_15:
    {disp8} mov byte ptr [edi+0xc],al
    {disp8} mov byte ptr [ebx+0xc],dl
    {disp8} mov byte ptr [edi+0xd],ah
    {disp8} mov byte ptr [ebx+0xd],dh
    {load} {disp8} mov eax,Dword ptr [esi+0x1c]
    {load} {disp8} mov edx,Dword ptr [ecx+0x1c]
    {disp8} mov Dword ptr [esi+0x1c],0x0
    {disp8} mov Dword ptr [ecx+0x1c],0x0
    clip_sample eax, .Lplanar_output_65, .Lplanar_output_66
.Lplanar_output_16:
    clip_sample edx, .Lplanar_output_67, .Lplanar_output_68
.Lplanar_output_17:
    {disp8} mov byte ptr [edi+0xe],al
    {disp8} mov byte ptr [ebx+0xe],dl
    {disp8} mov byte ptr [edi+0xf],ah
    {disp8} mov byte ptr [ebx+0xf],dh
    {load} {disp8} mov eax,Dword ptr [esi+0x20]
    {load} {disp8} mov edx,Dword ptr [ecx+0x20]
    {disp8} mov Dword ptr [esi+0x20],0x0
    {disp8} mov Dword ptr [ecx+0x20],0x0
    clip_sample eax, .Lplanar_output_69, .Lplanar_output_70
.Lplanar_output_18:
    clip_sample edx, .Lplanar_output_71, .Lplanar_output_72
.Lplanar_output_19:
    {disp8} mov byte ptr [edi+0x10],al
    {disp8} mov byte ptr [ebx+0x10],dl
    {disp8} mov byte ptr [edi+0x11],ah
    {disp8} mov byte ptr [ebx+0x11],dh
    {load} {disp8} mov eax,Dword ptr [esi+0x24]
    {load} {disp8} mov edx,Dword ptr [ecx+0x24]
    {disp8} mov Dword ptr [esi+0x24],0x0
    {disp8} mov Dword ptr [ecx+0x24],0x0
    clip_sample eax, .Lplanar_output_73, .Lplanar_output_74
.Lplanar_output_20:
    clip_sample edx, .Lplanar_output_75, .Lplanar_output_76
.Lplanar_output_21:
    {disp8} mov byte ptr [edi+0x12],al
    {disp8} mov byte ptr [ebx+0x12],dl
    {disp8} mov byte ptr [edi+0x13],ah
    {disp8} mov byte ptr [ebx+0x13],dh
    {load} {disp8} mov eax,Dword ptr [esi+0x28]
    {load} {disp8} mov edx,Dword ptr [ecx+0x28]
    {disp8} mov Dword ptr [esi+0x28],0x0
    {disp8} mov Dword ptr [ecx+0x28],0x0
    clip_sample eax, .Lplanar_output_77, .Lplanar_output_78
.Lplanar_output_22:
    clip_sample edx, .Lplanar_output_79, .Lplanar_output_80
.Lplanar_output_23:
    {disp8} mov byte ptr [edi+0x14],al
    {disp8} mov byte ptr [ebx+0x14],dl
    {disp8} mov byte ptr [edi+0x15],ah
    {disp8} mov byte ptr [ebx+0x15],dh
    {load} {disp8} mov eax,Dword ptr [esi+0x2c]
    {load} {disp8} mov edx,Dword ptr [ecx+0x2c]
    {disp8} mov Dword ptr [esi+0x2c],0x0
    {disp8} mov Dword ptr [ecx+0x2c],0x0
    clip_sample eax, .Lplanar_output_81, .Lplanar_output_82
.Lplanar_output_24:
    clip_sample edx, .Lplanar_output_83, .Lplanar_output_84
.Lplanar_output_25:
    {disp8} mov byte ptr [edi+0x16],al
    {disp8} mov byte ptr [ebx+0x16],dl
    {disp8} mov byte ptr [edi+0x17],ah
    {disp8} mov byte ptr [ebx+0x17],dh
    {load} {disp8} mov eax,Dword ptr [esi+0x30]
    {load} {disp8} mov edx,Dword ptr [ecx+0x30]
    {disp8} mov Dword ptr [esi+0x30],0x0
    {disp8} mov Dword ptr [ecx+0x30],0x0
    clip_sample eax, .Lplanar_output_85, .Lplanar_output_86
.Lplanar_output_26:
    clip_sample edx, .Lplanar_output_87, .Lplanar_output_88
.Lplanar_output_27:
    {disp8} mov byte ptr [edi+0x18],al
    {disp8} mov byte ptr [ebx+0x18],dl
    {disp8} mov byte ptr [edi+0x19],ah
    {disp8} mov byte ptr [ebx+0x19],dh
    {load} {disp8} mov eax,Dword ptr [esi+0x34]
    {load} {disp8} mov edx,Dword ptr [ecx+0x34]
    {disp8} mov Dword ptr [esi+0x34],0x0
    {disp8} mov Dword ptr [ecx+0x34],0x0
    clip_sample eax, .Lplanar_output_89, .Lplanar_output_90
.Lplanar_output_28:
    clip_sample edx, .Lplanar_output_91, .Lplanar_output_92
.Lplanar_output_29:
    {disp8} mov byte ptr [edi+0x1a],al
    {disp8} mov byte ptr [ebx+0x1a],dl
    {disp8} mov byte ptr [edi+0x1b],ah
    {disp8} mov byte ptr [ebx+0x1b],dh
    {load} {disp8} mov eax,Dword ptr [esi+0x38]
    {load} {disp8} mov edx,Dword ptr [ecx+0x38]
    {disp8} mov Dword ptr [esi+0x38],0x0
    {disp8} mov Dword ptr [ecx+0x38],0x0
    clip_sample eax, .Lplanar_output_93, .Lplanar_output_94
.Lplanar_output_30:
    clip_sample edx, .Lplanar_output_95, .Lplanar_output_96
.Lplanar_output_31:
    {disp8} mov byte ptr [edi+0x1c],al
    {disp8} mov byte ptr [ebx+0x1c],dl
    {disp8} mov byte ptr [edi+0x1d],ah
    {disp8} mov byte ptr [ebx+0x1d],dh
    {load} {disp8} mov eax,Dword ptr [esi+0x3c]
    {load} {disp8} mov edx,Dword ptr [ecx+0x3c]
    {disp8} mov Dword ptr [esi+0x3c],0x0
    {disp8} mov Dword ptr [ecx+0x3c],0x0
    clip_sample eax, .Lplanar_output_97, .Lplanar_output_98
.Lplanar_output_32:
    clip_sample edx, .Lplanar_output_99, .Lplanar_output_100
.Lplanar_output_33:
    {disp8} mov byte ptr [edi+0x1e],al
    {disp8} mov byte ptr [ebx+0x1e],dl
    {disp8} mov byte ptr [edi+0x1f],ah
    {disp8} mov byte ptr [ebx+0x1f],dh
    add edi,0x20
    add ebx,0x20
    add esi,0x40
    add ecx,0x40
    sub ebp,0x10
    {disp32} je .Lrender_done
    {disp32} jmp .Lplanar_output_1
.Lplanar_output_34:
    {load} mov eax,Dword ptr [esi]
    {load} mov edx,Dword ptr [ecx]
    mov Dword ptr [esi],0x0
    mov Dword ptr [ecx],0x0
    clip_sample eax, .Lplanar_output_101, .Lplanar_output_102
.Lplanar_output_35:
    clip_sample edx, .Lplanar_output_103, .Lplanar_output_104
.Lplanar_output_36:
    mov byte ptr [edi],al
    mov byte ptr [ebx],dl
    {disp8} mov byte ptr [edi+0x1],ah
    {disp8} mov byte ptr [ebx+0x1],dh
    add edi,0x2
    add ebx,0x2
    add esi,0x4
    add ecx,0x4
    dec ebp
    jne .Lplanar_output_34
    {disp32} jmp .Lrender_done
.Lplanar_output_37:
    mov eax,0xffff8000
    {disp32} jmp .Lplanar_output_2
.Lplanar_output_38:
    mov eax,0x7fff
    {disp32} jmp .Lplanar_output_2
.Lplanar_output_39:
    mov edx,0xffff8000
    {disp32} jmp .Lplanar_output_3
.Lplanar_output_40:
    mov edx,0x7fff
    {disp32} jmp .Lplanar_output_3
.Lplanar_output_41:
    mov eax,0xffff8000
    {disp32} jmp .Lplanar_output_4
.Lplanar_output_42:
    mov eax,0x7fff
    {disp32} jmp .Lplanar_output_4
.Lplanar_output_43:
    mov edx,0xffff8000
    {disp32} jmp .Lplanar_output_5
.Lplanar_output_44:
    mov edx,0x7fff
    {disp32} jmp .Lplanar_output_5
.Lplanar_output_45:
    mov eax,0xffff8000
    {disp32} jmp .Lplanar_output_6
.Lplanar_output_46:
    mov eax,0x7fff
    {disp32} jmp .Lplanar_output_6
.Lplanar_output_47:
    mov edx,0xffff8000
    {disp32} jmp .Lplanar_output_7
.Lplanar_output_48:
    mov edx,0x7fff
    {disp32} jmp .Lplanar_output_7
.Lplanar_output_49:
    mov eax,0xffff8000
    {disp32} jmp .Lplanar_output_8
.Lplanar_output_50:
    mov eax,0x7fff
    {disp32} jmp .Lplanar_output_8
.Lplanar_output_51:
    mov edx,0xffff8000
    {disp32} jmp .Lplanar_output_9
.Lplanar_output_52:
    mov edx,0x7fff
    {disp32} jmp .Lplanar_output_9
.Lplanar_output_53:
    mov eax,0xffff8000
    {disp32} jmp .Lplanar_output_10
.Lplanar_output_54:
    mov eax,0x7fff
    {disp32} jmp .Lplanar_output_10
.Lplanar_output_55:
    mov edx,0xffff8000
    {disp32} jmp .Lplanar_output_11
.Lplanar_output_56:
    mov edx,0x7fff
    {disp32} jmp .Lplanar_output_11
.Lplanar_output_57:
    mov eax,0xffff8000
    {disp32} jmp .Lplanar_output_12
.Lplanar_output_58:
    mov eax,0x7fff
    {disp32} jmp .Lplanar_output_12
.Lplanar_output_59:
    mov edx,0xffff8000
    {disp32} jmp .Lplanar_output_13
.Lplanar_output_60:
    mov edx,0x7fff
    {disp32} jmp .Lplanar_output_13
.Lplanar_output_61:
    mov eax,0xffff8000
    {disp32} jmp .Lplanar_output_14
.Lplanar_output_62:
    mov eax,0x7fff
    {disp32} jmp .Lplanar_output_14
.Lplanar_output_63:
    mov edx,0xffff8000
    {disp32} jmp .Lplanar_output_15
.Lplanar_output_64:
    mov edx,0x7fff
    {disp32} jmp .Lplanar_output_15
.Lplanar_output_65:
    mov eax,0xffff8000
    {disp32} jmp .Lplanar_output_16
.Lplanar_output_66:
    mov eax,0x7fff
    {disp32} jmp .Lplanar_output_16
.Lplanar_output_67:
    mov edx,0xffff8000
    {disp32} jmp .Lplanar_output_17
.Lplanar_output_68:
    mov edx,0x7fff
    {disp32} jmp .Lplanar_output_17
.Lplanar_output_69:
    mov eax,0xffff8000
    {disp32} jmp .Lplanar_output_18
.Lplanar_output_70:
    mov eax,0x7fff
    {disp32} jmp .Lplanar_output_18
.Lplanar_output_71:
    mov edx,0xffff8000
    {disp32} jmp .Lplanar_output_19
.Lplanar_output_72:
    mov edx,0x7fff
    {disp32} jmp .Lplanar_output_19
.Lplanar_output_73:
    mov eax,0xffff8000
    {disp32} jmp .Lplanar_output_20
.Lplanar_output_74:
    mov eax,0x7fff
    {disp32} jmp .Lplanar_output_20
.Lplanar_output_75:
    mov edx,0xffff8000
    {disp32} jmp .Lplanar_output_21
.Lplanar_output_76:
    mov edx,0x7fff
    {disp32} jmp .Lplanar_output_21
.Lplanar_output_77:
    mov eax,0xffff8000
    {disp32} jmp .Lplanar_output_22
.Lplanar_output_78:
    mov eax,0x7fff
    {disp32} jmp .Lplanar_output_22
.Lplanar_output_79:
    mov edx,0xffff8000
    {disp32} jmp .Lplanar_output_23
.Lplanar_output_80:
    mov edx,0x7fff
    {disp32} jmp .Lplanar_output_23
.Lplanar_output_81:
    mov eax,0xffff8000
    {disp32} jmp .Lplanar_output_24
.Lplanar_output_82:
    mov eax,0x7fff
    {disp32} jmp .Lplanar_output_24
.Lplanar_output_83:
    mov edx,0xffff8000
    {disp32} jmp .Lplanar_output_25
.Lplanar_output_84:
    mov edx,0x7fff
    {disp32} jmp .Lplanar_output_25
.Lplanar_output_85:
    mov eax,0xffff8000
    {disp32} jmp .Lplanar_output_26
.Lplanar_output_86:
    mov eax,0x7fff
    {disp32} jmp .Lplanar_output_26
.Lplanar_output_87:
    mov edx,0xffff8000
    {disp32} jmp .Lplanar_output_27
.Lplanar_output_88:
    mov edx,0x7fff
    {disp32} jmp .Lplanar_output_27
.Lplanar_output_89:
    mov eax,0xffff8000
    {disp32} jmp .Lplanar_output_28
.Lplanar_output_90:
    mov eax,0x7fff
    {disp32} jmp .Lplanar_output_28
.Lplanar_output_91:
    mov edx,0xffff8000
    {disp32} jmp .Lplanar_output_29
.Lplanar_output_92:
    mov edx,0x7fff
    {disp32} jmp .Lplanar_output_29
.Lplanar_output_93:
    mov eax,0xffff8000
    {disp32} jmp .Lplanar_output_30
.Lplanar_output_94:
    mov eax,0x7fff
    {disp32} jmp .Lplanar_output_30
.Lplanar_output_95:
    mov edx,0xffff8000
    {disp32} jmp .Lplanar_output_31
.Lplanar_output_96:
    mov edx,0x7fff
    {disp32} jmp .Lplanar_output_31
.Lplanar_output_97:
    mov eax,0xffff8000
    {disp32} jmp .Lplanar_output_32
.Lplanar_output_98:
    mov eax,0x7fff
    {disp32} jmp .Lplanar_output_32
.Lplanar_output_99:
    mov edx,0xffff8000
    {disp32} jmp .Lplanar_output_33
.Lplanar_output_100:
    mov edx,0x7fff
    {disp32} jmp .Lplanar_output_33
.Lplanar_output_101:
    mov eax,0xffff8000
    {disp32} jmp .Lplanar_output_35
.Lplanar_output_102:
    mov eax,0x7fff
    {disp32} jmp .Lplanar_output_35
.Lplanar_output_103:
    mov edx,0xffff8000
    {disp32} jmp .Lplanar_output_36
.Lplanar_output_104:
    mov edx,0x7fff
    {disp32} jmp .Lplanar_output_36
.Lrender_done:
    popa
    ret
.size render_software_mixer_, .-render_software_mixer_
