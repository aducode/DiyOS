#include "type.h"
#include "syscall.h"
#include "assert.h"
#include "string.h"
#include "proc.h"
#include "global.h"
#include "stdio.h"
#include "clock.h"
#include "proc_queue.h"
#include "getpid.h"
#include "klib.h"

static void do_poweroff(void)
{
	const char *bochs_cmd = "Shutdown";
	printk("DiyOS powering off...\n");
	_disable_int();
	/* QEMU PIIX4 ACPI S5 poweroff (default pc/i440fx machine) */
	_out_word(0x604, 0x2000);
	/* Bochs / older QEMU ACPI shutdown */
	_out_word(0xB004, 0x2000);
	/* VirtualBox ACPI shutdown */
	_out_word(0x4004, 0x3400);
	/* Legacy Bochs port 0x8900 shutdown */
	while (*bochs_cmd) {
		_out_byte(0x8900, (u8)(*bochs_cmd++));
	}
	while (1) {
		/* Fallback halt loop on bare metal without ACPI */
	}
}

static int do_get_procs(struct message *msg)
{
	struct proc_info list[MAX_PROCESS_COUNT];
	int max_cnt = msg->CNT;
	if (max_cnt <= 0) {
		return 0;
	}
	if (max_cnt > MAX_PROCESS_COUNT) {
		max_cnt = MAX_PROCESS_COUNT;
	}
	int count = 0;
	int i;
	for (i = 0; i < MAX_PROCESS_COUNT && count < max_cnt; i++) {
		if (proc_table[i].p_flags == FREE_SLOT) {
			continue;
		}
		list[count].pid = i;
		list[count].parent = proc_table[i].p_parent;
		list[count].flags = proc_table[i].p_flags;
		list[count].priority = proc_table[i].priority;
		list[count].ticks = proc_table[i].ticks;
		strcpy(list[count].name, proc_table[i].name);
		count++;
	}
	if (count > 0) {
		memcpy(va2la(msg->source, msg->BUF), va2la(TASK_SYS, list), count * (int)sizeof(struct proc_info));
	}
	return count;
}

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
			case GET_PROCS:
				msg.RETVAL = (u64)do_get_procs(&msg);
				msg.type = SYSCALL_RET;
				send_recv(SEND, src, &msg);
				break;
			case POWEROFF:
				do_poweroff();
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
