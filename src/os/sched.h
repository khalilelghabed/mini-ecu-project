
#ifndef MINI_ECU_SCHED_H
#define MINI_ECU_SCHED_H

#include <stdint.h>
#include <stddef.h>

/* Description of one periodic task */
typedef struct
{
    uint32_t period_ms;
    uint32_t last_ms;
    void (*run)(void);

} sched_task_t;

/* Initialize the scheduler */
void sched_init(sched_task_t *tasks,
                size_t count,
                uint32_t start_ms);

/* Execute ready tasks */
void sched_run(uint32_t now_ms);

#endif
