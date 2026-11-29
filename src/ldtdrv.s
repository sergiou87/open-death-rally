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
    function allocate_ldt_selector_
    push ecx
    xor eax, eax
    mov cx, 1
    int 0x31
    jc .Lallocate_failed
    pop ecx
    ret
.Lallocate_failed:
    pop ecx
    push 8
    call driver_fatal_error_
    add esp, 4
    finish allocate_ldt_selector_
.elseif OPERATION == 1 || OPERATION == 2
    .if OPERATION == 1
        function set_ldt_base_
    .else
        function set_ldt_limit_
    .endif
    push eax
    push ecx
    push edx
    .if OPERATION == 2
        cmp ebx, 0x100000
        jbe .Llimit_ready
        or bx, 0xfff
.Llimit_ready:
    .endif
    mov dx, bx
    shr ebx, 16
    mov cx, bx
    mov bx, ax
    .if OPERATION == 1
        mov ax, 7
    .else
        mov ax, 8
    .endif
    int 0x31
    jc .Lset_failed
    pop edx
    pop ecx
    pop eax
    ret
.Lset_failed:
    pop edx
    pop ecx
    pop eax
    .if OPERATION == 1
        push 10
    .else
        push 11
    .endif
    call driver_fatal_error_
    add esp, 4
    .if OPERATION == 1
        finish set_ldt_base_
    .else
        finish set_ldt_limit_
    .endif
.elseif OPERATION == 3
    function free_ldt_selector_
    push eax
    push ebx
    or ax, ax
    jz .Lfree_done
    mov bx, ax
    mov ax, 1
    int 0x31
    jc .Lfree_failed
.Lfree_done:
    pop ebx
    pop eax
    ret
.Lfree_failed:
    pop ebx
    pop eax
    push 9
    call driver_fatal_error_
    add esp, 4
    finish free_ldt_selector_
.endif

.section .note.GNU-stack,"",@progbits
