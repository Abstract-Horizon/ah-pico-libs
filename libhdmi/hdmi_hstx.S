#include "pico.h"
#include "hardware/regs/addressmap.h"
#include "hardware/regs/sio.h"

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

// r0: Output line buffer (word-aligned)
// r1: screen
// r2: 32-bit words offset
// r3: bit offset (0-31)

decl_func encode_3bp
    push {r4, r5, r6, r7, r8, r9, r10, r11, lr}

    mov r14, r3        // r14 = bit offset (0-31)

                       // r1 = screen
    ldr r5, [r1, #36]  // r5 = hdmi_defs
    ldrh r6, [r5, #8]  // r6 = h_active_pixels
    lsl r6, r6, #1     // r6 = r6 * 2

    add ip, r0, r6     // ip - address after last element in output line buffer
    mov r6, r2         // r6 offset
    lsl r6, #2         // r6 = r6 * 4

    ldr r2, [r1, #8]
    ldr r3, [r1, #12]
    ldr r4, [r1, #16]

    ldr r1, [r1, #32]  // r1 palette

    add r2, r2, r6     // add byte offset to bit plane 1
    add r3, r3, r6     // add byte offset to bit plane 2
    add r4, r4, r6     // add byte offset to bit plane 3

    cmp r14, #0
    ble 4f

1:
    ldr r5, [r2], #4
    ldr r6, [r3], #4
    ldr r7, [r4], #4

    movs r9, #32
2:
    movs r10, #0
    lsrs r7, r7, #1
    adcs r10, r10
    lsrs r6, r6, #1
    adcs r10, r10
    lsrs r5, r5, #1
    adcs r10, r10

    subs r14, r14, #1
    itt lt
    ldrhlt r10, [r1, r10, lsl #1]
    strhlt r10, [r0], #2

    subs r9, r9, #1
    bne 2b

    cmp r0, ip
    bge 3f

// this is simple optimisation where bit offset is not there any more
4:
    ldr r5, [r2], #4
    ldr r6, [r3], #4
    ldr r7, [r4], #4

    movs r9, #16
5:
    movs r10, #0
    lsrs r7, r7, #1
    adcs r10, r10
    lsrs r6, r6, #1
    adcs r10, r10
    lsrs r5, r5, #1
    adcs r10, r10
    ldrh r10, [r1, r10, lsl #1]

    movs r11, #0
    lsrs r7, r7, #1
    adcs r11, r11
    lsrs r6, r6, #1
    adcs r11, r11
    lsrs r5, r5, #1
    adcs r11, r11
    ldrh r11, [r1, r11, lsl #1]

    orr r10, r10, r11, lsl #16

    str r10, [r0], #4

    subs r9, r9, #1
    bne 5b

    cmp r0, ip
    blt 4b

3:
    pop {r4, r5, r6, r7, r8, r9, r10, r11, pc}



// r0: Output line buffer (word-aligned)
// r1: screen
// r2: 32-bit words offset
// r3: bit offset (0-31)

decl_func encode_4bp
    push {r4, r5, r6, r7, r8, r9, r10, r11, lr}

    mov r14, r3        // r14 = bit offset (0-31)

                       // r1 = screen
    ldr r5, [r1, #36]  // r5 = hdmi_defs
    ldrh r6, [r5, #8]  // r6 = h_active_pixels
    lsl r6, r6, #1     // r6 = r6 * 2

    add ip, r0, r6     // ip - address after last element in output line buffer
    mov r6, r2         // r6 offset
    lsl r6, #2         // r6 = r6 * 4

    ldr r2, [r1, #8]
    ldr r3, [r1, #12]
    ldr r4, [r1, #16]
    ldr r5, [r1, #20]

                       // r0 destination buffer
    ldr r1, [r1, #32]  // r1 palette
                       // r2 bitplane 1
                       // r3 bitplane 2
                       // r4 bitplane 3
                       // r5 bitplane 4

                       // r6 bitplane 1 word
                       // r7 bitplane 2 word
                       // r8 bitplane 3 word
                       // r9 bitplane 4 word

                       // r10 output lower 16bit word
                       // r11 output higher 16bit word

    add r2, r2, r6     // add byte offset to bit plane 1
    add r3, r3, r6     // add byte offset to bit plane 2
    add r4, r4, r6     // add byte offset to bit plane 3
    add r5, r5, r6     // add byte offset to bit plane 3

    cmp r14, #0
    ble 4f

1:
    ldr r6, [r2], #4
    ldr r7, [r3], #4
    ldr r8, [r4], #4
    ldr r9, [r5], #4

    movs r11, #32     // only one word is used so we can use r11
2:
    movs r10, #0
    lsrs r9, r9, #1
    adcs r10, r10
    lsrs r8, r8, #1
    adcs r10, r10
    lsrs r7, r7, #1
    adcs r10, r10
    lsrs r6, r6, #1
    adcs r10, r10

    subs r14, r14, #1
    itt lt
    ldrhlt r10, [r1, r10, lsl #1]
    strhlt r10, [r0], #2

    subs r11, r11, #1
    bne 2b

    cmp r0, ip
    bge 3f

// this is simple optimisation where bit offset is not there any more
4:
    ldr r6, [r2], #4
    ldr r7, [r3], #4
    ldr r8, [r4], #4
    ldr r9, [r5], #4

    push {r5}
    movs r5, #16
5:
    movs r10, #0
    lsrs r9, r9, #1
    adcs r10, r10
    lsrs r8, r8, #1
    adcs r10, r10
    lsrs r7, r7, #1
    adcs r10, r10
    lsrs r6, r6, #1
    adcs r10, r10
    ldrh r10, [r1, r10, lsl #1]

    movs r11, #0
    lsrs r9, r9, #1
    adcs r11, r11
    lsrs r8, r8, #1
    adcs r11, r11
    lsrs r7, r7, #1
    adcs r11, r11
    lsrs r6, r6, #1
    adcs r11, r11
    ldrh r11, [r1, r11, lsl #1]

    orr r10, r10, r11, lsl #16

    str r10, [r0], #4

    subs r5, r5, #1
    bne 5b

    pop {r5}

    cmp r0, ip
    blt 4b

3:
    pop {r4, r5, r6, r7, r8, r9, r10, r11, pc}



// r0: Output line buffer (word-aligned)
// r1: screen
// r2: 32-bit words offset
// r3: bit offset (0-31)

decl_func encode_2bp
    push {r4, r5, r6, r7, r8, r9, r10, r11, lr}

    mov r14, r3

                       // r1 = screen
    ldr r5, [r1, #36]  // r5 = hdmi_defs
    ldrh r6, [r5, #8]  // r6 = h_active_pixels
    lsl r6, r6, #1     // r6 = r6 * 2

    add ip, r0, r6     // ip - address after last element in output line buffer
    mov r6, r2         // r6 offset
    lsl r6, #2         // r6 = r6 * 4

    ldr r2, [r1, #8]
    ldr r3, [r1, #12]

    ldr r1, [r1, #32]  // r1 palette

    add r2, r2, r6     // add byte offset to bit plane 1
    add r3, r3, r6     // add byte offset to bit plane 2

 .align 2
 1:
    ldmia  r2!, {r4}
    ldmia  r3!, {r5}

    mov r9, #32
 encode_2bp_loop:
    mov r10, #0
    bfi r10, r5, #0, #1
    lsl r10, #1
    bfi r10, r4, #0, #1
    lsl r10, #1

    ldrh r10, [r1, r10]
    strh r10, [r0], #2

    cmp r0, ip
    bge encode_3bp_end

    lsr r5, #1
    lsr r6, #1

    subs r9, r9, #1
    bne encode_2bp_loop

    cmp r0, ip
    blt 1b
encode_2bp_end:
    pop {r4, r5, r6, r7, r8, r9, r10, r11, pc}


// r0: Output line buffer (word-aligned)
// r1: sprite line
// r2: palette

decl_func encode_sprite_3bp
    push {r4, r5, r6, lr}

    ldmia  r1, {r4, r5, r6}

    movs r1, #32
 1:
    movs r3, #0
    lsrs r6, r6, #1
    adcs r3, r3, r3
    lsrs r5, r5, #1
    adcs r3, r3, r3
    lsrs r4, r4, #1
    adcs r3, r3, r3

    cmp r3, #0
    itte ne
    ldrhne r3, [r2, r3, lsl #1]
    strhne r3, [r0], #2
    addeq r0, r0, #2

    subs r1, #1
    bne 1b

    pop {r4, r5, r6, pc}

// r0: Output line buffer (word-aligned)
// r1: sprite line
// r2: palette

decl_func encode_sprite_4bp
    push {r4, r5, r6, r7, lr}

    ldmia  r1, {r4, r5, r6, r7}

    movs r1, #32
 1:
    movs r3, #0
    lsrs r7, r7, #1
    adcs r3, r3, r3
    lsrs r6, r6, #1
    adcs r3, r3, r3
    lsrs r5, r5, #1
    adcs r3, r3, r3
    lsrs r4, r4, #1
    adcs r3, r3, r3

    cmp r3, #0
    itte ne
    ldrhne r3, [r2, r3, lsl #1]
    strhne r3, [r0], #2
    addeq r0, r0, #2

    subs r1, #1
    bne 1b

    pop {r4, r5, r6, r7, pc}
