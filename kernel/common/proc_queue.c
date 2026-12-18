/**
 * 进程调度有关优先级队列（最小堆）
 */
#include "type.h"
#include "string.h"
#include "proc.h"
#include "proc_queue.h"

// 进程睡眠列表
struct priority_queue sleep_queue;

void init_queue(struct priority_queue *queue)
{
	queue->size = 0;
	memset(queue->nodes, 0, MAX_PROCESS_COUNT * sizeof(struct priority_queue_node));
}

BOOL equeue(struct priority_queue *queue, struct priority_queue_node *node)
{
	if (node == 0 || queue->size >= MAX_PROCESS_COUNT) {
		return FALSE;
	}
	int curr = queue->size;
	queue->nodes[curr] = *node;
	queue->size++;

	// shiftUp 维护最小堆
	while (curr > 0) {
		int parent = (curr - 1) / 2;
		if (queue->nodes[curr].run_tick < queue->nodes[parent].run_tick) {
			struct priority_queue_node tmp = queue->nodes[curr];
			queue->nodes[curr] = queue->nodes[parent];
			queue->nodes[parent] = tmp;
			curr = parent;
		} else {
			break;
		}
	}
	return TRUE;
}

BOOL dqueue(struct priority_queue *queue, struct priority_queue_node *node)
{
	if (queue->size <= 0) {
		return FALSE;
	}
	*node = queue->nodes[0];
	queue->size--;

	if (queue->size > 0) {
		queue->nodes[0] = queue->nodes[queue->size];
		// shiftDown 维护最小堆
		int root = 0;
		while (1) {
			int left = root * 2 + 1;
			int right = left + 1;
			int smallest = root;

			if (left < queue->size && queue->nodes[left].run_tick < queue->nodes[smallest].run_tick) {
				smallest = left;
			}
			if (right < queue->size && queue->nodes[right].run_tick < queue->nodes[smallest].run_tick) {
				smallest = right;
			}
			if (smallest != root) {
				struct priority_queue_node tmp = queue->nodes[root];
				queue->nodes[root] = queue->nodes[smallest];
				queue->nodes[smallest] = tmp;
				root = smallest;
			} else {
				break;
			}
		}
	}
	return TRUE;
}

BOOL dqueue_when(struct priority_queue *queue, struct priority_queue_node *node, when_func when)
{
	if (queue->size <= 0) {
		return FALSE;
	}
	if (when(&(queue->nodes[0])) == TRUE) {
		return dqueue(queue, node);
	}
	return FALSE;
}
