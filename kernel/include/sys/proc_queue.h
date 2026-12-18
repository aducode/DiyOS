#include "type.h"
#include "proc.h"

#ifndef _DIYOS_PROC_QUEUE_H
#define _DIYOS_PROC_QUEUE_H

/**
 * 最小堆优先级队列（按唤醒时间 run_tick 排序）
 */
struct priority_queue_node {
	long long run_tick;	// 唤醒时间戳（ms）
	int pid;		// 目标进程 PID
};

struct priority_queue {
	int size;
	struct priority_queue_node nodes[MAX_PROCESS_COUNT];
};

extern struct priority_queue sleep_queue;

extern void init_queue(struct priority_queue *queue);
extern BOOL equeue(struct priority_queue *queue, struct priority_queue_node *node);
extern BOOL dqueue(struct priority_queue *queue, struct priority_queue_node *node);

typedef BOOL (*when_func)(struct priority_queue_node *node);
extern BOOL dqueue_when(struct priority_queue *queue, struct priority_queue_node *node, when_func when);

#endif
