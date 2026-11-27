/*
 * 锂电池供电自动音频播放装置 - STM32F030C8T6 裸机程序（Cortex-M0）
 *
 * ============ 第 33 版：上电先长按 IO1 降音量，再开始循环播放 ============
 *
 * 【为什么改】用户要求：模块音量默认偏大，希望在播放之前先用 IO1 长按
 *   把音量调低。用户资料 + 通用资料一致：IO1 短接=播放当前曲目，
 *   IO1 长按=音量减。本版在首次播放前插入"长按降音量"阶段。
 *
 * 【可调参数 —— 觉得音量大/小只改这三个数】
 *   IO1_VOL_DOWN_TIMES : 开机长按降音量的次数（默认 3，越大音量越低）
 *   IO1_VOL_HOLD_MS    : 每次长按持续时间（默认 1500ms）
 *   IO1_VOL_GAP_MS     : 两次长按之间的松开间隔（默认 300ms）
 *   模块每档音量对应的时长各厂家不同，这三个数是起始经验值；
 *   实测后告诉我要加大还是减小次数，改完重新编译即可。
 *
 * 【保持第32版的两条核心原则不变】
 *   1. 发送前 BUSY 门控：全程序"拉低 PA2"的指令只有一处，在 CHECK_BUSY 内。
 *      新增的长按发送也复用这个门控，没有增加第二个发送点。
 *   2. PA0 KEY 保活：第24版逐字保留，1s低/1s高，一个字节未改。
 *
 * 【完整流程】
 *   上电 3s 等读卡 -> [长按 IO1 降音量 ×3 次] -> 短按 IO1 开始播放
 *   -> BUSY 低(播放中)不动 -> BUSY 高持续 800ms(播完) -> 再短按 -> 无限循环
 *
 * 【IO1 状态机】（全部用 (uint16_t)(now-last) >= delay，跨回绕安全）
 *   WAIT_START   : 上电 3s 延时，等 DFPlayer 读完 TF 卡
 *   CHECK_BUSY   : ★唯一发送门控★ BUSY 高(空闲)才拉低 IO1；低(播放中)等待
 *   VOL_DOWN     : 长按 IO1 1500ms（音量减），到点释放
 *   VOL_GAP      : 松开 300ms，未达次数则再次门控长按，达到则转短按播放
 *   PRESS        : 短按 IO1 200ms 后释放（触发播放当前曲目）
 *   GRACE        : 宽限期，等 BUSY 变低(播放开始)；超时未播回门控重发
 *   PLAYING      : BUSY 持续低 = 播放中，不做任何动作
 *   STOP_CONFIRM : BUSY 变高，持续 800ms 确认真的停了 -> 回门控重播
 *
 * 【定时器分工】无中断、无 SysTick：
 *   TIM2 @1kHz -> KEY 翻转的 millis()（16 位）
 *   TIM3 @1kHz -> IO1 状态机的 millis16()（16 位）
 *
 * 【GPIO】
 *   PA0 (OUT) 推挽     -> IP5306 KEY，1s低/1s高（保活）
 *   PA1       开漏高阻 -> 不使用
 *   PA2 (OUT) 开漏     -> DFPlayer IO1，拉低=按下，释放=高阻
 *   PA3 (IN)  上拉     <- DFPlayer BUSY，低=播放中，高=空闲
 *
 * 编译：-O0，不使用串口/AF/PWM，不产生中断。
 */

#include "stm32f0_regs.h"

/* ---------------- KEY 保活（第24版逐字保留，勿改） ---------------- */
#define TIM_TICK_HZ    1000UL
#define TICKS_PER_MS   1UL            /* 1kHz 下 1 个计数即 1ms */
#define HALF_PERIOD_MS 1000UL         /* 1s低 / 1s高 */

/* ---------------- IO1 + BUSY 循环播放参数 ---------------- */
#define IO1_START_DELAY_MS    3000UL  /* 上电首次触发延时（等 DFPlayer 读卡） */

