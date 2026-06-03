#include "stm32f1xx_hal.h"
#include "string.h"
#include "stdio.h"
#include "command.h"
#include "DHT11.h"
#include "buzzer.h"
#include "usart.h"

extern uint8_t rec_data[4]; // DHT11数据



Ring_buffer ring_buffer={0};
uint8_t dma_rx_buf[BUFFER_SIZE]; // DMA接收缓冲区（独立于ring_buffer）
RecState rec_state=STATE_WAIT_FOR_HEAD1;
void Command_head(uint8_t length)
{
    ring_buffer.head+=length;
    ring_buffer.head%=BUFFER_SIZE;
}
uint8_t Command_read(uint8_t i)
{
    uint8_t index=i%BUFFER_SIZE;
    return ring_buffer.buffer[index];
}

uint8_t Command_GetLength(void)
{
    return (ring_buffer.tail + BUFFER_SIZE - ring_buffer.head) % BUFFER_SIZE;
}
uint8_t Command_GetReamin(void)
{

return BUFFER_SIZE-Command_GetLength();
}
uint8_t Command_Write(uint8_t *data,uint8_t length)
{
    if(Command_GetReamin()<length)
    {
        return 0;

    }
    if(length<Command_GetReamin())
    {
        memcpy(ring_buffer.buffer+ring_buffer.tail,data,length);
        ring_buffer.tail+=length;

    }
    else
    {
        uint8_t first_part=BUFFER_SIZE-ring_buffer.tail;
        memcpy(ring_buffer.buffer+ring_buffer.tail,data,first_part);
        memcpy(ring_buffer.buffer,data+first_part,length-first_part);
        ring_buffer.tail=length-first_part;
    }
    return length;


    
    
}
uint8_t Command_Scan(uint8_t command)
{
    static uint8_t rec_buffer[BUFFER_SIZE];
    static uint16_t rec_index=0;
    static uint16_t packet_length=0;
    static uint16_t checksum=0;
    switch(rec_state)
    {
        case STATE_WAIT_FOR_HEAD1:
        if(0xAA==command)
        {
            rec_state=STATE_WAIT_FOR_HEAD2;
            rec_index=0;
            checksum=0;

           
            

        }
        break;
        case STATE_WAIT_FOR_HEAD2:
            if(0x55==command)
            {
                rec_state=STATE_WAIT_FOR_LENGTH;
                

            }
            else
            {
                rec_state=STATE_WAIT_FOR_HEAD1;
            }
            break;
        case STATE_WAIT_FOR_LENGTH:
         packet_length=command;
         rec_state=STATE_RECEIVE_DATA;


            
            break;
        case STATE_RECEIVE_DATA:
          if(rec_index<packet_length)
          {
            rec_buffer[rec_index++]=command;
          }
          if(rec_index==packet_length)
          {
            uint16_t sum=0;
            for(uint16_t i=0;i<packet_length;i++)
            {
                sum+=rec_buffer[i];
            }
            checksum=sum;
            rec_state=STATE_WAIT_FOR_CHECKSUM1;
          }
          
            break;
        case STATE_WAIT_FOR_CHECKSUM1:
        if(((checksum>>8)&0xFF)==command)
        {rec_state=STATE_WAIT_FOR_CHECKSUM2;}
        else
        {
            rec_state=STATE_WAIT_FOR_HEAD1;
        }
        
            
            break;
        case STATE_WAIT_FOR_CHECKSUM2:
        if((checksum&0xFF)==command)
        {
            if(Command_GetReamin()>packet_length)
            {
                Command_Write(rec_buffer,packet_length);
                return 1;
            }
            else
            {
                // 处理缓冲区满的情况，例如丢弃数据或覆盖旧数据
                // 这里选择丢弃数据并重置状态
                rec_state=STATE_WAIT_FOR_HEAD1;
            }
        }
        else
        {            rec_state=STATE_WAIT_FOR_HEAD1;}
        
            // 处理等待校验和字节2的状态
            break;
    }

    return 0;
}

