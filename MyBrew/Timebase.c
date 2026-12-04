#include "Config.h"
#include "Timebase.h"
#include "Buzzer.h"
#include "Pins.h"
#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/atomic.h>

/* 本文件是整个程序的“时钟”。
 * 用 Timer2 定时器每 0.25 ms 打断一次主程序，数满 4 次就是 1 ms，以此给出 millis()（开机后过了多少毫秒）。
 * 泵超时、待机 10 秒、蜂鸣器响多久、屏幕多久刷新一次，全部靠它计时。
 * 同时顺手用这个中断给蜂鸣器（无源，要方波才响）产生方波。 */

static volatile uint32_t ticks;   /* 开机后的毫秒数，中断里加，主程序里读 */
static uint8_t sub_tick;          /* 数 0.25 ms 的小格子，满 4 个 = 1 ms */

static uint8_t tone_tick;         /* 数到 buzzer_half_period 就翻转一次蜂鸣器引脚 */

/* 【中断函数】Timer2 每 0.25 ms 自动调用一次，不需要主程序去调用它。
 * 做两件事：
 * 1. 计时：每进来 4 次（= 1 ms）就把 ticks 加 1，millis() 读的就是它。
 * 2. 蜂鸣器发声：蜂鸣器需要开着时，每隔
 *    buzzer_half_period 次就把 PD0 翻转一次，形成方波让蜂鸣器响。
 *    间隔 1 次 → 2 kHz（高音，做好提示），间隔 4 次 → 500 Hz（低音，缺液）。
 * 中断要尽量短，所以这里只做加法和翻转引脚，不做别的事。 */
ISR(TIMER2_COMPA_vect)
{
    if (++sub_tick >= 4) {
        sub_tick = 0;
        ++ticks;
    }
    /* Writing 1 to PINx toggles the pin. */
    if (buzzer_tone_enabled && ++tone_tick >= buzzer_half_period) {
        tone_tick = 0;
        BUZZER_INPUT = 1U << BUZZER_BIT;
    }
}
/* 【初始化】开机时在 main() 里调用一次，打开上面那个 0.25 ms 的定时中断。
 * 计算：16 MHz 时钟 ÷ 32（预分频）= 500 kHz，再数 125 下（OCR2A = 124）
 *       = 4000 次/秒，也就是每 0.25 ms 一次。
 * 为什么用 Timer2：Timer0 被屏幕背光调亮度占用，Timer1 被超声波测距占用。
 * 注意：调用后还要执行 sei()（全局开中断）计时才会真正开始走。 */
void timebase_init(void)
{
    /* Timer2 CTC at 4 kHz (4 calls = 1 ms). Timer0 drives the LCD backlight. */
    TCCR2A = (1 << WGM21);
    TCCR2B = (1 << CS21) | (1 << CS20); /* Timer2 prescaler 32. */
    OCR2A = F_CPU / 32UL / 4000UL - 1;  /* 124 */
    TCNT2 = 0;
    TIMSK2 = (1 << OCIE2A);
}
/* 【读时间】返回开机到现在过了多少毫秒，程序里任何要“等多久”的地方都用它。
 * 用法：先记下 start = millis()，之后判断 millis() - start >= 等待时长。
 * 这样等待时不会卡住主循环，按钮、称重、超声波都能照常处理。
 * ATOMIC_BLOCK 的作用：ticks 是 4 个字节，单片机要分几步才能读完，
 * 读到一半中断进来改了它就会读出错的数，所以读的时候先暂时关中断。
 * 约 49.7 天后数值会溢出回 0，用上面的减法写法仍然算得对。 */
uint32_t millis(void)
{
    uint32_t value;
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) { value = ticks; }
    return value;
}