/* ★音量预置参数：觉得声音大小不对，只改这里★ */
#define IO1_VOL_DOWN_TIMES       3UL  /* 开机长按降音量次数（默认3，加大=更安静） */
#define IO1_VOL_HOLD_MS       1500UL  /* 每次长按的持续时间 */
#define IO1_VOL_GAP_MS         300UL  /* 两次长按之间的松开间隔 */

#define IO1_PRESS_MS           200UL  /* 短按 IO1 的拉低时长 */
#define IO1_GRACE_MS          2500UL  /* 触发后宽限期：等 BUSY 变低的最长等待 */
#define IO1_STOP_CONFIRM_MS    800UL  /* BUSY 持续高超过此值 = 播放结束，需重播 */

/* IO1 状态 */
#define IO1_ST_WAIT_START  0U
#define IO1_ST_CHECK_BUSY  1U   /* 唯一发送门控：BUSY 空闲才发，播放中等待 */
#define IO1_ST_VOL_DOWN    2U   /* 长按 IO1 -> 音量减 */
#define IO1_ST_VOL_GAP     3U   /* 长按之间的松开间隔 / 次数判断 */
#define IO1_ST_PRESS       4U   /* 短按 IO1 -> 播放当前曲目 */
#define IO1_ST_GRACE       5U
#define IO1_ST_PLAYING     6U
#define IO1_ST_STOP_CFM    7U

/* ---------------- 时钟（8MHz HSI） ---------------- */
static void clock_init(void)
{
    uint32_t timeout = 0UL;
    RCC->CR |= RCC_CR_HSION;
    while (!(RCC->CR & RCC_CR_HSIRDY) && (timeout++ < 1000000UL)) {
    }
    RCC->CFGR &= ~(RCC_CFGR_SW | RCC_CFGR_HPRE | RCC_CFGR_PPRE1 | RCC_CFGR_PPRE2);
    RCC->CFGR |= RCC_CFGR_SW_HSI | RCC_CFGR_HPRE_DIV1 |
                 RCC_CFGR_PPRE1_DIV1 | RCC_CFGR_PPRE2_DIV1;
}

/* ---------------- TIM2：1kHz，KEY 毫秒时基（第24版逐字保留） ---------------- */
static void timebase_init(void)
{
    RCC->APB1ENR |= RCC_APB1ENR_TIM2EN;
    TIM2->CR1  = 0UL;
    TIM2->PSC  = (uint16_t)((8000000UL / TIM_TICK_HZ) - 1UL);  /* 7999 */
    TIM2->ARR  = 0xFFFFUL;       /* F030 定时器均为 16 位，1kHz 下 65.536s 回绕 */
    TIM2->CNT  = 0UL;
    TIM2->EGR  = TIM_EGR_UG;
    TIM2->CR1  = TIM_CR1_CEN;
}

/* KEY 用毫秒时间戳（TIM2 @1kHz，每 1 计数 = 1ms） */
static uint16_t millis(void)
{
    return (uint16_t)TIM2->CNT;
}

/* ---------------- TIM3：1kHz，IO1 状态机时基（无中断） ---------------- */
static void tim3_init(void)
{
    RCC->APB1ENR |= RCC_APB1ENR_TIM3EN;
    TIM3->CR1  = 0UL;
    TIM3->PSC  = 7999UL;                   /* 8MHz/8000 = 1kHz */
    TIM3->ARR  = 0xFFFFUL;                 /* 65.536s 回绕 */
    TIM3->CNT  = 0UL;
    TIM3->EGR  = TIM_EGR_UG;
    TIM3->CR1  = TIM_CR1_CEN;
}

static uint16_t millis16(void)
{
    return (uint16_t)TIM3->CNT;
}

