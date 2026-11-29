# Original stack-call BPK LZW drivers and their native branch padding.
.intel_syntax noprefix
.text

.macro bpk_read_code shift, ready
    mov eax,[_bpk_bit_offset]
    {load} add eax,dword ptr [_bpk_code_width]
    xchg dword ptr [_bpk_bit_offset],eax
    mov ecx,0x8
    {load} xor edx,edx
    div ecx
    {load} add eax,dword ptr [_bpk_input]
    {load} mov esi,eax
    lods ax,word ptr [esi]
    {load} mov bx,ax
    lods al,byte ptr [esi]
    {load} mov ecx,edx
    jcxz \ready
\shift:
    shr al,1
    rcr bx,1
    loop \shift
\ready:
    {load} mov ax,bx
    {load} xor ebx,ebx
    {load} mov ebx,dword ptr [_bpk_code_width]
    sub ebx,0x9
    shl ebx,1
    {load} {disp32} and ax,word ptr [ebx+_bpk_code_masks]
.endm

.macro bpk_dictionary_entry source
    {load} mov bx,word ptr [\source]
    {load} mov cx,bx
    {load} xor ebx,ebx
    {load} mov bx,cx
    shl bx,1
    {load} add bx,cx
    add ebx,offset _bpk_dictionary
.endm

.globl "_bpk_decode@8"
.type "_bpk_decode@8", @function
"_bpk_decode@8":
    push ebp
    {load} mov ebp,esp
    pusha
    {load} {disp8} mov eax,dword ptr [ebp+0xc]
    mov [_bpk_input],eax
    {load} {disp8} mov eax,dword ptr [ebp+0x8]
    mov [_bpk_output],eax
    {load} xor eax,eax
    mov [_bpk_bit_offset],eax
    mov [_bpk_stack_depth],eax
    mov [_bpk_output_count],eax
    mov dword ptr [_bpk_code_width],0x9
    mov word ptr [_bpk_code_limit],0x200
    mov word ptr [_bpk_next_code],0x102
.Lfull_next:
    bpk_read_code .Lfull_shift, .Lfull_code_ready
    cmp ax,0x100
    {disp32} je .Lfull_finish
    cmp ax,0x101
    {disp32} jne .Lfull_expand
    mov dword ptr [_bpk_code_width],0x9
    mov word ptr [_bpk_code_limit],0x200
    mov word ptr [_bpk_next_code],0x102
    bpk_read_code .Lfull_clear_shift, .Lfull_clear_ready
    mov [_bpk_walk_code],ax
    mov [_bpk_previous_code],ax
    mov [_bpk_first_character],al
    mov [_bpk_previous_character],al
    {load} mov edi,dword ptr [_bpk_output_count]
    {load} add edi,dword ptr [_bpk_output]
    ror al,0x3
    mov byte ptr [edi],al
    inc dword ptr [_bpk_output_count]
    {disp32} jmp .Lfull_next
.Lfull_expand:
    mov [_bpk_walk_code],ax
    mov [_bpk_input_code],ax
    {load} cmp ax,word ptr [_bpk_next_code]
    jl .Lfull_walk
    nop
    nop
    nop
    nop
    mov ax,[_bpk_previous_code]
    mov [_bpk_walk_code],ax
    mov al,[_bpk_previous_character]
    push eax
    inc dword ptr [_bpk_stack_depth]
.Lfull_walk:
    cmp word ptr [_bpk_walk_code],0xff
    jle .Lfull_first
    nop
    nop
    nop
    nop
    bpk_dictionary_entry _bpk_walk_code
    {load} {disp8} mov al,byte ptr [ebx+0x2]
    push eax
    inc dword ptr [_bpk_stack_depth]
    {load} mov ax,word ptr [ebx]
    mov [_bpk_walk_code],ax
    jmp .Lfull_walk
.Lfull_first:
    mov ax,[_bpk_walk_code]
    mov [_bpk_previous_character],al
    mov [_bpk_first_character],al
    push eax
    inc dword ptr [_bpk_stack_depth]
    {load} mov ecx,dword ptr [_bpk_stack_depth]
    jcxz .Lfull_add_entry
.Lfull_write:
    pop eax
    {load} mov edi,dword ptr [_bpk_output_count]
    {load} add edi,dword ptr [_bpk_output]
    ror al,0x3
    mov byte ptr [edi],al
    inc dword ptr [_bpk_output_count]
    loop .Lfull_write
