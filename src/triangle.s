.intel_syntax noprefix
.text

.set _triangle_edge_a, _triangle_workspace + 400 * 4
.set _triangle_edge_b, _triangle_workspace + 1400 * 4
.set _triangle_shade_a, _triangle_workspace + 2400 * 4
.set _triangle_shade_b, _triangle_workspace + 3400 * 4
.set _triangle_x, _triangle_workspace + 4000 * 4
.set _triangle_y, _triangle_workspace + 4003 * 4
.set _triangle_shade, _triangle_workspace + 4006 * 4
.set _triangle_fill, _triangle_workspace + 4009 * 4
.set _triangle_scanline, _triangle_workspace + 4010 * 4

.ifndef TRIANGLE
    .set TRIANGLE, 0
.endif

# Preserve the original four-byte slots after relaxed conditional branches.
.macro padded_jump instruction, target
    \instruction \target
    .rept 4
        nop
    .endr
.endm

.macro clear_scratch
    {load} xor ebx, ebx
    {load} xor edi, edi
    {load} xor eax, eax
    {load} xor ecx, ecx
    {load} xor edx, edx
.endm

.macro edge values, first, last, table, inclusive=0
    mov ecx, dword ptr [\values + \first * 4]
    mov eax, dword ptr [\values + \last * 4]
    {load} sub eax, ecx
    shl eax, 16
    cdq
    mov ebx, dword ptr [_triangle_y + \last * 4]
    mov edi, dword ptr [_triangle_y + \first * 4]
    {load} sub ebx, edi
    padded_jump jz, .Ledge_done\@
    idiv ebx
    shl ecx, 16
    add ecx, 0x8000
    shl edi, 2
.Ledge_loop\@:
    mov dword ptr [\table + edi], ecx
    add edi, 4
    {load} add ecx, eax
    dec ebx
    .if \inclusive
        jns .Ledge_loop\@
    .else
        jnz .Ledge_loop\@
    .endif
.Ledge_done\@:
.endm

.if TRIANGLE == 0
    .globl "_draw_solid_triangle@28"
    .type "_draw_solid_triangle@28", @function
"_draw_solid_triangle@28":
.elseif TRIANGLE == 1
    .globl "_draw_shaded_triangle@36"
    .type "_draw_shaded_triangle@36", @function
"_draw_shaded_triangle@36":
.else
    .globl "_draw_shadow_triangle@28"
    .type "_draw_shadow_triangle@28", @function
"_draw_shadow_triangle@28":
.endif
    push ebp
    push edi
    {load} mov ebp, esp
    .if TRIANGLE == 1
        .set last_y, 40
        .set middle_y, 28
        .set sum_y, 84
    .else
        .set last_y, 32
        .set middle_y, 24
        .set sum_y, 72
        mov eax, dword ptr [ebp + 12]
        mov dword ptr [_triangle_fill], eax
    .endif
    mov edi, last_y
    mov eax, dword ptr [ebp + edi]
    cmp eax, dword ptr [ebp + middle_y]
    padded_jump jl, .Ltop_middle
    mov edi, middle_y
.Ltop_middle:
    mov eax, dword ptr [ebp + edi]
    cmp eax, dword ptr [ebp + 16]
    padded_jump jl, .Lbottom
    mov edi, 16
.Lbottom:
    mov esi, last_y
    mov eax, dword ptr [ebp + esi]
    cmp eax, dword ptr [ebp + middle_y]
    padded_jump jge, .Lbottom_middle
    mov esi, middle_y
.Lbottom_middle:
    mov eax, dword ptr [ebp + esi]
    cmp eax, dword ptr [ebp + 16]
    padded_jump jge, .Lvertices
    mov esi, 16
.Lvertices:
    mov eax, dword ptr [ebp + edi + 4]
    mov dword ptr [_triangle_x], eax
    mov eax, dword ptr [ebp + edi]
    mov dword ptr [_triangle_y], eax
    .if TRIANGLE == 1
        mov eax, dword ptr [ebp + edi - 4]
        mov dword ptr [_triangle_shade], eax
    .endif
    mov eax, dword ptr [ebp + esi + 4]
    mov dword ptr [_triangle_x + 4], eax
    mov eax, dword ptr [ebp + esi]
    mov dword ptr [_triangle_y + 4], eax
    .if TRIANGLE == 1
        mov eax, dword ptr [ebp + esi - 4]
        mov dword ptr [_triangle_shade + 4], eax
    .endif
    mov eax, sum_y
    {load} sub eax, esi
    {load} sub eax, edi
    {load} mov esi, eax
    mov eax, dword ptr [ebp + esi + 4]
    mov dword ptr [_triangle_x + 8], eax
    mov eax, dword ptr [ebp + esi]
    mov dword ptr [_triangle_y + 8], eax
    .if TRIANGLE == 1
        mov eax, dword ptr [ebp + esi - 4]
        mov dword ptr [_triangle_shade + 8], eax
    .endif

    clear_scratch
    edge _triangle_x, 0, 2, _triangle_edge_a
    edge _triangle_x, 2, 1, _triangle_edge_a
    edge _triangle_x, 0, 1, _triangle_edge_b
    .if TRIANGLE == 1
        edge _triangle_shade, 0, 2, _triangle_shade_a, 1
        edge _triangle_shade, 2, 1, _triangle_shade_a, 1
        edge _triangle_shade, 0, 1, _triangle_shade_b, 1
    .endif
    clear_scratch
    cmp dword ptr [_triangle_y], 0
    padded_jump jge, .Lclip_bottom
    mov dword ptr [_triangle_y], 0
    cmp dword ptr [_triangle_y + 4], 0
    padded_jump jg, .Lclip_bottom
    mov dword ptr [_triangle_y + 4], 0
    jmp .Ldone