/**
 * @brief 以协议帧格式发送DHT11数据 + printf文本
 * @param data: rec_data数组指针 [湿度整数, 湿度小数, 温度整数, 温度小数]
 */
void Command_SendDHT11(uint8_t *data)
{
    // 协议帧: AA 55 04 [H_int] [H_dec] [T_int] [T_dec] [CS_H] [CS_L]
    uint8_t frame[9];
    frame[0] = 0xAA;
    frame[1] = 0x55;
    frame[2] = 0x04;       // 数据长度
    frame[3] = data[0];    // 湿度整数
    frame[4] = data[1];    // 湿度小数
    frame[5] = data[2];    // 温度整数
    frame[6] = data[3];    // 温度小数
    uint16_t sum = frame[3] + frame[4] + frame[5] + frame[6];
    frame[7] = (sum >> 8) & 0xFF;  // 校验和高字节
    frame[8] = sum & 0xFF;         // 校验和低字节
    HAL_UART_Transmit(&huart1, frame, 9, HAL_MAX_DELAY);

    // 文本格式
    char buf[32];
    int len = sprintf(buf, "Temp:%d.%02d Hum:%d.%02d\r\n", data[2], data[3], data[0], data[1]);
    HAL_UART_Transmit(&huart1, (uint8_t *)buf, len, HAL_MAX_DELAY);
}

/**
 * @brief 处理DMA接收到的数据（主循环中调用）
 * @param buf: DMA接收缓冲区指针
 * @param len: 本次接收的数据长度
 */
void Command_Process(uint8_t *buf, uint16_t len)
{
    if(len == 0) return;

    // ASCII命令：首字节不是0xAA，以\n或\r结尾
    if(buf[0] != 0xAA)
    {
        // 去掉结尾的\r\n，计算有效长度
        uint8_t cmd_len = len;
        while(cmd_len > 0 && (buf[cmd_len-1] == '\n' || buf[cmd_len-1] == '\r'))
            cmd_len--;
        if(cmd_len == 0) return;

        // 确保字符串结尾
        if(cmd_len < CMD_MAX_LEN) buf[cmd_len] = '\0';

        // 匹配ASCII命令并执行
        if(strncmp((char *)buf, "GET_TEMP", 8) == 0)
        {
            Command_SendDHT11(rec_data);
        }
        else if(strncmp((char *)buf, "BUZZER_ON", 9) == 0)
        {
            Buzzer_Control(1);
            HAL_UART_Transmit(&huart1, (uint8_t *)"OK:BUZZER_ON\r\n", 14, HAL_MAX_DELAY);
        }
        else if(strncmp((char *)buf, "BUZZER_OFF", 10) == 0)
        {
            Buzzer_Control(0);
            HAL_UART_Transmit(&huart1, (uint8_t *)"OK:BUZZER_OFF\r\n", 15, HAL_MAX_DELAY);
        }
        else if(strncmp((char *)buf, "LED_ON", 6) == 0)
        {
            HAL_GPIO_WritePin(GPIOA, GPIO_PIN_0, GPIO_PIN_SET);
            HAL_UART_Transmit(&huart1, (uint8_t *)"OK:LED_ON\r\n", 11, HAL_MAX_DELAY);
        }
        else if(strncmp((char *)buf, "LED_OFF", 7) == 0)
        {
            HAL_GPIO_WritePin(GPIOA, GPIO_PIN_0, GPIO_PIN_RESET);
            HAL_UART_Transmit(&huart1, (uint8_t *)"OK:LED_OFF\r\n", 12, HAL_MAX_DELAY);
        }
        else
        {
            HAL_UART_Transmit(&huart1, (uint8_t *)"ERR:UNKNOWN_CMD\r\n", 17, HAL_MAX_DELAY);
        }
    }
    else
    {
        // 二进制协议帧：逐字节送入协议解析状态机
        for(uint16_t i = 0; i < len; i++)
        {
            Command_Scan(buf[i]);
        }
    }
}