.Lfull_add_entry:
    mov dword ptr [_bpk_stack_depth],ecx
    bpk_dictionary_entry _bpk_next_code
    mov al,[_bpk_first_character]
    {disp8} mov byte ptr [ebx+0x2],al
    mov ax,[_bpk_previous_code]
    mov word ptr [ebx],ax
    inc word ptr [_bpk_next_code]
    mov ax,[_bpk_input_code]
    mov [_bpk_previous_code],ax
    {load} mov bx,word ptr [_bpk_next_code]
    {load} cmp bx,word ptr [_bpk_code_limit]
    jl .Lfull_continue
    nop
    nop
    nop
    nop
    cmp dword ptr [_bpk_code_width],0xc
    je .Lfull_continue
    nop
    nop
    nop
    nop
    inc dword ptr [_bpk_code_width]
    shl word ptr [_bpk_code_limit],1
.Lfull_continue:
    {disp32} jmp .Lfull_next
.Lfull_finish:
    {load} mov ecx,dword ptr [_bpk_stack_depth]
    jcxz .Lfull_restore
.Lfull_pop:
    pop eax
    loop .Lfull_pop
.Lfull_restore:
    popa
    pop ebp
    ret 0x8
.size "_bpk_decode@8", .-"_bpk_decode@8"

.globl "_bpk_decode_slice@16"
.type "_bpk_decode_slice@16", @function
"_bpk_decode_slice@16":
    push ebp
    {load} mov ebp,esp
    pusha
    {load} {disp8} mov eax,dword ptr [ebp+0x14]
    mov [_bpk_input],eax
    {load} {disp8} mov eax,dword ptr [ebp+0x10]
    mov [_bpk_output],eax
    {load} {disp8} mov eax,dword ptr [ebp+0xc]
    mov [_bpk_skip_count],eax
    {load} {disp8} mov eax,dword ptr [ebp+0x8]
    mov [_bpk_output_limit],eax
    {load} xor eax,eax
    mov [_bpk_bit_offset],eax
    mov [_bpk_stack_depth],eax
    mov [_bpk_output_count],eax
    mov [_bpk_decoded_count],eax
    mov [_bpk_slice_finished],al
    mov dword ptr [_bpk_code_width],0x9
    mov word ptr [_bpk_code_limit],0x200
    mov word ptr [_bpk_next_code],0x102
.Lslice_next:
    bpk_read_code .Lslice_shift, .Lslice_code_ready
    cmp ax,0x100
    {disp32} je .Lslice_finish
    cmp byte ptr [_bpk_slice_finished],0x0
    {disp32} jne .Lslice_finish
    cmp ax,0x101
    {disp32} jne .Lslice_expand
    mov dword ptr [_bpk_code_width],0x9
    mov word ptr [_bpk_code_limit],0x200
    mov word ptr [_bpk_next_code],0x102
    bpk_read_code .Lslice_clear_shift, .Lslice_clear_ready
    mov [_bpk_walk_code],ax
    mov [_bpk_previous_code],ax
    mov [_bpk_first_character],al
    mov [_bpk_previous_character],al
    {load} mov edi,dword ptr [_bpk_decoded_count]
    {load} cmp edi,dword ptr [_bpk_skip_count]
    jl .Lslice_advance_first
    nop
    nop
    nop
    nop
    {load} mov edi,dword ptr [_bpk_output_count]
    cmp dword ptr [_bpk_output_limit],0x0
    je .Lslice_write_first
    nop
    nop
    nop
    nop
    {load} cmp edi,dword ptr [_bpk_output_limit]
    jne .Lslice_write_first
    nop
    nop
    nop
    nop
    mov byte ptr [_bpk_slice_finished],0x1
    jmp .Lslice_advance_first
    nop
    nop
    nop
.Lslice_write_first:
    {load} add edi,dword ptr [_bpk_output]
    ror al,0x3
    mov byte ptr [edi],al
    inc dword ptr [_bpk_output_count]
.Lslice_advance_first:
    inc dword ptr [_bpk_decoded_count]
    {disp32} jmp .Lslice_next
.Lslice_expand:
    mov [_bpk_walk_code],ax
    mov [_bpk_input_code],ax
    {load} cmp ax,word ptr [_bpk_next_code]
    jl .Lslice_walk
    nop
    nop
    nop
    nop
    mov ax,[_bpk_previous_code]
    mov [_bpk_walk_code],ax
    mov al,[_bpk_previous_character]
    push eax
    inc dword ptr [_bpk_stack_depth]
.Lslice_walk:
    cmp word ptr [_bpk_walk_code],0xff
    jle .Lslice_first
    nop
    nop
    nop
    nop
    bpk_dictionary_entry _bpk_walk_code
    {load} {disp8} mov al,byte ptr [ebx+0x2]
    push eax
    inc dword ptr [_bpk_stack_depth]
    {load} mov ax,word ptr [ebx]
    mov [_bpk_walk_code],ax
    jmp .Lslice_walk
