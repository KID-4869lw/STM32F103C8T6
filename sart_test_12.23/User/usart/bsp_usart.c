#include "./usart/bsp_usart.h"
#include "adc_ntc.h"
DATE_UART2_RcvMSG_ DATE_UART2_RcvMSG;
DATE_UART2_SendMSG_ DATE_UART2_SendMSG;
 /**
  * @brief  USART GPIO 配置,工作参数配置
  * @param  无
  * @retval 无
  */
void USART_Config(void)
{
	GPIO_InitTypeDef GPIO_InitStructure;
	USART_InitTypeDef USART_InitStructure;

	// 打开串口GPIO的时钟
	DEBUG_USART_GPIO_APBxClkCmd(DEBUG_USART_GPIO_CLK, ENABLE);
	
	// 打开串口外设的时钟
	DEBUG_USART_APBxClkCmd(DEBUG_USART_CLK, ENABLE);

	// 将USART Tx的GPIO配置为推挽复用模式
	GPIO_InitStructure.GPIO_Pin = DEBUG_USART_TX_GPIO_PIN;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(DEBUG_USART_TX_GPIO_PORT, &GPIO_InitStructure);

  // 将USART Rx的GPIO配置为浮空输入模式
	GPIO_InitStructure.GPIO_Pin = DEBUG_USART_RX_GPIO_PIN;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
	GPIO_Init(DEBUG_USART_RX_GPIO_PORT, &GPIO_InitStructure);
	
	// 配置串口的工作参数
	// 配置波特率
	USART_InitStructure.USART_BaudRate = DEBUG_USART_BAUDRATE;
	// 配置 针数据字长
	USART_InitStructure.USART_WordLength = USART_WordLength_8b;
	// 配置停止位
	USART_InitStructure.USART_StopBits = USART_StopBits_1;
	// 配置校验位
	USART_InitStructure.USART_Parity = USART_Parity_No ;
	// 配置硬件流控制
	USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
	// 配置工作模式，收发一起
	USART_InitStructure.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;
	// 完成串口的初始化配置
	USART_Init(DEBUG_USARTx, &USART_InitStructure);

	// 使能串口
	USART_Cmd(DEBUG_USARTx, ENABLE);	    
}


///重定向c库函数printf到串口，重定向后可使用printf函数
int fputc(int ch, FILE *f)
{
		/* 发送一个字节数据到串口 */
		USART_SendData(DEBUG_USARTx, (uint8_t) ch);
		
		/* 等待发送完毕 */
		while (USART_GetFlagStatus(DEBUG_USARTx, USART_FLAG_TXE) == RESET);		
	
		return (ch);
}

///重定向c库函数scanf到串口，重写向后可使用scanf、getchar等函数
int fgetc(FILE *f)
{
		/* 等待串口输入数据 */
		while (USART_GetFlagStatus(DEBUG_USARTx, USART_FLAG_RXNE) == RESET);

		return (int)USART_ReceiveData(DEBUG_USARTx);
}

void uart_Send(USART_TypeDef* USARTx, u8 *buf, u16 len )
{
    u16 t;
		USART_DMACmd(USARTx, USART_DMAReq_Rx, DISABLE);
    for( t = 0; t < len; t++ )																						//循环发送数据
    {
        while( USART_GetFlagStatus( USARTx, USART_FLAG_TC ) == RESET );

        USART_SendData( USARTx, buf[t] );

    }

    while( USART_GetFlagStatus( USARTx, USART_FLAG_TC ) == RESET );
		USART_DMACmd(USARTx, USART_DMAReq_Rx, ENABLE);
}
/************************************************************************************/
void  uart2_init(u32 baud)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    USART_InitTypeDef USART_InitStructure;
    NVIC_InitTypeDef  NVIC_InitStructure;
	
		RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART2, ENABLE);
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);

    //USART2_TX   GPIOA.2
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_2; //PA.2
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;	//复用推挽输出
    GPIO_Init(GPIOA, &GPIO_InitStructure);//初始化GPIOA.2

    //USART2_RX	  GPIOA.3初始化
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_3;//PA3
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;//浮空输入
    GPIO_Init(GPIOA, &GPIO_InitStructure);//初始化GPIOA.3
	
