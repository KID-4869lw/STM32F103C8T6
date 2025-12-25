#ifndef __ADC_NTC_H
#define	__ADC_NTC_H


#include "stm32f10x.h"

// 注意：用作ADC采集的IO必须没有复用，否则采集电压会有影响
/********************ADC1输入通道（引脚）配置**************************/
#define    ADC_APBxClock_FUN             RCC_APB2PeriphClockCmd
#define    ADC_CLK                       RCC_APB2Periph_ADC1

#define    ADC_GPIO_APBxClock_FUN        RCC_APB2PeriphClockCmd
#define    ADC_GPIO_CLK                  RCC_APB2Periph_GPIOA  
#define    ADC_PORT                      GPIOA



// 转换通道个数
#define    ADC_CHANNEL_COUNT										 2
#define    ADC_SAMPLE_COUNT									  	 10
#define 	 ADC_BUFFER_SIZE      (ADC_CHANNEL_COUNT * ADC_SAMPLE_COUNT) /* DMA缓冲区大小：20 */

#define    ADC_PIN1                      GPIO_Pin_1
#define    ADC_CHANNEL1                  ADC_Channel_1

#define    ADC_PIN2                      GPIO_Pin_4
#define    ADC_CHANNEL2                  ADC_Channel_4




// ADC1 对应 DMA1通道1，ADC3对应DMA2通道5，ADC2没有DMA功能
#define    ADC_x                         ADC1
#define    ADC_DMA_CHANNEL               DMA1_Channel1
#define    ADC_DMA_CLK                   RCC_AHBPeriph_DMA1

// ADC1转换的电压值通过MDA方式传到SRAM
extern __IO uint16_t ADC_ConvertedValue[ADC_SAMPLE_COUNT][ADC_CHANNEL_COUNT];
extern __IO float ADC_ConvertedValueLocal[ADC_CHANNEL_COUNT];
extern __IO float NTC1_Temperature,NTC2_Temperature;
/**************************函数声明********************************/
void               ADCx_Init                               (void);



extern float		NTC_idx_table[41];
extern float		NTC_table[41];

float Get_NtcTemp(uint16_t adc_value, float ntc_offset);
void Average_NtcGet(void);
void NTC_DataProcess(void);
#endif /* __ADC_NTC_H */

