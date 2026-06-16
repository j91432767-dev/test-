#include "DHT11.h"
#include "delay.h"
#include "oled.h"

uint8_t rec_data[4]; // 湿度整数、湿度小数、温度整数、温度小数

//对于stm32来说，是输出
void DHT11_GPIO_Init_OUT(void)
{
	__HAL_RCC_GPIOA_CLK_ENABLE();
	GPIO_InitTypeDef GPIO_InitStruct = {0};
	GPIO_InitStruct.Pin   = GPIO_PIN_3;
	GPIO_InitStruct.Mode  = GPIO_MODE_OUTPUT_PP;
	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
	HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
}

//对于stm32来说，是输入
void DHT11_GPIO_Init_IN(void)
{
	__HAL_RCC_GPIOA_CLK_ENABLE();
	GPIO_InitTypeDef GPIO_InitStruct = {0};
	GPIO_InitStruct.Pin   = GPIO_PIN_3;
	GPIO_InitStruct.Mode  = GPIO_MODE_INPUT;
	GPIO_InitStruct.Pull  = GPIO_PULLUP;
	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
	HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
}

//主机发送开始信号
void DHT11_Start(void)
{
	DHT11_GPIO_Init_OUT();
	dht11_high;
	delay_ms(1);

	dht11_low;
	delay_ms(20);       // 拉低至少18ms

	dht11_high;          // 拉高 20~40μs（输出模式下驱动）
	DHT11_GPIO_Init_IN(); // 切输入，外部上拉接管
}

//获取一个字节
uint8_t DHT11_REC_Byte(void)
{
	uint8_t i, data = 0;
	uint32_t timeout;

	for (i = 0; i < 8; i++)
	{
		timeout = DHT11_TIMEOUT;
		while(dht11_read == 0 && timeout--);  // 等待DHT11拉高（低电平结束）
		if(timeout == 0) return 0;

		delay_us(40);

		data <<= 1;
		if (dht11_read == 1)
		{
			data |= 1;
		}

		timeout = DHT11_TIMEOUT;
		while(dht11_read == 1 && timeout--);  // 等待DHT11拉低（高电平结束）
		if(timeout == 0) return 0;
	}

	return data;
}

//获取数据
uint8_t DHT11_REC_DATA(void)
{
    unsigned int R_H, R_L, T_H, T_L;
    uint8_t CHECK;
    uint32_t timeout;

    DHT11_Start();

    // 等待DHT11拉低（响应信号，低电平80μs）
    timeout = DHT11_TIMEOUT;
    while(dht11_read == 1 && timeout--);
    if(timeout == 0) return 0;  // DHT11无响应

    // 等待DHT11拉高（响应结束）
    timeout = DHT11_TIMEOUT;
    while(dht11_read == 0 && timeout--);
    if(timeout == 0) return 0;

    // 等待DHT11拉低（数据传输开始）
    timeout = DHT11_TIMEOUT;
    while(dht11_read == 1 && timeout--);
    if(timeout == 0) return 0;

    R_H = DHT11_REC_Byte();
    R_L = DHT11_REC_Byte();
    T_H = DHT11_REC_Byte();
    T_L = DHT11_REC_Byte();
    CHECK = DHT11_REC_Byte();

    if (CHECK == (R_H + R_L + T_H + T_L))
    {
        rec_data[0] = R_H;
        rec_data[1] = R_L;
        rec_data[2] = T_H;
        rec_data[3] = T_L;
        return 1;
    }

    return 0;  // 校验失败或无响应
}
