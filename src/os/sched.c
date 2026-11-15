
#include "os/sched.h"

/* Scheduler's private data */
static sched_task_t *s_tasks = NULL;
static size_t s_task_count = 0U;

/* Initialize all tasks */
void sched_init(sched_task_t *tasks,
                size_t count,
                uint32_t start_ms)
{
    s_tasks = tasks;
    s_task_count = count;

    if (s_tasks == NULL)
    {
        s_task_count = 0U;
        return;
    }

    for (size_t i = 0U; i < s_task_count; i++)
    {
        s_tasks[i].last_ms = start_ms;
    }
}

/* Check and execute periodic tasks */
void sched_run(uint32_t now_ms)
{
    for (size_t i = 0U; i < s_task_count; i++)
    {
        sched_task_t *task = &s_tasks[i];

        if ((task->run == NULL) ||
            (task->period_ms == 0U))
        {
            continue;
        }

        if ((uint32_t)(now_ms - task->last_ms)
            >= task->period_ms)
        {
            /* Preserve the periodic schedule */
            task->last_ms += task->period_ms;

            /* Execute the task */
            task->run();
        }
    }
}