.Lclip_bottom:
    cmp dword ptr [_triangle_y + 4], 200
    padded_jump jle, .Lscanlines
    mov dword ptr [_triangle_y + 4], 200
    cmp dword ptr [_triangle_y], 200
    padded_jump jl, .Lscanlines
    mov dword ptr [_triangle_y], 200
    jmp .Ldone
.Lscanlines:
    mov eax, dword ptr [_triangle_y]
    cmp eax, dword ptr [_triangle_y + 4]
    jz .Ldone
    shl eax, 9
    add eax, dword ptr [_race_frame_buffer]
    add eax, 96
    mov dword ptr [_triangle_scanline], eax
    .if TRIANGLE == 1
        mov ebx, dword ptr [_triangle_y]
        add ebx, dword ptr [_triangle_y + 4]
        shr ebx, 1
        shl ebx, 2
        mov ecx, dword ptr [_triangle_edge_b + ebx]
        sub ecx, dword ptr [_triangle_edge_a + ebx]
        sar ecx, 16
        mov eax, 0
        padded_jump jz, .Lgradient
        mov eax, dword ptr [_triangle_shade_b + ebx]
        sub eax, dword ptr [_triangle_shade_a + ebx]
        cdq
        idiv ecx
.Lgradient:
        {load} mov ebx, eax
    .endif
    shl dword ptr [_triangle_y + 4], 2
    mov esi, dword ptr [_triangle_y]
    shl esi, 2
.Lrow:
    .if TRIANGLE == 1
        mov edx, dword ptr [_triangle_shade_a + esi]
    .endif
    mov edi, dword ptr [_triangle_edge_a + esi]
    mov ecx, dword ptr [_triangle_edge_b + esi]
    {load} cmp ecx, edi
    padded_jump jge, .Lordered
    xchg ecx, edi
    .if TRIANGLE == 1
        mov edx, dword ptr [_triangle_shade_b + esi]
    .endif
.Lordered:
    sar edi, 16
    sar ecx, 16
    .if TRIANGLE != 1
        .if TRIANGLE == 0
            .set right_limit, 320
        .else
            .set right_limit, 319
        .endif
        cmp edi, 0
        padded_jump jg, .Lclip_right
        mov edi, 0
.Lclip_right:
        cmp ecx, 0
        padded_jump jle, .Lnext_row
        cmp ecx, right_limit
        padded_jump jle, .Lclip_left
        mov ecx, right_limit
.Lclip_left:
        cmp edi, right_limit
        padded_jump jg, .Lnext_row
    .endif
    {load} sub ecx, edi
    padded_jump jz, .Lnext_row
    .if TRIANGLE == 0
        mov eax, dword ptr [_triangle_fill]
        {load} mov ah, al
        shl eax, 16
        or eax, dword ptr [_triangle_fill]
        {load} mov ah, al
        add edi, dword ptr [_triangle_scanline]
        shr ecx, 1
        padded_jump jz, .Lodd_pixel
        rep
        stosw
.Lodd_pixel:
        {load} adc ecx, ecx
        rep stosb
    .elseif TRIANGLE == 1
        # This original gradient path performs no horizontal clipping.
        add edi, dword ptr [_triangle_scanline]
.Lpixel:
        {load} mov eax, edx
        shr eax, 16
        stosb
        {load} add edx, ebx
        dec ecx
        jnz .Lpixel
    .else
        add edi, dword ptr [_triangle_scanline]
        {load} xor eax, eax
        mov ebx, dword ptr [_triangle_fill]
.Lpixel:
        mov al, byte ptr [edi]
        mov al, byte ptr [ebx + eax]
        mov byte ptr [edi], al
        inc edi
        dec ecx
        jnz .Lpixel
    .endif
.Lnext_row:
    add dword ptr [_triangle_scanline], 512
    add esi, 4
    cmp esi, dword ptr [_triangle_y + 4]
    jl .Lrow
.Ldone:
    pop edi
    pop ebp
.if TRIANGLE == 0
    ret 28
    .size "_draw_solid_triangle@28", .-"_draw_solid_triangle@28"
.elseif TRIANGLE == 1
    ret 36
    .size "_draw_shaded_triangle@36", .-"_draw_shaded_triangle@36"
.else
    ret 28
    .size "_draw_shadow_triangle@28", .-"_draw_shadow_triangle@28"
.endif

.section .note.GNU-stack,"",@progbits
