; fill_span.asm - performance-critical part of the renderer (x86-64, NASM, System V ABI)
;
;   void fb_fill_span(uint32_t *dst /*rdi*/, uint32_t color /*esi*/, size_t n /*rdx*/);
;
; Every rectangle, gradient row and circle scanline of the game goes through
; this function. Strategy:
;   1. write single pixels until dst is 16-byte aligned,
;   2. write 4 pixels (16 bytes) per iteration with an aligned SSE2 store,
;   3. write the remaining 0..3 pixels one by one.

default rel
bits 64

section .text
%ifidn __OUTPUT_FORMAT__, elf64
global fb_fill_span:function
%else
global fb_fill_span           ; macOS: build with --prefix _ (see Makefile)
%endif

fb_fill_span:
    test    rdx, rdx
    jz      .done
    movd    xmm0, esi              ; xmm0 = color
    pshufd  xmm0, xmm0, 0          ; broadcast to 4 lanes

.head:                             ; (1) align to 16 bytes
    test    rdi, 15
    jz      .body
    mov     [rdi], esi
    add     rdi, 4
    dec     rdx
    jz      .done
    jmp     .head

.body:                             ; (2) 4 pixels per iteration
    mov     rcx, rdx
    shr     rcx, 2
    jz      .tail
.loop:
    movdqa  [rdi], xmm0
    add     rdi, 16
    dec     rcx
    jnz     .loop

.tail:                             ; (3) leftover pixels
    and     rdx, 3
    jz      .done
.tail_loop:
    mov     [rdi], esi
    add     rdi, 4
    dec     rdx
    jnz     .tail_loop

.done:
    ret

%ifidn __OUTPUT_FORMAT__, elf64
section .note.GNU-stack noalloc noexec nowrite progbits
%endif