.Lslice_first:
    mov ax,[_bpk_walk_code]
    mov [_bpk_previous_character],al
    mov [_bpk_first_character],al
    push eax
    inc dword ptr [_bpk_stack_depth]
    {load} mov ecx,dword ptr [_bpk_stack_depth]
    jcxz .Lslice_add_entry
.Lslice_pop_write:
    pop eax
    {load} mov edi,dword ptr [_bpk_decoded_count]
    {load} cmp edi,dword ptr [_bpk_skip_count]
    jl .Lslice_advance
    nop
    nop
    nop
    nop
    {load} mov edi,dword ptr [_bpk_output_count]
    cmp dword ptr [_bpk_output_limit],0x0
    je .Lslice_write_byte
    nop
    nop
    nop
    nop
    {load} cmp edi,dword ptr [_bpk_output_limit]
    jne .Lslice_write_byte
    nop
    nop
    nop
    nop
    mov byte ptr [_bpk_slice_finished],0x1
    jmp .Lslice_advance
    nop
    nop
    nop
.Lslice_write_byte:
    {load} add edi,dword ptr [_bpk_output]
    ror al,0x3
    mov byte ptr [edi],al
    inc dword ptr [_bpk_output_count]
.Lslice_advance:
    inc dword ptr [_bpk_decoded_count]
    loop .Lslice_pop_write
.Lslice_add_entry:
    mov dword ptr [_bpk_stack_depth],ecx
    bpk_dictionary_entry _bpk_next_code
    mov al,[_bpk_first_character]
    {disp8} mov byte ptr [ebx+0x2],al
    mov ax,[_bpk_previous_code]
    mov word ptr [ebx],ax
    inc word ptr [_bpk_next_code]
    mov ax,[_bpk_input_code]
    mov [_bpk_previous_code],ax
    {load} mov bx,word ptr [_bpk_next_code]
    {load} cmp bx,word ptr [_bpk_code_limit]
    jl .Lslice_continue
    nop
    nop
    nop
    nop
    cmp dword ptr [_bpk_code_width],0xc
    je .Lslice_continue
    nop
    nop
    nop
    nop
    inc dword ptr [_bpk_code_width]
    shl word ptr [_bpk_code_limit],1
.Lslice_continue:
    {disp32} jmp .Lslice_next
.Lslice_finish:
    {load} mov ecx,dword ptr [_bpk_stack_depth]
    jcxz .Lslice_restore
.Lslice_pop:
    pop eax
    loop .Lslice_pop
.Lslice_restore:
    popa
    pop ebp
    ret 0x10
.size "_bpk_decode_slice@16", .-"_bpk_decode_slice@16"

# Original unused out-of-line forms of the inlined decoder primitives.
.Lunused_read_code:
    bpk_read_code .Lunused_shift, .Lunused_ready
    ret
.Lunused_write_slice:
    {load} mov edi,dword ptr [_bpk_decoded_count]
    {load} cmp edi,dword ptr [_bpk_skip_count]
    jl .Lunused_slice_advance
    nop
    nop
    nop
    nop
    {load} mov edi,dword ptr [_bpk_output_count]
    cmp dword ptr [_bpk_output_limit],0x0
    je .Lunused_slice_write
    nop
    nop
    nop
    nop
    {load} cmp edi,dword ptr [_bpk_output_limit]
    {disp32} je .Lslice_finish
.Lunused_slice_write:
    {load} add edi,dword ptr [_bpk_output]
    ror al,0x3
    mov byte ptr [edi],al
    inc dword ptr [_bpk_output_count]
.Lunused_slice_advance:
    inc dword ptr [_bpk_decoded_count]
    ret
.Lunused_write_byte:
    {load} mov edi,dword ptr [_bpk_output_count]
    {load} add edi,dword ptr [_bpk_output]
    ror al,0x3
    mov byte ptr [edi],al
    inc dword ptr [_bpk_output_count]
    ret
.Lunused_add_entry:
    bpk_dictionary_entry _bpk_next_code
    mov al,[_bpk_first_character]
    {disp8} mov byte ptr [ebx+0x2],al
    mov ax,[_bpk_previous_code]
    mov word ptr [ebx],ax
    inc word ptr [_bpk_next_code]
    ret
.Lunused_entry_address:
    {load} mov cx,bx
    {load} xor ebx,ebx
    {load} mov bx,cx
    shl bx,1
    {load} add bx,cx
    add ebx,offset _bpk_dictionary
    ret
.section .note.GNU-stack,"",@progbits
