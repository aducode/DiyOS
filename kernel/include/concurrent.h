#ifndef _DIYOS_CONCURRENT_H
#define _DIYOS_CONCURRENT_H

/**
 * @function sleep
 * @brief 进程挂起 timeout 毫秒（基于时钟中断事件驱动唤醒，无忙等）
 * @param timeout 毫秒数
 */
void sleep(long long timeout);

#endif
