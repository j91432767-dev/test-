#ifndef __USER_TASKSINIT_H__
#define __USER_TASKSINIT_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "FreeRTOS.h"
#include "cmsis_os.h"

/* Message queues */
extern osMessageQueueId_t Key_MessageQueue;
extern osMessageQueueId_t IdleBreak_MessageQueue;
extern osMessageQueueId_t Idle_MessageQueue;
extern osMessageQueueId_t Stop_MessageQueue;

/* Timers */
extern osTimerId_t IdleTimerHandle;
extern uint32_t IdleTimerCount;
extern uint32_t ui_LTimeValue;
extern uint32_t ui_TTimeValue;

void User_Tasks_Init(void);
void IdleTimerCallback(void *argument);

#ifdef __cplusplus
}
#endif

#endif

