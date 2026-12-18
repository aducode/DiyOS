/**
 * 进程同步控制
 */
#include "type.h"
#include "syscall.h"
#include "clock.h"
#include "proc.h"
#include "assert.h"

/**
 * @function sleep
 * @brief 进程进入睡眠 timeout 毫秒
 * @param timeout ms
 */
void sleep(long long timeout)
{
	if (timeout <= 0L) {
		return;
	}
	if (timeout < TICK_SIZE) {
		timeout = TICK_SIZE;
	}
	struct message msg;
	reset_msg(&msg);
	msg.type = PSLEEP;
	msg.TIMEOUT = (u64)timeout;
	send_recv(BOTH, TASK_SYS, &msg);
	assert(msg.type == SYSCALL_RET);
}
