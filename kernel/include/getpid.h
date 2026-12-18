#ifndef _DIYOS_GETPID_H
#define _DIYOS_GETPID_H

/**
 * @struct proc_info
 * @brief 用户态 ps 查询的单条进程信息
 */
struct proc_info {
	int  pid;
	int  parent;
	int  flags;
	int  priority;
	int  ticks;
	char name[16];
};

/**
 * @function getpid
 * @brief 获取当前进程的pid
 * @return pid
 */
extern int getpid();

/**
 * @function get_procs
 * @brief 获取当前活跃进程列表
 */
extern int get_procs(struct proc_info *buf, int max_cnt);

/**
 * @function poweroff
 * @brief 关闭系统并触发 QEMU / Bochs / VirtualBox 虚拟机断电退出
 */
extern void poweroff(void);

#endif