/* ---------------- GPIO ---------------- */
static void gpio_init(void)
{
    RCC->AHBENR |= RCC_AHBENR_GPIOAEN;

    /* PA0：推挽输出，初始拉低（第24版逐字保留） */
    GPIOA->MODER   &= ~(3UL << 0);
    GPIOA->MODER   |= (GPIO_MODER_OUT << 0);
    GPIOA->OTYPER  &= ~GPIO_PIN_0;
    GPIOA->OSPEEDR &= ~(3UL << 0);
    GPIOA->PUPDR   &= ~(3UL << 0);
    GPIOA->BRR     = GPIO_PIN_0;

    /* PA1：开漏高阻（不使用） */
    GPIOA->MODER   &= ~(3UL << 2);
    GPIOA->MODER   |= (GPIO_MODER_OUT << 2);
    GPIOA->OTYPER  |= GPIO_PIN_1;
    GPIOA->ODR     |= GPIO_PIN_1;

    /* PA2 -> DFPlayer IO1：开漏输出，初始释放（高阻）
     *   BRR 写 1  -> 强拉低（按下）
     *   BSRR 写 1 -> 高阻释放（松开） */
    GPIOA->MODER   &= ~(3UL << 4);
    GPIOA->MODER   |= (GPIO_MODER_OUT << 4);
    GPIOA->OTYPER  |= GPIO_PIN_2;          /* 开漏：模拟按键的核心 */
    GPIOA->OSPEEDR &= ~(3UL << 4);
    GPIOA->PUPDR   &= ~(3UL << 4);
    GPIOA->BSRR    = GPIO_PIN_2;           /* 初始释放 = 高阻 */

    /* PA3 <- DFPlayer BUSY：输入 + 上拉，低=播放中，高=空闲 */
    GPIOA->MODER   &= ~(3UL << 6);         /* 00 = 输入 */
    GPIOA->PUPDR   &= ~(3UL << 6);
    GPIOA->PUPDR   |= (1UL << 6);           /* 01 = 上拉 */
    GPIOA->OTYPER  &= ~GPIO_PIN_3;
}

/* BUSY 播放判据：低电平=播放中 */
static uint8_t busy_playing(void)
{
    return ((GPIOA->IDR & GPIO_PIN_3) == 0U) ? 1U : 0U;
}

