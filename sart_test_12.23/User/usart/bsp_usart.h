#ifndef __USART_H
#define	__USART_H


#include "stm32f10x.h"
#include <stdio.h>

#define DMA_REC_LEN 64																			//DMA数据接收缓冲区

// 串口1-USART1 调试打印
#define  DEBUG_USARTx                   USART1
#define  DEBUG_USART_CLK                RCC_APB2Periph_USART1
#define  DEBUG_USART_APBxClkCmd         RCC_APB2PeriphClockCmd
#define  DEBUG_USART_BAUDRATE           115200

// USART GPIO 引脚宏定义
#define  DEBUG_USART_GPIO_CLK           (RCC_APB2Periph_GPIOA)
#define  DEBUG_USART_GPIO_APBxClkCmd    RCC_APB2PeriphClockCmd
    
#define  DEBUG_USART_TX_GPIO_PORT         GPIOA   
#define  DEBUG_USART_TX_GPIO_PIN          GPIO_Pin_9
#define  DEBUG_USART_RX_GPIO_PORT       GPIOA
#define  DEBUG_USART_RX_GPIO_PIN        GPIO_Pin_10

#define  DEBUG_USART_IRQ                USART1_IRQn
#define  DEBUG_USART_IRQHandler         USART1_IRQHandler


#pragma pack(1)                             //设置内存按照1个字节对齐
typedef struct{

		u8 uart2_rec_buff[DMA_REC_LEN];
		u8 uart2_rec_cnt;																			//串口接收数据长度
		u8 uart2_receiveOK_flag;																		//接收完成标志位
}DATE_UART2_RcvMSG_;

typedef struct{

	uint8_t  Message_count:4;//Message count
  uint8_t  OCS_state:1;//set if OCS is true
  uint8_t  Current_over:1;//set if the result has channel error
	uint8_t  Measurement_err:1;	//set if the result has a measurement error
	uint8_t  System_error:1;//set if system error
}DATA_NIBBLE_;

typedef struct{

		u8 Result_ID;																			//Temperature Result ID 0x04
		DATA_NIBBLE_ DATA_NIBBLE;													//Nibble
		float NtcTemp;																		//Temperature result
}DATE_NTC_MSG_;

typedef struct{

		u8 Fram;																			//帧头 0xA5
		u8 LEN;																				//全报文长度
		u8 CMD;																			  //功能码  0xF1
		DATE_NTC_MSG_ DATA;														//NTC数据
		u8 check_xor;																	//异或校验
}DATE_UART2_SendMSG_;



#pragma pack()                               //恢复内存按照8字节对齐

extern DATE_UART2_RcvMSG_ DATE_UART2_RcvMSG;
extern DATE_UART2_SendMSG_ DATE_UART2_SendMSG;


void delay_us(uint32_t us);
void uart1_init(u32 baud);
void uart1DMA_Init( void );
void uart2_init(u32 baud);
void uart2DMA_Init( void );
void myDMA_Enable( DMA_Channel_TypeDef*DMA_CHx );
void USART_Config(void);
void uart_Send(USART_TypeDef* USARTx, u8 *buf, u16 len );
void NTC_Temperature_Send(void);
#endif /* __USART_H */
