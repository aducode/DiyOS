#include "type.h"
#include "clock.h"
#include "klib.h"
#include "global.h"
#include "interrupt.h"
#include "proc.h"

static void clock_handler(int irq_no);
static volatile long long next_wakeup_tick = 0;

/**
 * 原子读取 64 位系统时钟（毫秒）
 */
long long read_ticks(void)
{
	u32 flags = _save_flags_cli();
	long long t = ticks;
	_restore_flags(flags);
	return t;
}

/**
 * 原子设置下一次需要唤醒 TASK_SYS 的超时时间点（0 表示无睡眠任务）
 */
void set_next_wakeup_tick(long long tick)
{
	u32 flags = _save_flags_cli();
	next_wakeup_tick = tick;
	_restore_flags(flags);
}

/**
 * 时钟中断处理函数 (100Hz, 每次 10ms)
 */
void clock_handler(int irq_no)
{
	int woken = 0;

	if ((ticks += TICK_SIZE) > MAX_TICKS) {
		ticks = 0;
	}
	if (p_proc_ready->ticks > 0) {
		p_proc_ready->ticks--;
	}
	if (key_pressed) {
		inform_int(TASK_TTY);
		woken = 1;
	}
	if (next_wakeup_tick > 0 && ticks >= next_wakeup_tick) {
		next_wakeup_tick = 0;
		inform_int(TASK_SYS);
		woken = 1;
	}

	// 发生中断重入时禁止调度，避免破坏外层中断/系统调用现场
	if (k_reenter != 0) {
		return;
	}
	// 若无高优先级任务被唤醒且当前时间片未耗尽，则继续运行当前进程
	if (!woken && p_proc_ready->ticks > 0) {
		return;
	}
	schedule();
}

void init_clock()
{
	ticks = 0;
	next_wakeup_tick = 0;
	_out_byte(TIMER_MODE, RATE_GENERATOR);
	_out_byte(TIMER0, (u8)(LATCH & 0xFF));
	_out_byte(TIMER0, (u8)((LATCH >> 8) & 0xFF));

	_disable_irq(CLOCK_IRQ);
	irq_handler_table[CLOCK_IRQ] = clock_handler;
	_enable_irq(CLOCK_IRQ);
}
