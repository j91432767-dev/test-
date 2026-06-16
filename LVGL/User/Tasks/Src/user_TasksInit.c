/* Private includes -----------------------------------------------------------*/
//includes
#include "user_TasksInit.h"
//sys
#include "sys.h"
#include "stdio.h"

//bsp
#include "key.h"

//gui
#include "lvgl.h"

//tasks
#include "user_HardwareInitTask.h"
#include "user_LVGLTask.h"
#include "user_KeyTask.h"

/* Private typedef -----------------------------------------------------------*/


/* Private define ------------------------------------------------------------*/


/* Private variables ---------------------------------------------------------*/


/* Timers --------------------------------------------------------------------*/
osTimerId_t IdleTimerHandle;
uint32_t IdleTimerCount = 0;
uint32_t ui_LTimeValue = 30;   // 默认30秒息屏
uint32_t ui_TTimeValue = 60;   // 默认60秒关机

/* Tasks ---------------------------------------------------------------------*/
// Hardwares initialization
osThreadId_t HardwareInitTaskHandle;
const osThreadAttr_t HardwareInitTask_attributes = {
  .name = "HardwareInitTask",
  .stack_size = 128 * 10,
  .priority = (osPriority_t) osPriorityHigh,
};

// LVGL Handler task
osThreadId_t LvHandlerTaskHandle;
const osThreadAttr_t LvHandlerTask_attributes = {
  .name = "LvHandlerTask",
  .stack_size = 128 * 24,
  .priority = (osPriority_t) osPriorityLow1,
};


/* KeyTask */
osThreadId_t KeyTaskHandle;
const osThreadAttr_t KeyTask_attributes = {
  .name = "KeyTask",
  .stack_size = 128 * 1,
  .priority = (osPriority_t) osPriorityNormal,
};

/* Message queues ------------------------------------------------------------*/
osMessageQueueId_t Key_MessageQueue;
osMessageQueueId_t IdleBreak_MessageQueue;
osMessageQueueId_t Idle_MessageQueue;
osMessageQueueId_t Stop_MessageQueue;

/* Private function prototypes -----------------------------------------------*/
void LvHandlerTask(void *argument);

/**
  * @brief  FreeRTOS initialization
  * @param  None
  * @retval None
  */
void User_Tasks_Init(void)
{
  /* add mutexes, ... */

  /* add semaphores, ... */

  /* start timers, add new ones, ... */
  IdleTimerHandle = osTimerNew(IdleTimerCallback, osTimerPeriodic, NULL, NULL);
  osTimerStart(IdleTimerHandle, 100); // 100ms

  /* add queues, ... */
  Key_MessageQueue       = osMessageQueueNew(1, 1, NULL);
  IdleBreak_MessageQueue = osMessageQueueNew(1, 1, NULL);
  Idle_MessageQueue      = osMessageQueueNew(1, 1, NULL);
  Stop_MessageQueue      = osMessageQueueNew(1, 1, NULL);

	/* add threads, ... */
  HardwareInitTaskHandle  = osThreadNew(HardwareInitTask, NULL, &HardwareInitTask_attributes);
  LvHandlerTaskHandle     = osThreadNew(LvHandlerTask, NULL, &LvHandlerTask_attributes);
  KeyTaskHandle           = osThreadNew(KeyTask, NULL, &KeyTask_attributes);

  /* add events, ... */

	/* add  others ... */


}

void IdleTimerCallback(void *argument)
{
	IdleTimerCount += 1;
	// make sure the LightOffTime < TurnOffTime
	if(IdleTimerCount == (ui_LTimeValue * 10))
	{
		uint8_t Idlestr = 0;
		// send the Light off message
		osMessageQueuePut(Idle_MessageQueue, &Idlestr, 0, 1);
	}
	if(IdleTimerCount == (ui_TTimeValue * 10))
	{
		uint8_t Stopstr = 1;
		IdleTimerCount = 0;
		// send the Stop message
		osMessageQueuePut(Stop_MessageQueue, &Stopstr, 0, 1);
	}
}

