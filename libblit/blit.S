#include "pico.h"
#include "hardware/regs/addressmap.h"
#include "hardware/regs/sio.h"

#define FB_WORD_SIZE 32

.syntax unified
.cpu    cortex-m33
.thumb

.macro decl_func_x name
.section .scratch_x.\name, "ax"
.global \name
.type \name,%function
.thumb_func
\name:
.endm

.macro decl_func_y name
.section .scratch_y.\name, "ax"
.global \name
.type \name,%function
.thumb_func
\name:
.endm

#define decl_func decl_func_x

// r0: *FB
// r1: x
// r2: y
// r3: w

// [sp, #36]: h
// [sp, #40]: colour

decl_func fb_draw_rectangle_a
    push {r4, r5, r6, r7, r8, r9, r10, r11, lr}

    ldrh r4, [r0, #24] // FB.words_per_line - 1024 / FB_WORD_SIZE(32) = 32
    lsl r4, #2         // FB.words_per_line * 4 = bytes_per_line
    mul r4, r4, r2     // multiply with number of lines (y)

    // r2 - is free
    bic r2, r1, #(FB_WORD_SIZE - 1)
    add r4, r4, r2, lsr #3
    // r4 - fb_ptr

    and r5, r1, #(FB_WORD_SIZE - 1)
    // r5 - fb_bit

    add r7, r1, r3
    and r7, r7, #(FB_WORD_SIZE - 1)
    // r7 - fb_last_bit (temporary)

    mov r8, #1
    lsl r8, r5
    sub r8, r8, #1
    // r8 - first_fb_mask = ((1 << (fb_bit)) - 1)

    mov r10, #1
    lsl r10, r7
    sub r10, r10, #1
    // r11 - not r10 - last_fb_mask_not = ((1 << fb_last_bit) - 1)

    mvn r9, r10
    // r9 - last_fb_mask

    // r0 - FB
    // r1 - free
    // r2 - free
    // r3 - w

    // r4 - fb_ptr
    // r5 - fb_bit

    // r6 - free
    // r7 - free

    // r8 - first_fb_mask = ((1 << (fb_bit)) - 1)
    // r9 - last_fb_mask = ~ last_fb_mask_not (ahead - look down)

    add r1, r5, r3
    cmp r1, #FB_WORD_SIZE
    bne .skip1_1

    mov r9, r8

    b .skip1_end

.skip1_1:
    cmp r5, #0
    bne .skip1_end
    cmp r3, #FB_WORD_SIZE
    bge .skip1_end

    mov r8, r9
.skip1_end:

    // we will reuse r3 last two bits for tests bits

    cmp r5, #0
    bne .skip2_1
    cmp r3, #FB_WORD_SIZE
    bne .skip2_1

    mov r1, #1
    orr r3, r1, r3, lsl #2

    b .skip2_end
.skip2_1:
    add r2, r5, r3
    cmp r2, #FB_WORD_SIZE
    bge .skip2_2

    mov r1, #2
    orr r3, r1, r3, lsl #2

    b .skip2_end
.skip2_2:
    lsl r3, #2
.skip2_end:

    // r0 - FB
    // r1 - free
    // r2 - free
    // r3 - width << 2 plus:
    //   1 if fb_bit == 0 && width == FB_WORD_SIZE
    //   2 if fb_bit + width < FB_WORD_SIZE
    //   0 otherwise

    // r4 - fb_ptr
    // r5 - fb_bit

    // r6 - bp = 0; bp < FB.bit_planes; bp++
    // r7 - i = 0; i < height; i++

    // r8 - first_fb_mask = ((1 << (fb_bit)) - 1)
    // r9 - last_fb_mask = ~ last_fb_mask_not (ahead - look down)
    // r10 - free
    // r11 - words_per_line - bytes per line
    // r12 - blit_byte

    ldrh r11, [r0, #24]
    lsl r11, #2

    // [sp, #36] - h
    // [sp, #40] - colour

    mov r6, #0
    // r6 - bp
.for1:
    push {r0}

    mov r1, r6, lsl #2
    ldr r0, [r0, r1]    // uint32_t *fb = FB.bp[bp]

    // r0 - *fb
    add r0, r0, r4

    mov r7, #0
    // r7 - i = 0; i < height; i++
.for2:

    ldr r12, [sp, #44]  // colour + #40 + 4 for push {r0}

    ands r12, r12, #1
    beq .skip3
    mov r12, 0xffffffff
.skip3:
    // r12 - blit_byte
    // r11 - bytes per line

    tst r3, #1
    beq .skip_mode_2

    str r12, [r0]
    add r0, r0, r11

    b .skip_mode_end

.skip_mode_2:

    tst r3, #2
    beq .skip_mode_3

    // r1 = fb[fb_ptr] & (first_fb_mask | last_fb_mask))
    ldr r1, [r0]
    orr r2, r8, r9
    and r1, r1, r2

    // r2 = blit_byte & (first_fb_mask_not & last_fb_mask_not)
    bic r2, r12, r8
    bic r2, r2, r9

    // r1 = r1 | r2
    orr r1, r1, r2
    str r1, [r0]
    add r0, r0, r11
    b .skip_mode_end
.skip_mode_3:

    push {r0}
    // blit_byte & first_fb_mask_not
    bic r2, r12, r8
    ldr r1, [r0]
    and r1, r1, r8
    orr r1, r1, r2
    str r1, [r0], #4

    mov r10, r3, lsr #2
    sub r10, #FB_WORD_SIZE
    add r10, r5
    // r10 - reminding bits = width - (FB_WORD_SIZE - fb_bit)

.while:
    cmp r10, #FB_WORD_SIZE
    blt .while_end
    str r12, [r0], #4
    sub r10, #FB_WORD_SIZE
    b .while
.while_end:

    cmp r10, #0
    ble  .skip4
    ldr r1, [r0]
    bic r2, r12, r9
    and r1, r1, r9
    orr r1, r1, r2
    str r1, [r0], #4

.skip4:
    pop {r0}
    add r0, r0, r11
.skip_mode_end:


.for2_end:
    add r7, r7, #1
    ldr r1, [sp, #40] // height (#36 + push {r0} = 40)
    cmp r7, r1
    blt .for2

.for1_end:

    ldr r1, [sp, #44]  // colour (#40 + push {r0} = 44)
    lsr r1, #1
    str r1, [sp, #44]

    pop {r0} // r0 - FB again

    ldrh r1, [r0, #30] // FB.bit_planes
    add r6, r6, #1
    cmp r6, r1
    blt .for1

.end:
    pop {r4, r5, r6, r7, r8, r9, r10, r11, pc}
