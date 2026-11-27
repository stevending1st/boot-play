/*
 * 最小 Cortex-M0 启动文件 - STM32F030C8T6 (64KB Flash / 8KB RAM)
 * 不依赖 CMSIS / HAL；仅完成栈初始化、.data 复制、.bss 清零后跳转 main。
 * Cortex-M0 只有 NMI / HardFault / SVCall / PendSV / SysTick 五个系统异常，
 * 向量表比 M3 短，此处按 F0 规范书写。
 */

    .syntax unified
    .cpu cortex-m0
    .thumb

    .global Reset_Handler
    .global Default_Handler
    .global g_pfnVectors

    .section .isr_vector, "a", %progbits
    .type g_pfnVectors, %object
    .size g_pfnVectors, .-g_pfnVectors

g_pfnVectors:
    .word _estack
    .word Reset_Handler
    .word Default_Handler       /* NMI */
    .word Default_Handler       /* HardFault */
    .word 0                     /* 保留 */
    .word 0                     /* 保留 */
    .word 0                     /* 保留 */
    .word 0                     /* 保留 */
    .word 0                     /* 保留 */
    .word 0                     /* 保留 */
    .word 0                     /* 保留 */
    .word Default_Handler       /* SVCall */
    .word 0                     /* 保留 */
    .word 0                     /* 保留 */
    .word Default_Handler       /* PendSV */
    .word Default_Handler       /* SysTick */

    /* F030 外部中断最多约 28~32 个，多写不影响（地址落在 Flash 内） */
    .rept 32
    .word Default_Handler
    .endr

    .section .text.Reset_Handler
    .weak Reset_Handler
    .type Reset_Handler, %function
Reset_Handler:
    ldr   r0, =_estack
    mov   sp, r0

    /* 复制 .data 从 Flash(LMA) 到 RAM(VMA) */
    ldr   r0, =_sidata
    ldr   r1, =_sdata
    ldr   r2, =_edata
copy_data_loop:
    cmp   r1, r2
    bhs   zero_bss_start
    ldr   r3, [r0]
    adds  r0, r0, #4
    str   r3, [r1]
    adds  r1, r1, #4
    b     copy_data_loop

zero_bss_start:
    /* 清零 .bss */
    ldr   r1, =_sbss
    ldr   r2, =_ebss
    movs  r3, #0
zero_bss_loop:
    cmp   r1, r2
    bhs   call_main
    str   r3, [r1]
    adds  r1, r1, #4
    b     zero_bss_loop

call_main:
    bl    main
    b     .

    .size Reset_Handler, .-Reset_Handler

    .section .text.Default_Handler, "a", %progbits
    .type Default_Handler, %function
Default_Handler:
    b     .
    .size Default_Handler, .-Default_Handler
