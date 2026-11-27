/*
 * STM32F030C8T6 最小寄存器定义（Cortex-M0）
 * 不依赖 CMSIS / HAL。仅定义本工程用到的外设。
 * 注意：F0 的 GPIO 挂在 AHB 总线（基址 0x48000000），
 *       与 F1 的 GPIO（APB2，0x40010800）完全不同。
 */
#ifndef STM32F0_REGS_H
#define STM32F0_REGS_H

#include <stdint.h>

#define __IO volatile

/* ---------------- RCC (0x40021000) ---------------- */
typedef struct {
    __IO uint32_t CR;        /* 0x00 */
    __IO uint32_t CFGR;      /* 0x04 */
    __IO uint32_t CIR;       /* 0x08 */
    __IO uint32_t APB2RSTR;  /* 0x0C */
    __IO uint32_t APB1RSTR;  /* 0x10 */
    __IO uint32_t AHBENR;    /* 0x14 */
    __IO uint32_t APB2ENR;   /* 0x18 */
    __IO uint32_t APB1ENR;   /* 0x1C */
    __IO uint32_t BDCR;      /* 0x20 */
    __IO uint32_t CSR;       /* 0x24 */
} RCC_TypeDef;

#define RCC_BASE        0x40021000UL
#define RCC             ((RCC_TypeDef *)RCC_BASE)

/* RCC_CR */
#define RCC_CR_HSION           (1UL << 0)
#define RCC_CR_HSIRDY          (1UL << 1)
#define RCC_CR_HSEON           (1UL << 16)
#define RCC_CR_HSERDY          (1UL << 17)
#define RCC_CR_PLLON           (1UL << 24)
#define RCC_CR_PLLRDY          (1UL << 25)

/* RCC_CFGR */
#define RCC_CFGR_SW            (3UL << 0)
#define RCC_CFGR_SW_HSI        (0UL << 0)
#define RCC_CFGR_SW_HSE        (1UL << 0)
#define RCC_CFGR_SW_PLL        (2UL << 0)
#define RCC_CFGR_SWS           (3UL << 2)
#define RCC_CFGR_SWS_HSI       (0UL << 2)
#define RCC_CFGR_HPRE          (0xFUL << 4)
#define RCC_CFGR_HPRE_DIV1     (0x0UL << 4)
#define RCC_CFGR_PPRE1         (7UL << 8)
#define RCC_CFGR_PPRE1_DIV1    (0x0UL << 8)
#define RCC_CFGR_PPRE2         (7UL << 11)
#define RCC_CFGR_PPRE2_DIV1    (0x0UL << 11)

/* RCC_AHBENR — F0 的 GPIO 在 AHB */
#define RCC_AHBENR_GPIOAEN     (1UL << 17)
#define RCC_AHBENR_GPIOBEN     (1UL << 18)
#define RCC_AHBENR_GPIOCEN     (1UL << 19)
#define RCC_AHBENR_GPIODEN     (1UL << 20)
#define RCC_AHBENR_GPIOFEN     (1UL << 22)

/* RCC_APB1ENR */
#define RCC_APB1ENR_TIM2EN     (1UL << 0)
#define RCC_APB1ENR_TIM3EN     (1UL << 1)
#define RCC_APB1ENR_TIM6EN     (1UL << 4)
#define RCC_APB1ENR_TIM14EN    (1UL << 8)

/* ---------------- GPIO (0x48000000 + port) ---------------- */
typedef struct {
    __IO uint32_t MODER;     /* 0x00 */
    __IO uint32_t OTYPER;    /* 0x04 */
    __IO uint32_t OSPEEDR;   /* 0x08 */
    __IO uint32_t PUPDR;     /* 0x0C */
    __IO uint32_t IDR;       /* 0x10 */
    __IO uint32_t ODR;       /* 0x14 */
    __IO uint32_t BSRR;      /* 0x18 */
    __IO uint32_t LCKR;      /* 0x1C */
    __IO uint32_t AFR[2];    /* 0x20 / 0x24 */
    __IO uint32_t BRR;       /* 0x28 */
} GPIO_TypeDef;

#define GPIOA_BASE      0x48000000UL
#define GPIOB_BASE      0x48000400UL
#define GPIOC_BASE      0x48000800UL
#define GPIOA           ((GPIO_TypeDef *)GPIOA_BASE)
#define GPIOB           ((GPIO_TypeDef *)GPIOB_BASE)
#define GPIOC           ((GPIO_TypeDef *)GPIOC_BASE)