//    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_1);// 设置中断优先级分组2
    NVIC_InitStructure.NVIC_IRQChannel = USART2_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 11;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0x00;
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;

    NVIC_Init( &NVIC_InitStructure );

    USART_InitStructure.USART_BaudRate = baud;
    USART_InitStructure.USART_WordLength = USART_WordLength_8b;
    USART_InitStructure.USART_StopBits = USART_StopBits_1;
    USART_InitStructure.USART_Parity = USART_Parity_No;
    USART_InitStructure.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;
    USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;

    USART_Init( USART2, &USART_InitStructure );

    USART_ITConfig( USART2, USART_IT_IDLE, ENABLE );											 //使能串口空闲中断
    USART_DMACmd( USART2, USART_DMAReq_Rx, ENABLE );											 //使能串口1 DMA接收
    uart2DMA_Init();																												 //初始化 DMA

    USART_Cmd( USART2, ENABLE );																					 //使能串口1

}

void uart2DMA_Init( void )
{
    DMA_InitTypeDef  DMA_IniStructure;

    RCC_AHBPeriphClockCmd( RCC_AHBPeriph_DMA1, ENABLE ); 									 //使能DMA时钟

    DMA_DeInit( DMA1_Channel6 );																			     //DMA1通道6对应 USART1_RX
    DMA_IniStructure.DMA_PeripheralBaseAddr = ( u32 )&USART2->DR;					 //DMA外设usart基地址
    DMA_IniStructure.DMA_MemoryBaseAddr = ( u32 )DATE_UART2_RcvMSG.uart2_rec_buff; 						 //DMA内存基地址
    DMA_IniStructure.DMA_DIR = DMA_DIR_PeripheralSRC;											 //数据传输方向，从外设读取发送到内存
    DMA_IniStructure.DMA_BufferSize = DMA_REC_LEN;												 //DMA通道的DMA缓存的大小  也就是 DMA一次传输的字节数
    DMA_IniStructure.DMA_PeripheralInc = DMA_PeripheralInc_Disable;				 //外设地址寄存器不变
    DMA_IniStructure.DMA_MemoryInc = DMA_MemoryInc_Enable;								 //数据缓冲区地址递增
    DMA_IniStructure.DMA_PeripheralDataSize = DMA_PeripheralDataSize_Byte; //外设以字节为单位搬运
    DMA_IniStructure.DMA_MemoryDataSize = DMA_MemoryDataSize_Byte; 				 //数据缓冲区以字节为单位搬入
    DMA_IniStructure.DMA_Mode = DMA_Mode_Normal;													 //工作在正常缓存模式
    DMA_IniStructure.DMA_Priority = DMA_Priority_Medium;									 //DMA通道 x拥有中优先级
    DMA_IniStructure.DMA_M2M = DMA_M2M_Disable;														 //DMA通道x没有设置为内存到内存传输

    DMA_Init( DMA1_Channel6, &DMA_IniStructure );
    DMA_Cmd( DMA1_Channel6, ENABLE );
}

//重新恢复DMA指针
void myDMA_Enable( DMA_Channel_TypeDef*DMA_CHx )
{
    DMA_Cmd( DMA_CHx, DISABLE );  																				 //关闭DMA所指示的通道
    DMA_SetCurrDataCounter( DMA_CHx, DMA_REC_LEN );												 //DMA通道的DMA缓存的大小
    DMA_Cmd( DMA_CHx, ENABLE );  																					 //DMA1所指示的通道
}


void NTC_Temperature_Send(void)
{
	int i = 0;
		
	DATE_UART2_SendMSG.Fram = 0xA5;
	DATE_UART2_SendMSG.LEN = sizeof(DATE_UART2_SendMSG);
	DATE_UART2_SendMSG.CMD =  0xF1;
	
	DATE_UART2_SendMSG.DATA.Result_ID = 0x04;
	DATE_UART2_SendMSG.DATA.DATA_NIBBLE.OCS_state = 1;
	DATE_UART2_SendMSG.DATA.DATA_NIBBLE.Current_over = 0;
	DATE_UART2_SendMSG.DATA.DATA_NIBBLE.Measurement_err = 0;
	DATE_UART2_SendMSG.DATA.DATA_NIBBLE.System_error = 0;
	DATE_UART2_SendMSG.DATA.NtcTemp = NTC1_Temperature;
	
	DATE_UART2_SendMSG.check_xor = 0;
	
	for (i = 0; i < 9; i++)
	{
			DATE_UART2_SendMSG.check_xor ^= *(&DATE_UART2_SendMSG.Fram+i);
	}
	
	uart_Send(USART2, &DATE_UART2_SendMSG.Fram,sizeof(DATE_UART2_SendMSG));
	DATE_UART2_SendMSG.DATA.DATA_NIBBLE.Message_count++;
	
//	printf("NTC1_Temperature = %.2f\n",NTC1_Temperature); 
}

