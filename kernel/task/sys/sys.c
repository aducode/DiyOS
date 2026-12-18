#include "type.h"
#include "syscall.h"
#include "assert.h"
#include "string.h"
#include "proc.h"
#include "global.h"
#include "stdio.h"
#include "clock.h"
#include "proc_queue.h"

static void wake_expired_sleepers(void)
{
	struct message msg;
	struct priority_queue_node node;

	while (1) {
		long long now = read_ticks();
		while (sleep_queue.size > 0 && sleep_queue.nodes[0].run_tick <= now) {
			if (dqueue(&sleep_queue, &node) == TRUE) {
				reset_msg(&msg);
				msg.type = SYSCALL_RET;
				msg.RETVAL = 0;
				send_recv(SEND, node.pid, &msg);
			}
		}
		if (sleep_queue.size == 0) {
			set_next_wakeup_tick(0);
			break;
		}
		long long next_tick = sleep_queue.nodes[0].run_tick;
		set_next_wakeup_tick(next_tick);
		// 二次检查，防止在设置闹钟前 ticks 已越过 next_tick 造成丢唤醒
		if (read_ticks() < next_tick) {
			break;
		}
		set_next_wakeup_tick(0);
	}
}

void task_sys()
{
	init_queue(&sleep_queue);
	struct message msg;
	struct priority_queue_node new_node;

	while (1) {
		send_recv(RECEIVE, ANY, &msg);
		int src = msg.source;
		switch (msg.type) {
			case HARD_INT:
				// 由 clock_handler 在最早睡眠节点到期时通过 inform_int(TASK_SYS) 唤醒
				break;
			case GET_TICKS:
				msg.RETVAL = (u64)read_ticks();
				msg.type = SYSCALL_RET;
				send_recv(SEND, src, &msg);
				break;
			case GET_PID:
				msg.type = SYSCALL_RET;
				msg.PID = src;
				send_recv(SEND, src, &msg);
				break;
			case PSLEEP: {
				long long now = read_ticks();
				if (msg.TIMEOUT == 0) {
					msg.type = SYSCALL_RET;
					msg.RETVAL = 0;
					send_recv(SEND, src, &msg);
				} else {
					new_node.run_tick = now + (long long)msg.TIMEOUT;
					new_node.pid = src;
					if (equeue(&sleep_queue, &new_node) != TRUE) {
						msg.type = SYSCALL_RET;
						msg.RETVAL = (u64)-1;
						send_recv(SEND, src, &msg);
					}
				}
				break;
			}
			default:
				panic("TASK_SYS unknown msg type:%d", msg.type);
				break;
		}
		wake_expired_sleepers();
	}
}