/* MODER: 00=输入, 01=输出, 10=复用, 11=模拟 */
#define GPIO_MODER_OUT  0x1UL
/* OTYPER: 0=推挽, 1=开漏 */
#define GPIO_OTYPE_OD   0x1UL

#define GPIO_PIN_0      (1UL << 0)
#define GPIO_PIN_1      (1UL << 1)
#define GPIO_PIN_2      (1UL << 2)
#define GPIO_PIN_3      (1UL << 3)
#define GPIO_PIN_13     (1UL << 13)

/* ---------------- TIM2 (0x40000000) ---------------- */
typedef struct {
    __IO uint32_t CR1;       /* 0x00 */
    __IO uint32_t CR2;       /* 0x04 */
    __IO uint32_t SMCR;      /* 0x08 */
    __IO uint32_t DIER;      /* 0x0C */
    __IO uint32_t SR;        /* 0x10 */
    __IO uint32_t EGR;       /* 0x14 */
    __IO uint32_t CCMR1;     /* 0x18 */
    __IO uint32_t CCMR2;     /* 0x1C */
    __IO uint32_t CCER;      /* 0x20 */
    __IO uint32_t CNT;       /* 0x24 */
    __IO uint32_t PSC;       /* 0x28 */
    __IO uint32_t ARR;       /* 0x2C */
    __IO uint32_t RCR;       /* 0x30 */
    __IO uint32_t CCR1;      /* 0x34 */
    __IO uint32_t CCR2;      /* 0x38 */
    __IO uint32_t CCR3;      /* 0x3C */
    __IO uint32_t CCR4;      /* 0x40 */
    __IO uint32_t BDTR;      /* 0x44 */
    __IO uint32_t DCR;       /* 0x48 */
    __IO uint32_t DMAR;      /* 0x4C */
    __IO uint32_t OR;        /* 0x50 */
} TIM_TypeDef;

#define TIM2_BASE       0x40000000UL
#define TIM2            ((TIM_TypeDef *)TIM2_BASE)

/* TIM3 (0x40000400)：16 位定时器，作 1kHz 自由运行毫秒时基（无中断）。
 * 供 DFPlayer 状态机读取；不占 SysTick、不改启动文件、不抢占 bit-bang。 */
#define TIM3_BASE       0x40000400UL
#define TIM3            ((TIM_TypeDef *)TIM3_BASE)

/* TIM14 (0x40001C00)：16 位定时器，用于软件模拟 UART 的精确 bit 延时。
 * TIM14 寄存器布局与 TIM_TypeDef 一致（CCMR2/RCR 等位保留不用）。 */
#define TIM14_BASE      0x40001C00UL
#define TIM14           ((TIM_TypeDef *)TIM14_BASE)

#define TIM_CR1_CEN     (1UL << 0)
#define TIM_EGR_UG      (1UL << 0)

/* ---------------- USART2 (0x40004400) — 仅用 TX ---------------- */
typedef struct {
    __IO uint32_t CR1;       /* 0x00 */
    __IO uint32_t CR2;       /* 0x04 */
    __IO uint32_t CR3;       /* 0x08 */
    __IO uint32_t BRR;       /* 0x0C */
    __IO uint32_t GTPR;      /* 0x10 */
    __IO uint32_t RTOR;      /* 0x14 */
    __IO uint32_t RQR;       /* 0x18 */
    __IO uint32_t ISR;       /* 0x1C */
    __IO uint32_t ICR;       /* 0x20 */
    __IO uint32_t RDR;       /* 0x24 */
    __IO uint32_t TDR;       /* 0x28 */
} USART_TypeDef;

#define USART2_BASE     0x40004400UL
#define USART2          ((USART_TypeDef *)USART2_BASE)

#define USART_CR1_UE     (1UL << 13)   /* USART enable */
#define USART_CR1_TE     (1UL << 3)    /* Transmitter enable */
#define USART_ISR_TXE    (1UL << 7)    /* TX data register empty */

#define RCC_APB1ENR_USART2EN  (1UL << 17)

/* GPIOA AFR[0]: PA2 的复用功能字段在 bits[11:8]。
 *
 * 关键：STM32F030x8（含 F030C8T6，64KB Flash / 8KB SRAM）的
 * PA2 USART2_TX 在 AF6，不是 AF1。数据手册 Table 12 脚注原文：
 *   AF1 = USART1_TX (available on x4/x6 devices only)
 *   AF6 = USART2_TX (available on x8 devices only)
 * 配成 AF1 会让 TX 脚无外设驱动、呈高阻，串口完全不输出。 */
#define GPIO_AF_USART2_TX_PA2  6UL
#define GPIO_AFR_PA2_SHIFT     8UL

#endif /* STM32F0_REGS_H */