/* ---------------- 主程序 ---------------- */
int main(void)
{
    uint16_t flip_ms;          /* KEY：上次翻转时刻（TIM2 毫秒，16 位回绕安全） */
    uint8_t  level_high;       /* KEY：显式状态，不读 IDR */

    uint8_t  io1_state;        /* IO1 状态机 */
    uint8_t  io1_next;         /* 门控发送后进入的状态（VOL_DOWN 或 PRESS） */
    uint8_t  vol_down_count;   /* 已执行的长按降音量次数 */
    uint16_t io1_ms;           /* IO1 状态机通用时间戳 */

    clock_init();
    timebase_init();           /* TIM2：KEY */
    tim3_init();               /* TIM3：IO1 状态机 */
    gpio_init();               /* PA0 KEY / PA2 IO1 / PA3 BUSY */

    /* KEY 初始化（第24版逐字保留） */
    level_high = 0U;
    flip_ms = millis();

    /* IO1 初始化 */
    io1_state      = IO1_ST_WAIT_START;
    io1_next       = IO1_ST_VOL_DOWN;  /* 首次发送是"长按降音量" */
    vol_down_count = 0U;
    io1_ms         = millis16();

    while (1) {
        /* ===== KEY 保活：第24版逐字保留，主循环最前，不受 IO1 影响 ===== */
        {
            uint16_t now = millis();
            if ((uint16_t)(now - flip_ms) >= HALF_PERIOD_MS) {
                if (level_high) {
                    GPIOA->BRR = GPIO_PIN_0;     /* 高 -> 低 */
                    level_high = 0U;
                } else {
                    GPIOA->BSRR = GPIO_PIN_0;    /* 低 -> 高 */
                    level_high = 1U;
                }
                flip_ms = now;
            }
        }

        /* ===== IO1 + BUSY 循环播放状态机 ===== */
        {
            uint16_t t = millis16();

            switch (io1_state) {
            case IO1_ST_WAIT_START:
                /* 上电延时，等 DFPlayer 读完 TF 卡；到点后先过 BUSY 门控 */
                if ((uint16_t)(t - io1_ms) >= IO1_START_DELAY_MS) {
                    io1_ms = t;
                    vol_down_count = 0U;
                    io1_next = IO1_ST_VOL_DOWN;   /* 先降音量，不急着播放 */
                    io1_state = IO1_ST_CHECK_BUSY;
                }
                break;

            case IO1_ST_CHECK_BUSY:
                /* ===== 唯一发送门控：先检查 BUSY 电压状况 =====
                 * BUSY 高 = 空闲（可以发送）；BUSY 低 = 正在播放（等待，不发）。
                 * 长按降音量和短按播放都走这里，保证每次发送前都读过 BUSY。 */
                if (!busy_playing()) {
                    GPIOA->BRR = GPIO_PIN_2;     /* 空闲 -> 按下 IO1 发送 */
                    io1_ms = t;
                    io1_state = io1_next;        /* 长按降音量 或 短按播放 */
                }
                /* BUSY 低（播放中）-> 保持本状态继续等，不发信号 */
                break;

            case IO1_ST_VOL_DOWN:
                /* 长按 IO1：音量减。到点释放，进入间隔 */
                if ((uint16_t)(t - io1_ms) >= IO1_VOL_HOLD_MS) {
                    GPIOA->BSRR = GPIO_PIN_2;    /* 松开 IO1 */
                    io1_ms = t;
                    io1_state = IO1_ST_VOL_GAP;
                }
                break;

            case IO1_ST_VOL_GAP:
                /* 松开间隔，判断是否还要再降一档 */
                if ((uint16_t)(t - io1_ms) >= IO1_VOL_GAP_MS) {
                    io1_ms = t;
                    if (vol_down_count < IO1_VOL_DOWN_TIMES) {
                        vol_down_count++;
                        io1_next = IO1_ST_VOL_DOWN;   /* 再长按一次 */
                    } else {
                        io1_next = IO1_ST_PRESS;      /* 音量调完 -> 开始播放 */
                    }
                    io1_state = IO1_ST_CHECK_BUSY;
                }
                break;

            case IO1_ST_PRESS:
                /* 短按 200ms 后释放 */
                if ((uint16_t)(t - io1_ms) >= IO1_PRESS_MS) {
                    GPIOA->BSRR = GPIO_PIN_2;    /* 松开 IO1 */
                    io1_ms = t;
                    io1_state = IO1_ST_GRACE;
                }
                break;

            case IO1_ST_GRACE:
                /* 宽限期：监测 BUSY 是否变低（播放确已开始） */
                if (busy_playing()) {
                    io1_state = IO1_ST_PLAYING;  /* 播放开始 */
                } else if ((uint16_t)(t - io1_ms) >= IO1_GRACE_MS) {
                    /* 2.5s 内始终没检测到播放 -> 先过 BUSY 门控再重发 */
                    io1_ms = t;
                    io1_next = IO1_ST_PRESS;
                    io1_state = IO1_ST_CHECK_BUSY;
                }
                break;

            case IO1_ST_PLAYING:
                /* BUSY 低 = 正在播放，不做任何事；变高=播放结束 */
                if (!busy_playing()) {
                    io1_ms = t;
                    io1_state = IO1_ST_STOP_CFM;
                }
                break;

            case IO1_ST_STOP_CFM:
                /* BUSY 持续高 800ms 才确认停止（滤掉曲目切换抖动） */
                if (busy_playing()) {
                    io1_ms = t;
                    io1_state = IO1_ST_PLAYING;  /* 还在播，回到播放态 */
                } else if ((uint16_t)(t - io1_ms) >= IO1_STOP_CONFIRM_MS) {
                    /* 真的停了 -> 先过 BUSY 门控再重播 */
                    io1_ms = t;
                    io1_next = IO1_ST_PRESS;
                    io1_state = IO1_ST_CHECK_BUSY;
                }
                break;

            default:
                io1_state = IO1_ST_WAIT_START;
                io1_ms = t;
                break;
            }
        }
    }
}
