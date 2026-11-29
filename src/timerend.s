.intel_syntax noprefix
.text
.globl shutdown_tick_timer_
.type shutdown_tick_timer_, @function
shutdown_tick_timer_:
    pushad
    mov eax, offset shutdown_tick_timer_
    call unregister_driver_cleanup_
    call disable_network_timer_
    call disable_timer_1_
    call restore_timer_vectors_
    mov al, 0x36
    out 0x43, al
    xor al, al
    out 0x40, al
    out 0x40, al
    popad
    ret
.size shutdown_tick_timer_, .-shutdown_tick_timer_
.section .note.GNU-stack,"",@progbits
