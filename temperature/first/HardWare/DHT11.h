#ifndef __DHT11_H
#define __DHT11_H
#include "stm32f1xx_hal.h"

#define dht11_high HAL_GPIO_WritePin(GPIOA, GPIO_PIN_3, GPIO_PIN_SET)
#define dht11_low  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_3, GPIO_PIN_RESET)
#define dht11_read HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_3)

#define DHT11_TIMEOUT  10000   // 超时计数上限，防止死等

void DHT11_GPIO_Init_OUT(void);
void DHT11_GPIO_Init_IN(void);
void DHT11_Start(void);
uint8_t DHT11_REC_Byte(void);
uint8_t DHT11_REC_DATA(void);  // 返回 1=成功, 0=失败

#endif
