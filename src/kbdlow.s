.intel_syntax noprefix
.text

.macro consume_key name, pending
    .globl \name
    .type \name, @function
\name:
    cli
    # Preserve the original register-register direction bit.
    {load} xor eax, eax
    mov al, byte ptr [\pending]
    mov byte ptr [\pending], 0
    sti
    ret
    .size \name, .-\name
.endm

.ifdef ASCII
    consume_key get_buffered_ascii_code_, _pending_ascii_code
.else
    consume_key get_buffered_scan_code_, _pending_scan_code
.endif

.section .note.GNU-stack,"",@progbits
