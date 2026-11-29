.intel_syntax noprefix
.text

.macro function name
    .globl \name
    .type \name, @function
\name:
.endm
.macro finish name
    .size \name, .-\name
.endm

.ifndef OPERATION
    .set OPERATION, 0
.endif

.if OPERATION == 0
    function compact_driver_cleanups_
    pushad
    mov esi, offset _driver_cleanup_callbacks
    mov edi, esi
.Lscan:
    cmp esi, offset _driver_cleanup_callbacks + 256
    jz .Lzero
    mov eax, dword ptr [esi]
    add esi, 4
    or eax, eax
    jz .Lscan
    mov dword ptr [edi], eax
    add edi, 4
    jmp .Lscan
.Lzero:
    cmp edi, offset _driver_cleanup_callbacks + 256
    jz .Lcompact_done
    mov dword ptr [edi], 0
    add edi, 4
    jmp .Lzero
.Lcompact_done:
    popad
    ret
    finish compact_driver_cleanups_
.elseif OPERATION == 1 || OPERATION == 2
    .if OPERATION == 1
        function register_driver_cleanup_
    .else
        function unregister_driver_cleanup_
    .endif
    pushad
    mov edi, offset _driver_cleanup_callbacks
.Lfind:
    cmp dword ptr [edi], 0
    .if OPERATION == 1
        jz .Linsert
        cmp dword ptr [edi], eax
        jz .Lupdate
    .else
        jz .Lupdate
        cmp dword ptr [edi], eax
        jz .Lremove
    .endif
    add edi, 4
    jmp .Lfind
    .if OPERATION == 1
.Linsert:
        mov dword ptr [edi], eax
    .else
.Lremove:
        mov dword ptr [edi], 0
    .endif
.Lupdate:
    call compact_driver_cleanups_
    popad
    ret
    .if OPERATION == 1
        finish register_driver_cleanup_
    .else
        finish unregister_driver_cleanup_
    .endif
.elseif OPERATION == 3
    function run_driver_cleanups_
    pushad
    mov edi, offset _driver_cleanup_callbacks + 256
.Lnext:
    cmp edi, offset _driver_cleanup_callbacks
    jz .Lrun_done
    sub edi, 4
    cmp dword ptr [edi], 0
    jz .Lnext
    push edi
    call dword ptr [edi]
    pop edi
    mov dword ptr [edi], 0
    jmp .Lnext
.Lrun_done:
    popad
    ret
    finish run_driver_cleanups_
.endif

.section .note.GNU-stack,"",@progbits
