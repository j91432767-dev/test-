#ifndef __COMMAND_H
#define __COMMAND_H
#include <stdint.h>
#define COMMAND_MIN_LENGTH 4
#define BUFFER_SIZE 128

// ASCII命令最大长度（含\n）
#define CMD_MAX_LEN 16
typedef struct
{
    uint8_t buffer[BUFFER_SIZE];
    uint16_t head;
    uint16_t tail;
    uint16_t checksum; 
    

} Ring_buffer;
typedef enum{

    STATE_WAIT_FOR_HEAD1,      // 等待帧头AA
    STATE_WAIT_FOR_HEAD2,      // 等待帧头55
    STATE_WAIT_FOR_LENGTH,     // 等待命令包长度
    STATE_RECEIVE_DATA,        // 接收命令包数据
    STATE_WAIT_FOR_CHECKSUM1,  // 等待校验和字节1
    STATE_WAIT_FOR_CHECKSUM2   // 等待校验和字节2
} RecState;


void Command_head(uint8_t length);
uint8_t Command_read(uint8_t i);
uint8_t Command_GetLength(void);
uint8_t Command_GetReamin(void);
uint8_t Command_Write(uint8_t *data,uint8_t length);
uint8_t Command_Scan(uint8_t command);
void Command_Process(uint8_t *buf, uint16_t len);
void Command_SendDHT11(uint8_t *data);


#endif /* __COMMAND_H */