#ifndef _DIYOS_CLOCK_H
#define _DIYOS_CLOCK_H

extern void init_clock();
extern long long read_ticks(void);
extern void set_next_wakeup_tick(long long tick);

#define MAX_TICKS	0xFFFFFFFFFFFLL

/**
 * 关于 8253/8254 PIT (Programmable Interval Timer):
 * 默认中断频率为 18.2Hz；设置分频后按 HZ (100Hz, 每 10ms) 触发一次 IRQ0。
 *
 * 控制字格式 (端口 0x43):
 *   SC1 SC0 | RW1 RW0               | M2 M1 M0  | BCD
 *   00:计数器0| 00:锁存               | 000:模式0 | 0:二进制
 *   01:计数器1| 01:只读/写低8位        | 001:模式1 | 1:BCD
 *   10:计数器2| 10:只读/写高8位        | 010:模式2 |
 *   11:非法   | 11:先读/写低8位再高8位 | 011:模式3 |
 */
#define TIMER0		0x40	// I/O port for timer channel 0
#define TIMER_MODE	0x43	// I/O port for timer mode control
#define RATE_GENERATOR	0x34	// 00-11-010-0: Counter0 - LSB then MSB - rate generator - binary

#define TIMER_FREQ	1193182L
#define HZ		100	// 100Hz -> 10ms per tick
#define LATCH		((TIMER_FREQ + HZ / 2) / HZ)
#define TICK_SIZE	(1000 / HZ)

#endif
