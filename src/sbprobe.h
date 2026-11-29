#ifndef SBPROBE_H
#define SBPROBE_H

unsigned char probe_sb_reset(unsigned short base);
unsigned short probe_sb_version(unsigned short base);

#pragma aux probe_sb_reset = \
    "mov edx,esi" \
    "add dl,6" \
    "mov al,1" \
    "out dx,al" \
    "in al,dx" \
    "in al,dx" \
    "in al,dx" \
    "in al,dx" \
    "in al,dx" \
    "in al,dx" \
    "in al,dx" \
    "in al,dx" \
    "xor al,al" \
    "out dx,al" \
    "mov ebx,128" \
    "reset_retry:" \
    "mov edx,esi" \
    "add dl,14" \
    "mov ecx,1024" \
    "reset_wait:" \
    "in al,dx" \
    "or al,al" \
    "js short reset_read" \
    "loop reset_wait" \
    "stc" \
    "jmp short reset_status" \
    "reset_read:" \
    "mov edx,esi" \
    "add dl,10" \
    "in al,dx" \
    "clc" \
    "reset_status:" \
    "jnb short reset_ready" \
    "dec ebx" \
    "jz short reset_fail" \
    "jmp short reset_retry" \
    "reset_ready:" \
    "mov eax,1" \
    "jmp short reset_done" \
    "reset_fail:" \
    "xor eax,eax" \
    "reset_done:" \
    parm [esi] value [al] modify [eax ebx ecx edx];

#pragma aux probe_sb_version = \
    "mov edx,esi" \
    "add dl,12" \
    "mov ecx,65536" \
    "version_write_wait:" \
    "dec ecx" \
    "jz short version_fail" \
    "in al,dx" \
    "or al,al" \
    "js short version_write_wait" \
    "mov al,225" \
    "out dx,al" \
    "xor eax,eax" \
    "mov edx,esi" \
    "add dl,14" \
    "mov ecx,1024" \
    "version_major_wait:" \
    "dec ecx" \
    "jz short version_fail" \
    "in al,dx" \
    "or al,al" \
    "jns short version_major_wait" \
    "mov edx,esi" \
    "add dl,10" \
    "in al,dx" \
    "mov ah,al" \
    "mov edx,esi" \
    "add dl,14" \
    "mov ecx,1024" \
    "version_minor_wait:" \
    "dec ecx" \
    "jz short version_fail" \
    "in al,dx" \
    "or al,al" \
    "jns short version_minor_wait" \
    "mov edx,esi" \
    "add dl,10" \
    "in al,dx" \
    "jmp short version_done" \
    "version_fail:" \
    "xor eax,eax" \
    "version_done:" \
    parm [esi] value [ax] modify [eax ecx edx];

#endif
