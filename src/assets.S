#ifdef __APPLE__
.section __TEXT,__const
.globl _bw_assets
.balign 16
_bw_assets:
#else
.section .rodata
.global bw_assets
.hidden bw_assets
.balign 16
bw_assets:
#endif
.incbin "build/assets.bin"
#ifndef __APPLE__
.section .note.GNU-stack,"",%progbits
#endif
