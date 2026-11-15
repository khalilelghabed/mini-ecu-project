
#ifndef MINI_ECU_APP_TASKS_H
#define MINI_ECU_APP_TASKS_H

#include <stdint.h>
#include "hal/can_types.h"

typedef enum
{
    ECU_STATE_NORMAL = 0,
    ECU_STATE_FAULT
} ecu_state_t;

void App_Tasks_Init(can_frame_t *frame);

void Task_Read(void);
void Task_Status(void);

ecu_state_t App_GetState(void);
uint16_t App_GetSpeed(void);
const char *App_GetStateText(void);

#endif
