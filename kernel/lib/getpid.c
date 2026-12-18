#include "type.h"
#include "getpid.h"
#include "syscall.h"
#include "assert.h"

/**
 * @function getpid
 * @brief 获取当前进程id
 */
int getpid()
{
	struct message msg;
	reset_msg(&msg);
	msg.type = GET_PID;
	send_recv(BOTH, TASK_SYS, &msg);
	assert(msg.type == SYSCALL_RET);
	return msg.PID;
}

int get_procs(struct proc_info *buf, int max_cnt)
{
	struct message msg;
	reset_msg(&msg);
	msg.type = GET_PROCS;
	msg.BUF = (void*)buf;
	msg.CNT = max_cnt;
	send_recv(BOTH, TASK_SYS, &msg);
	assert(msg.type == SYSCALL_RET);
	return (int)msg.RETVAL;
}

void poweroff(void)
{
	struct message msg;
	reset_msg(&msg);
	msg.type = POWEROFF;
	send_recv(BOTH, TASK_SYS, &msg);
}
