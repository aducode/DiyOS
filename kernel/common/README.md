# 通用数据结构

* `proc_queue.c`：基于最小堆的进程睡眠优先级队列 `sleep_queue`（按唤醒时间戳 `run_tick` 排序，供 `TASK_SYS` 实现事件驱动 `sleep`）。
* `map.c`：通用 HashMap 实现（预留）。
